#pragma once
#include "FlowMeter.h"
#include "SolenoidControl.h"
#include "MqttClient.h"
#include "json.hpp"
#include <string>
#include <chrono>
#include <iomanip>
#include <sstream>
#include "ModeManager.h"

using json = nlohmann::json;

class SensorManager {
public:
    SensorManager(MqttClient& mqttClient);
    
    // Publish current sensor data as JSON
    void publishSensorData(const FlowMeter& inletA, const FlowMeter& cleanA,
                          const FlowMeter& inletB, const FlowMeter& cleanB,
                          const FlowMeter& inletC, const FlowMeter& cleanC, const bool& levelA, const bool& levelB, const bool& levelC);
    
    // Handle incoming valve commands
    void handleValveCommand(const std::string& command, 
                          SolenoidControl& valve1, 
                          SolenoidControl& valveA,
                          SolenoidControl& valveB,
                          SolenoidControl& valveC, 
                          ModeManager& modeManager);
    
    // Setup MQTT subscriptions and callbacks
    void setupMqtt(SolenoidControl& valve1, SolenoidControl& valveA, SolenoidControl& valveB, SolenoidControl& valveC, ModeManager& modeManager);

private:
    MqttClient& mqtt_;
    std::string getCurrentTimestamp();
    
    // Topic constants
    static constexpr const char* DATA_TOPIC = "sensors/flowmeters";
    static constexpr const char* CMD_TOPIC = "sensors/cmd";
};
