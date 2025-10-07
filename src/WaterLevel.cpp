#include <WaterLevel.h>
#include <iostream>

// Copyright (c) 2025 Saksham Madan
//
// This file is part of a proprietary project. Unauthorized copying or distribution is prohibited.

WaterLevel::WaterLevel(int piHandle, unsigned gpioPin)
    : piHandle_(piHandle),
      gpioPin_(gpioPin),
      userCallback_(nullptr),
      isInitialized_(false) {}

WaterLevel::~WaterLevel() {
    // Cleanup if necessary
}

bool WaterLevel::initialize() {
    if(piHandle_ < 0) {
        std::cerr << "WaterLevel initialize error: Invalid pigpio handle." << std::endl;
        return false;
    }
    if (set_mode(piHandle_, gpioPin_, PI_INPUT) < 0) {
        std::cerr << "WaterLevel initialize error: Failed to set GPIO mode." << std::endl;
        return false;
    }
    // Pull-up resistor might be needed depending on the sensor
    if(set_pull_up_down(piHandle_, gpioPin_, PI_PUD_UP) < 0) {
        std::cerr << "WaterLevel initialize error: Failed to set pull-up resistor." << std::endl;
        return false;
    }

    isInitialized_ = true;
    std::cout << "WaterLevel sensor initialized on GPIO " << gpioPin_ << std::endl;
    return true;
}


bool WaterLevel::checkLevel() {
    if (!isInitialized_) {
        std::cerr << "WaterLevel checkLevel error: Sensor not initialized." << std::endl;
        return false;
    }
    int level = gpio_read(piHandle_, gpioPin_);
    if (level < 0) {
        std::cerr << "WaterLevel checkLevel error: Failed to read GPIO." << std::endl;
        return false;
    }
    std::cout << "WaterLevel on GPIO " << gpioPin_ << " is " << (level ? "HIGH" : "LOW") << std::endl;
    return level? true : false;
}



