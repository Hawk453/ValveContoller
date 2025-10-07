#include "SensorManager.h"
#include <iostream>

// Copyright (c) 2025 Saksham Madan
//
// This file is part of a proprietary project. Unauthorized copying or distribution is prohibited.

SensorManager::SensorManager(MqttClient& mqttClient) 
    : mqtt_(mqttClient) {
}

void SensorManager::publishSensorData(const FlowMeter& inletA, const FlowMeter& cleanA,
                                     const FlowMeter& inletB, const FlowMeter& cleanB,
                                     const FlowMeter& inletC, const FlowMeter& cleanC, 
                                     const bool& levelA, const bool& levelB, const bool& levelC) {
    try {
        // Create JSON object matching your Python dashboard's expected format
        json data = {
            {"ts", getCurrentTimestamp()},
            {"unit_A", {
                {"inlet", {
                    {"flow_lpm", inletA.getFlowRate()},
                    {"total_l", inletA.getTotalVolume()}
                }},
                {"clean_outlet", {
                    {"flow_lpm", cleanA.getFlowRate()},
                    {"total_l", cleanA.getTotalVolume()}
                }}
            }},
            {"unit_B", {
                {"inlet", {
                    {"flow_lpm", inletB.getFlowRate()},
                    {"total_l", inletB.getTotalVolume()}
                }},
                {"clean_outlet", {
                    {"flow_lpm", cleanB.getFlowRate()},
                    {"total_l", cleanB.getTotalVolume()}
                }}
            }},
            {"unit_C", {
                {"inlet", {
                    {"flow_lpm", inletC.getFlowRate()},
                    {"total_l", inletC.getTotalVolume()}
                }},
                {"clean_outlet", {
                    {"flow_lpm", cleanC.getFlowRate()},
                    {"total_l", cleanC.getTotalVolume()}
                }}
            }},
            {"water_levels", {
                {"unit_A", levelA},
                {"unit_B", levelB},
                {"unit_C", levelC}
            }}
        };

        // Convert to string and publish
        std::string jsonString = data.dump();
        mqtt_.publish(DATA_TOPIC, jsonString);
        
        std::cout << "Published: " << jsonString << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Failed to publish sensor data: " << e.what() << std::endl;
    }
}

void SensorManager::handleValveCommand(const std::string& command, 
                                     SolenoidControl& valve1, 
                                     SolenoidControl& valveA,
                                     SolenoidControl& valveB,
                                     SolenoidControl& valveC, 
                                     ModeManager& modeManager) {
    try {
        // Parse JSON command from dashboard
        json cmd = json::parse(command);
        // Handle MODE SWITCHING commands
        if (cmd.contains("mode")) {
            std::string mode = cmd["mode"];
            if (modeManager.setMode(mode)) {
                std::cout << "System mode changed to: " << modeManager.getModeString() << std::endl;
                return;
            } else {
                std::cout << "Invalid mode: " << mode << ". Use 'AUTO' or 'MANUAL'" << std::endl;
                return;
            }
        }
        
        // Handle your dashboard's actual format: {"valve": "inlet_valve", "command": "OPEN"}
        if (modeManager.getCurrentMode() == SystemMode::MANUAL) {
        if (cmd.contains("valve") && cmd.contains("command")) {
            std::string valve_name = cmd["valve"];
            std::string valve_command = cmd["command"];
            std::cout << "MANUAL MODE ACTIVE" << std::endl;
            std::cout << "Processing valve command - Valve: " << valve_name 
                      << ", Command: " << valve_command << std::endl;
            
            // Handle all 4 valve types
            if (valve_name == "inlet_valve_a") {
                if (valve_command == "OPEN") {
                    valveA.open();
                    std::cout << "Inlet valve A opened via MQTT command" << std::endl;
                } else if (valve_command == "CLOSE" || valve_command == "CLOSED") {
                    valveA.close();
                    std::cout << "Inlet valve A closed via MQTT command" << std::endl;
                }
            }else if (valve_name == "inlet_valve_b") {
                if (valve_command == "OPEN") {
                    valveB.open();
                    std::cout << "Inlet valve B opened via MQTT command" << std::endl;
                } else if (valve_command == "CLOSE" || valve_command == "CLOSED") {
                    valveB.close();
                    std::cout << "Inlet valve B closed via MQTT command" << std::endl;
                }
            }
            else if (valve_name == "inlet_valve_c") {
                if (valve_command == "OPEN") {
                    valveC.open();
                    std::cout << "Inlet valve C opened via MQTT command" << std::endl;
                } else if (valve_command == "CLOSE" || valve_command == "CLOSED") {
                    valveC.close();
                    std::cout << "Inlet valve C closed via MQTT command" << std::endl;
                }
            }else if (valve_name == "drain_valve") {
                if (valve_command == "OPEN") {
                    valve1.open();
                    std::cout << "Drain valve opened via MQTT command" << std::endl;
                } else if (valve_command == "CLOSE" || valve_command == "CLOSED") {
                    valve1.close();
                    std::cout << "Drain valve closed via MQTT command" << std::endl;
                }
            }
            else {
                std::cout << "Unknown valve name: " << valve_name << std::endl;
            }
        }
        else {
            std::cout << "Unrecognized command format: " << command << std::endl;
        }
    } else {
        std::cout << "System is in AUTO mode. Manual valve commands are ignored." << std::endl;
    }
    }
        
    catch (const json::parse_error& e) {
        std::cerr << "Invalid JSON command: " << e.what() << std::endl;
    } 
    catch (const std::exception& e) {
        std::cerr << "Error handling valve command: " << e.what() << std::endl;
    }
}

void SensorManager::setupMqtt(SolenoidControl& valve1, SolenoidControl& valveA, SolenoidControl& valveB, SolenoidControl& valveC, ModeManager& modeManager) {
    // Set up callback to handle incoming commands
    mqtt_.setMessageCallback([this, &valve1, &valveA, &valveB, &valveC, &modeManager](const std::string& topic, const std::string& payload) {
        std::cout << "Received MQTT message on " << topic << ": " << payload << std::endl;
        
        if (topic == CMD_TOPIC) {
            handleValveCommand(payload, valve1, valveA, valveB, valveC, modeManager);
        }
    });
    
    // Subscribe to command topic
    mqtt_.subscribe(CMD_TOPIC);
}

std::string SensorManager::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::stringstream ss;
    ss << std::put_time(std::gmtime(&time_t), "%Y-%m-%dT%H:%M:%S");
    ss << '.' << std::setfill('0') << std::setw(3) << ms.count() << 'Z';
    
    return ss.str();
}
