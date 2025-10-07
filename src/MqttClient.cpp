#include <MqttClient.h>

// Copyright (c) 2025 Saksham Madan
//
// This file is part of a proprietary project. Unauthorized copying or distribution is prohibited.

MqttClient::MqttClient()
    : cli_(nullptr), 
      connected_(false) {
    mosquitto_lib_init();
}

MqttClient::~MqttClient() {
    disconnect();
    mosquitto_lib_cleanup();
}

bool MqttClient::connect(const std::string& host, unsigned port, const std::string& subscribeTopic) {
    if(cli_){
        std::cerr << "Already connected." << std::endl;
        return false;
    }

    cli_ = mosquitto_new(nullptr, true, this);
    if (!cli_) {
        std::cerr << "Failed to create mosquitto client." << std::endl;
        return false;
    }

    //Set callbacks
    mosquitto_message_callback_set(cli_, MqttClient::onMessageStatic);
    mosquitto_connect_callback_set(cli_, MqttClient::onConnectStatic);
    mosquitto_disconnect_callback_set(cli_, MqttClient::onDisconnectStatic);

    int rc = mosquitto_connect(cli_, host.c_str(), port, 60);
    if(rc != MOSQ_ERR_SUCCESS) {
        std::cerr << "Failed to connect to broker: " << mosquitto_strerror(rc) << std::endl;
        mosquitto_destroy(cli_);
        cli_ = nullptr;
        return false;
    }



    if(!subscribeTopic.empty()) {
        rc = mosquitto_subscribe(cli_, nullptr, subscribeTopic.c_str(), 0);
        if(rc != MOSQ_ERR_SUCCESS) {
            std::cerr << "Failed to subscribe to topic: " << mosquitto_strerror(rc) << std::endl;
            mosquitto_disconnect(cli_);
            mosquitto_destroy(cli_);
            cli_ = nullptr;
            return false;
        }
        std::cout << "Subscribed to topic: " << subscribeTopic << std::endl;
    }

    rc = mosquitto_loop_start(cli_);
    if(rc != MOSQ_ERR_SUCCESS) {
        std::cerr << "Failed to start loop: " << mosquitto_strerror(rc) << std::endl;
        mosquitto_disconnect(cli_);
        mosquitto_destroy(cli_);
        cli_ = nullptr;
        return false;
    }

    connected_ = true;
    std::cout << "Connected to MQTT broker at " << host << ":" << port << std::endl;
    return true;
}

void MqttClient::publish(const std::string& topic, const std::string& publish) {
    if(!connected_ || !cli_) {
        std::cerr << "Not connected to broker." << std::endl;
        return;
    }
    int rc = mosquitto_publish(cli_, nullptr, topic.c_str(), (int)publish.size(), publish.data(), 0, false);
    if(rc != MOSQ_ERR_SUCCESS) {
        std::cerr << "Failed to publish message: " << mosquitto_strerror(rc) << std::endl;
    }

}

void MqttClient::subscribe(const std::string& topic) {
    if(!connected_ || !cli_) {
        std::cerr << "Not connected to broker." << std::endl;
        return;
    }
    int rc = mosquitto_subscribe(cli_, nullptr, topic.c_str(), 0);
    if(rc != MOSQ_ERR_SUCCESS) {
        std::cerr << "Failed to subscribe to topic: " << mosquitto_strerror(rc) << std::endl;
    } else {
        std::cout << "Subscribed to topic: " << topic << std::endl;
    }
}

void MqttClient::setMessageCallback(MessageCallback callback) {
    onMessage_ = std::move(callback);
}

bool MqttClient::isConnected() const {
    return connected_;
}

void MqttClient::disconnect() {
    if(cli_) {
        mosquitto_disconnect(cli_);
        mosquitto_loop_stop(cli_, true);
        mosquitto_destroy(cli_);
        cli_ = nullptr;
        connected_ = false;
        std::cout << "Disconnected from MQTT broker." << std::endl;
    }
}

// Static Callbacks

void MqttClient::onMessageStatic(struct mosquitto* mosq, void* userdata, const struct mosquitto_message* msg) {
    MqttClient* client = static_cast<MqttClient*>(userdata);
    if(client && client->onMessage_ && msg && msg->payload && msg->topic) {
        std::string topic(msg->topic);
        std::string payload(static_cast<char*>(msg->payload), msg->payloadlen);
        client->onMessage_(topic, payload);
    }
}

void MqttClient::onConnectStatic(struct mosquitto* mosq, void* userdata, int rc) {
    MqttClient* client = static_cast<MqttClient*>(userdata);
    if(client) {
        if(rc == 0) {
            client->connected_ = true;
            std::cout << "Successfully connected to MQTT broker." << std::endl;
        } else {
            client->connected_ = false;
            std::cerr << "Failed to connect to MQTT broker: " << mosquitto_strerror(rc) << std::endl;
        }
    }
}

void MqttClient::onDisconnectStatic(struct mosquitto* mosq, void* userdata, int rc) {
    MqttClient* client = static_cast<MqttClient*>(userdata);
    if(client) {
        client->connected_ = false;
        if(rc == 0) {
            std::cout << "Cleanly disconnected from MQTT broker." << std::endl;
        } else {
            std::cerr << "Unexpected disconnection from MQTT broker: " << mosquitto_strerror(rc) << std::endl;
        }
    }
}

