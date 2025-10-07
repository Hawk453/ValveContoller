#pragma once
#include <mosquitto.h>
#include <functional>
#include <string>
#include <atomic>
#include <iostream>

class MqttClient {
public:
    using MessageCallback = std::function<void(const std::string& topic, const std::string& payload)>;
    MqttClient();
    ~MqttClient();

    bool connect(const std::string& host, unsigned port, const std::string& subscribeTopic);
    void publish(const std::string& topic, const std::string& payload);
    void subscribe(const std::string& topic);
    void setMessageCallback(MessageCallback callback);
    bool isConnected() const;
    void disconnect();

private:
    mosquitto* cli_;
    std::atomic<bool> connected_;
    MessageCallback onMessage_;

    static void onMessageStatic(struct mosquitto* mosq, void* userdata, const struct mosquitto_message* msg);
    static void onConnectStatic(struct mosquitto* mosq, void* userdata, int rc);
    static void onDisconnectStatic(struct mosquitto* mosq, void* userdata, int rc);

};

