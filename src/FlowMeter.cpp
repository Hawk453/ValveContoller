#include <FlowMeter.h>
#include <iostream>

// Copyright (c) 2025 Saksham Madan
//
// This file is part of a proprietary project. Unauthorized copying or distribution is prohibited.

// Constructor
FlowMeter::FlowMeter(int piHandle, unsigned gpioPin, double pulsePerLiter)
    : piHandle_(piHandle),
      gpioPin_(gpioPin),
      callbackId_(-1),
      pulsePerLiter_(pulsePerLiter),
      literPerPulse_(1.0 / pulsePerLiter),
      pulseCount_(0),
      totalPulses_(0),
      totalVolumeLiters_(0.0),
      flowRateLpm_(0.0),
      isRunning_(false),
      userCallback_(nullptr) {}


// Destructor
FlowMeter::~FlowMeter() {
    stop();
}


bool FlowMeter::initialize() {
    if(piHandle_ < 0) {
        std::cerr << "FlowMeter intialize error: Invalid pigpio handle." << std::endl;
        return false;
    }

    if (set_mode(piHandle_, gpioPin_, PI_INPUT) < 0) {
        std::cerr << "FlowMeter initialize error: Failed to set GPIO mode." << std::endl;
        std::cerr << "GPIO Pin: " << gpioPin_ << std::endl;
        return false;
    }

    // Pull-up resistor might be needed depending on the flow meter
    if( set_pull_up_down(piHandle_, gpioPin_, PI_PUD_UP) < 0) {
        std::cerr << "FlowMeter initialize error: Failed to set pull-up resistor." << std::endl;
        std::cerr << "GPIO Pin: " << gpioPin_ << std::endl;
        return false;
    }

    // Denoise the signal with a glitch filter of 5us
    set_glitch_filter(piHandle_, gpioPin_, 5);

    std::cout << "FlowMeter initialized on GPIO " << gpioPin_ << std::endl;
    return true;
}

bool FlowMeter::start(FlowCallback callback) {
    if (isRunning_) {
        std::cerr << "FlowMeter start error: Already running." << std::endl;
        return false;
    }

    userCallback_ = callback;

    // Register the static callback function for rising edges
    callbackId_ = callback_ex(piHandle_, gpioPin_, RISING_EDGE, pulseCallback, this);
    if (callbackId_ < 0) {
        std::cerr << "FlowMeter start error: Failed to register GPIO callback." << std::endl;
        return false;
    }

    isRunning_ = true;
    std::cout << "FlowMeter started on GPIO " << gpioPin_ << std::endl;
    return true;
}

void FlowMeter::stop() {
    if (!isRunning_) {
        return;
    }

    // Remove the GPIO callback
    if (callbackId_ >= 0) {
        callback_cancel(callbackId_);
        callbackId_ = -1;
    }

    isRunning_ = false;
    std::cout << "FlowMeter stopped on GPIO " << gpioPin_ << std::endl;
}

// Gives final volume and flow rate when stopped
// These calculations need to be updated
void FlowMeter::update(unsigned intervalMs) {
    if (!isRunning_) {
        return;
    }

    if(intervalMs == 0) {
        std::cerr << "FlowMeter update error: intervalMs must be greater than 0." << std::endl;
        return;
    }

    // Capture and reset pulse count atomically
    uint32_t pulses = pulseCount_.exchange(0, std::memory_order_acq_rel);
    totalPulses_ += pulses;

    double intervalSec = intervalMs / 1000.0;
    double frequencyHz = pulses / intervalSec; // pulses per second

    //Specifically this portion
    flowRateLpm_ = frequencyHz * literPerPulse_ * 60.0; // Convert to liters per minute


    double volumeThisInterval = pulses * literPerPulse_;
    totalVolumeLiters_ += volumeThisInterval;

    if (userCallback_) {
        userCallback_(flowRateLpm_, totalVolumeLiters_);
    }
}

//Reset all measurements
void FlowMeter::reset() {
    pulseCount_.store(0, std::memory_order_release);
    totalPulses_ = 0;
    totalVolumeLiters_ = 0.0;
    flowRateLpm_ = 0.0;
    std::cout << "FlowMeter measurements reset." << std::endl;
}

// Static callback function - called by pigpio when a pulse is detected
void FlowMeter::pulseCallback(int pi, unsigned gpio, unsigned level, uint32_t tick, void* userData) {
    (void)pi; // Unused
    (void)gpio; // Unused
    (void)tick; // Unused

    if(level != PI_HIGH) {
        return; // Ignore non-rising edges
    }

    FlowMeter* meter = static_cast<FlowMeter*>(userData);
    if(meter) {
        meter->pulseCount_.fetch_add(1, std::memory_order_acq_rel);
    }
}
