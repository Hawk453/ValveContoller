// Copyright (c) 2025 Saksham Madan
//
// This file is part of a proprietary project. Unauthorized copying or distribution is prohibited.

#include <pigpiod_if2.h>
#include <csignal>
#include <thread>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <functional>
#include <FlowMeter.h>
#include <SolenoidControl.h>
#include <MqttClient.h>
#include <SensorManager.h>
#include <ValveCoordinator.h>
#include <WaterLevel.h>
#include <ModeManager.h>

namespace AutoMode {
    // Auto mode: Uses ValveCoordinator logic
    std::function<void(double, double)> createCallback(ValveCoordinator& coordinator, int unitIndex) {
        return [&coordinator, unitIndex](double flowRate, double totalVolume) {
            std::cout << "AUTO MODE - Unit " << unitIndex << " Flow Rate: " << flowRate 
                      << " L/min, Total Volume: " << totalVolume << " L" << std::endl;
            coordinator.logic(unitIndex, totalVolume);
        };
    }
}

namespace ManualMode {
    // Manual mode: Only prints, no automatic valve control
    std::function<void(double, double)> createCallback(int unitIndex) {
        return [unitIndex](double flowRate, double totalVolume) {
            std::cout << "MANUAL MODE - Unit " << unitIndex << " Flow Rate: " << flowRate 
                      << " L/min, Total Volume: " << totalVolume << " L" << std::endl;
            // No automatic valve control in manual mode
        };
    }
}

namespace FlowConstants {
    constexpr double DEFAULT_PULSES_PER_LITER_1INCH = 330.0; // Default value for 1inch flow meter
    constexpr double DEFAULT_PULSES_PER_LITER_2INCH = 12.0;
}

static bool keepRunning = true; // atomic??
void sigIntHandler(int) {
    keepRunning = false;
}




// callback function to receive flow updates
void onFlowUpdate(double flowRate, double totalVolume) {
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Flow Rate: " << flowRate << " L/min, Total Volume: " << totalVolume << " L" << std::endl;
    std::cout << std::flush;
}

// Helper function to setup flow meter
int flowmeterSetup(FlowMeter& meter, unsigned gpioPin) {
    if (!meter.initialize()) {
        std::cerr << "Failed to initialize FlowMeter on GPIO " << gpioPin << std::endl;
        return 1;
    }
    if (!meter.start(onFlowUpdate)) {
        std::cerr << "Failed to start FlowMeter on GPIO " << gpioPin << std::endl;
        return 1;
    }
    return 0;
}

// Helper function to setup solenoid valve
int solenoidSetup(SolenoidControl& valve, unsigned gpioPin) {
    if (!valve.intialize()) {
        std::cerr << "Failed to initialize SolenoidControl on GPIO " << gpioPin << std::endl;
        return 1;
    }
    return 0;
}


