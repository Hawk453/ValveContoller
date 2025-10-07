#include <SolenoidControl.h>
#include <iostream>

// Copyright (c) 2025 Saksham Madan
//
// This file is part of a proprietary project. Unauthorized copying or distribution is prohibited.

SolenoidControl::SolenoidControl(int piHandle, unsigned gpioPin, bool activeHigh)
    : piHandle_(piHandle),
      gpioPin_(gpioPin),
      activeHigh_(activeHigh),
      currentState_(OPEN),
      callback_(nullptr) {}

SolenoidControl::~SolenoidControl() {
    close(); // Ensure solenoid is closed on destruction
}

bool SolenoidControl::intialize() {
    if(piHandle_ < 0) {
        std::cerr << "Invalid pigpio handle." << std::endl;
        return false;
    }

    if(set_mode(piHandle_, gpioPin_, PI_OUTPUT) < 0) {
        std::cerr << "Failed to set GPIO " << gpioPin_ << " as output." << std::endl;
        return false;
    }

    // Start with solenoid closed
    setGpioOutput(false);
    currentState_ = CLOSED;
    std::cout << "SolenoidControl initialized on GPIO " << gpioPin_ << std::endl;
    return true;
}

bool SolenoidControl::open() {
    if (currentState_ == OPEN) {
        return true; // Already open
    }

    setGpioOutput(true);
    setState(OPEN);
    std::cout << "Solenoid on GPIO " << gpioPin_ << " opened." << std::endl;
    return true;
}

bool SolenoidControl::close() {
    if (currentState_ == CLOSED) {
        return true; // Already closed
    }

    setGpioOutput(false);
    setState(CLOSED);
    std::cout << "Solenoid on GPIO " << gpioPin_ << " closed." << std::endl;
    return true;
}

bool SolenoidControl::toggle() {
    if (currentState_ == OPEN) {
        return close();
    } else {
        return open();
    }
}

void SolenoidControl::setState(state newState) {
    if (currentState_ != newState) {
        currentState_ = newState;
        if (callback_) {
            callback_(newState);
        }
    }
}

void SolenoidControl::setGpioOutput(bool active) {
    int level = (activeHigh_ == active) ? 0 : 1;
    if (gpio_write(piHandle_, gpioPin_, level) < 0) {
        std::cerr << "Failed to write to GPIO " << gpioPin_ << std::endl;
    }
}

void SolenoidControl::update(double threshold, double volume) {
    if(volume < threshold) {
        open();
    } else {
        close();
    }
}

void SolenoidControl::setStateCallback(StateCallback callback) {
    callback_ = callback;
}