// Main application entry point
int main(int argc, char* argv[]) {


    // Parse command line arguments
    // Config

    unsigned gpioPin = (argc > 1) ? static_cast<unsigned>(std::stoi(argv[1])) : 17; // Default GPIO pin 17
    unsigned gpioPinClean = gpioPin + 6; // Default GPIO pin 23 for clean water
    unsigned samplingRateMs = (argc > 2) ? static_cast<unsigned>(std::stoi(argv[2])) : 1000; // Default 1 second
    const char* PI_HOST = (argc > 3) ? argv[3] : "localhost";
    const char* PI_PORT = (argc > 4) ? argv[4] : "8888";

    unsigned valve1GPIO = (argc > 6) ? static_cast<unsigned>(std::stoi(argv[6])) : 27; // Default GPIO pin 27 for valve control
    unsigned valve2GPIO = (argc > 7) ? static_cast<unsigned>(std::stoi(argv[7])) : 22; // Default GPIO pin 22 for valve control// chane back to 22
    double targetThresholdLiters = (argc > 5) ? std::stod(argv[5]) : 10.0; // Default threshold 10.0 liters
    
    // MQTT Configuration
    const char* MQTT_HOST = (argc > 8) ? argv[8] : "localhost";
    unsigned MQTT_PORT = (argc > 9) ? static_cast<unsigned>(std::stoi(argv[9])) : 1883;


    // Connect to pigpiod
    int pihandle {pigpio_start(const_cast<char*>(PI_HOST), const_cast<char*>(PI_PORT))};

    if (pihandle < 0) {
        std::cerr << "Failed to connect to pigpiod at " << PI_HOST << ":" << PI_PORT << std::endl;
        std::cerr << "pigpio_start returned: " << pihandle << std::endl;
        std::cerr << "Ensure pigpiod daemon is running and accessible." << std::endl;
        return 1;
    }

    std::cout << "Connected to pigpiod at " << PI_HOST << ":" << PI_PORT << std::endl;

    // Setup MQTT client
    MqttClient mqttClient;
    if (!mqttClient.connect(MQTT_HOST, MQTT_PORT, "sensors/cmd")) {
        std::cerr << "Failed to connect to MQTT broker at " << MQTT_HOST << ":" << MQTT_PORT << std::endl;
        pigpio_stop(pihandle);
        return 1;
    }
    
    std::cout << "Connected to MQTT broker at " << MQTT_HOST << ":" << MQTT_PORT << std::endl;

    //  --------------------------------SOLENOID SETUP-------------------------------------

    SolenoidControl valve1(pihandle, valve1GPIO); //Drain valve
    SolenoidControl valveA(pihandle, valve2GPIO); //Inlet valve A
    SolenoidControl valveB(pihandle, valve1GPIO - 22); //Inlet valve B
    SolenoidControl valveC(pihandle, valve1GPIO - 21); //Inlet valve C
    SolenoidControl sample(pihandle, 4);

    // --------------------------------SOLENOID Init---------------------------------------


    if (solenoidSetup(valve1, valve1GPIO) != 0) {
        pigpio_stop(pihandle);
        return 1;
    }
    if (solenoidSetup(valveA, valve2GPIO) != 0) {
        pigpio_stop(pihandle);
        return 1;
    }
    if (solenoidSetup(valveB, valve1GPIO - 22) != 0) {
        pigpio_stop(pihandle);
        return 1;
    }
    if (solenoidSetup(valveC, valve1GPIO - 21) != 0) {
        pigpio_stop(pihandle);
        return 1;
    }
    if (solenoidSetup(sample, 4) != 0) {
        pigpio_stop(pihandle);
        return 1;
    }

    //  --------------------------------FLOWMETER SETUP-------------------------------------
    // Setting up the flow meter(s) on specified GPIO pin(s)
    FlowMeter flowMeter_dirtywater(pihandle, gpioPin, FlowConstants::DEFAULT_PULSES_PER_LITER_1INCH);
    FlowMeter flowMeter_cleanwater(pihandle, gpioPinClean, FlowConstants::DEFAULT_PULSES_PER_LITER_1INCH);
    FlowMeter flowMeter_inletA(pihandle, gpioPin + 7, FlowConstants::DEFAULT_PULSES_PER_LITER_2INCH);
    FlowMeter flowMeter_inletB(pihandle, gpioPin + 8, FlowConstants::DEFAULT_PULSES_PER_LITER_2INCH);
    FlowMeter flowMeter_inletC(pihandle, gpioPin + 9, FlowConstants::DEFAULT_PULSES_PER_LITER_2INCH);
    FlowMeter flowMeter_cleanwaterB(pihandle, gpioPinClean - 9, FlowConstants::DEFAULT_PULSES_PER_LITER_1INCH);
    FlowMeter flowMeter_cleanwaterC(pihandle, gpioPinClean - 8, FlowConstants::DEFAULT_PULSES_PER_LITER_1INCH);
    FlowMeter flowMeter_dirtywaterB(pihandle, gpioPin + 1, FlowConstants::DEFAULT_PULSES_PER_LITER_1INCH);
    FlowMeter flowMeter_dirtywaterC(pihandle, gpioPin - 4, FlowConstants::DEFAULT_PULSES_PER_LITER_1INCH);

//  --------------------------------FLOWMETER Init-------------------------------------

    if (!flowMeter_dirtywater.initialize()) {
        std::cerr << "Failed to initialize FlowMeter on GPIO " << gpioPin << std::endl;
        pigpio_stop(pihandle);
        return 1;
    }
    if (!flowMeter_dirtywaterB.initialize()) {
        std::cerr << "Failed to initialize FlowMeter on GPIO " << gpioPin + 1 << std::endl;
        pigpio_stop(pihandle);
        return 1;
    }
    if (!flowMeter_dirtywaterC.initialize()) {
        std::cerr << "Failed to initialize FlowMeter on GPIO " << gpioPin - 4 << std::endl;
        pigpio_stop(pihandle);
        return 1;
    }

    // Clean‐water meter
    if(flowmeterSetup(flowMeter_cleanwater, gpioPinClean)) {
        pigpio_stop(pihandle);
        return 1;
    }
    if(flowmeterSetup(flowMeter_cleanwaterB, gpioPinClean - 9)) {
        pigpio_stop(pihandle);
        return 1;
    }
    if(flowmeterSetup(flowMeter_cleanwaterC, gpioPinClean - 8)) {
        pigpio_stop(pihandle);
        return 1;
    }


    // Inlet waterflow meters
    if (flowmeterSetup(flowMeter_inletA, gpioPin + 7) != 0) {
        pigpio_stop(pihandle);
        return 1;
    }
    if (flowmeterSetup(flowMeter_inletB, gpioPin + 8) != 0) {
        pigpio_stop(pihandle);
        return 1;
    }
    if (flowmeterSetup(flowMeter_inletC, gpioPin + 9) != 0) {
        pigpio_stop(pihandle);
        return 1;
    }

    // dirty water meters start and logic code

    // --------------------MODE MANAGER-------------------------------------
    ModeManager modeManager;


    // --------------------------------VALVE COORDINATOR-------------------------------------

    ValveCoordinator valveCoordinator(valve1, valveA, valveB, valveC,
        targetThresholdLiters, targetThresholdLiters, targetThresholdLiters);

    // --------------------------------Valve control -------------------------------------

    auto createDynamicCallback = [&modeManager, &valveCoordinator](int unitIndex) {
        return [&modeManager, &valveCoordinator, unitIndex](double flowRate, double totalVolume) {
            if (modeManager.getCurrentMode() == SystemMode::AUTO) {
                // Use auto mode callback
                AutoMode::createCallback(valveCoordinator, unitIndex)(flowRate, totalVolume);
            } else {
                // Use manual mode callback
                ManualMode::createCallback(unitIndex)(flowRate, totalVolume);
            }
        };
    };

    // Start dirty water meters with dynamic callbacks
    if (!flowMeter_dirtywater.start(createDynamicCallback(0))) {
        std::cerr << "Failed to start dirty meter A FlowMeter on GPIO " << gpioPin << std::endl;
        pigpio_stop(pihandle);
        return 1;
    }
    if (!flowMeter_dirtywaterB.start(createDynamicCallback(1))) {
        std::cerr << "Failed to start dirty meter B FlowMeter on GPIO " << gpioPin + 1 << std::endl;
        pigpio_stop(pihandle);
        return 1;
    }
    if (!flowMeter_dirtywaterC.start(createDynamicCallback(2))) {
        std::cerr << "Failed to start dirty meter C FlowMeter on GPIO " << gpioPin - 4 << std::endl;
        pigpio_stop(pihandle);
        return 1;
    }

    // --------------------------------Water Level-------------------------------------

    WaterLevel waterLevelSensorA(pihandle, 16); // Example GPIO pin for water level sensor
    WaterLevel waterLevelSensorB(pihandle, 19);
    WaterLevel waterLevelSensorC(pihandle, 20);

    if (!waterLevelSensorA.initialize()) {
        std::cerr << "Failed to initialize WaterLevel sensor on GPIO " << 1 << std::endl;
        pigpio_stop(pihandle);
        return 1;
    }
    if (!waterLevelSensorB.initialize()) {
        std::cerr << "Failed to initialize WaterLevel sensor on GPIO " << 7 << std::endl;
        pigpio_stop(pihandle);
        return 1;
    }
    if (!waterLevelSensorC.initialize()) {
        std::cerr << "Failed to initialize WaterLevel sensor on GPIO " << 8 << std::endl;
        pigpio_stop(pihandle);
        return 1;
    }

    // --------------------------------SENSOR MANAGER-------------------------------------

    // Setup sensor manager for MQTT communication
    SensorManager sensorManager(mqttClient);
    sensorManager.setupMqtt(valve1, valveA, valveB, valveC, modeManager);

    std::cout << "System started in " << modeManager.getModeString() << " mode" << std::endl;

    // Register signal handler for graceful shutdown
    std::signal(SIGINT, sigIntHandler);
    std::signal(SIGTERM, sigIntHandler);

    std::cout << "FlowMeter started on GPIO " << gpioPin << ". Press Ctrl+C to stop." << std::endl;

    // ---------------------------------Main loop-------------------------------------
    auto next = std::chrono::steady_clock::now();
    while (keepRunning) {
        next += std::chrono::milliseconds(samplingRateMs);
        
        // Update ALL flow meters
        flowMeter_dirtywater.update(samplingRateMs);
        flowMeter_dirtywaterB.update(samplingRateMs);
        flowMeter_dirtywaterC.update(samplingRateMs);
    
        flowMeter_cleanwater.update(samplingRateMs);
        flowMeter_cleanwaterB.update(samplingRateMs);
        flowMeter_cleanwaterC.update(samplingRateMs);
    
        flowMeter_inletA.update(samplingRateMs);
        flowMeter_inletB.update(samplingRateMs);
        flowMeter_inletC.update(samplingRateMs);

        auto levelA = waterLevelSensorA.checkLevel();
        auto levelB = waterLevelSensorB.checkLevel();
        auto levelC = waterLevelSensorC.checkLevel();
        
        // Publish sensor data via MQTT (using inlet and outlet for your dashboard)
        sensorManager.publishSensorData(flowMeter_inletA, flowMeter_cleanwater, 
                                       flowMeter_inletB, flowMeter_cleanwaterB,
                                       flowMeter_inletC, flowMeter_cleanwaterC, 
                                       levelA, levelB, levelC);

        std::this_thread::sleep_until(next);
    }


    // Cleanup
    // Cleanup - STOP ALL FLOW METERS
    // Cleanup - Add debug output to see what's happening
    std::cout << "Starting cleanup..." << std::endl;

    std::cout << "Closing valve1 (drain valve)..." << std::endl;
    if (!valve1.close()) {
        std::cerr << "Failed to close valve1!" << std::endl;
    }

    std::cout << "Closing valveA..." << std::endl;
    if (!valveA.close()) {
        std::cerr << "Failed to close valveA!" << std::endl;
    }

    std::cout << "Closing valveB..." << std::endl;
    if (!valveB.close()) {
        std::cerr << "Failed to close valveB!" << std::endl;
    }

    std::cout << "Closing valveC..." << std::endl;
    if (!valveC.close()) {
        std::cerr << "Failed to close valveC!" << std::endl;
    }
    std::cout << "Closing sample valve..." << std::endl;
    if (!sample.close()) {
        std::cerr << "Failed to close sample valve!" << std::endl;
    }

    std::cout << "All valves closed." << std::endl;

    flowMeter_dirtywater.stop();
    flowMeter_dirtywaterB.stop();
    flowMeter_dirtywaterC.stop();
    flowMeter_cleanwater.stop();
    flowMeter_cleanwaterB.stop();
    flowMeter_cleanwaterC.stop();
    flowMeter_inletA.stop();
    flowMeter_inletB.stop();
    flowMeter_inletC.stop();
    mqttClient.disconnect();
    pigpio_stop(pihandle);
    std::cout << "Program terminated gracefully." << std::endl;

    std::cout << "Final Total Volume: " << flowMeter_dirtywater.getTotalVolume() << " L" << std::endl;
    std::cout << "Final Total Pulses: " << flowMeter_dirtywater.getTotalPulses() << std::endl;
    std::cout << "Final Total Volume (Clean Water): " << flowMeter_cleanwater.getTotalVolume() << " L" << std::endl;
    std::cout << "Final Total Pulses (Clean Water): " << flowMeter_cleanwater.getTotalPulses() << std::endl;
    std::cout << "Final Total Volume (Inlet A): " << flowMeter_inletA.getTotalVolume() << " L" << std::endl;
    std::cout << "Final Total Pulses (Inlet A): " << flowMeter_inletA.getTotalPulses() << std::endl;
    return 0;
}


