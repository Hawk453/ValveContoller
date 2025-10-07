#pragma once

#include <pigpiod_if2.h>
#include <atomic>
// provides thread-safe atomic variables for lock-free programming
#include <functional>
// provides std::function and utilities for handling callable objects

class FlowMeter {
public:
    using FlowCallback = std::function<void(double, double)>;

    FlowMeter(int piHandle, unsigned gpioPin, double pulsePerLiter = 450.0);
    ~FlowMeter();

    // pulsePerLiter: number of pulses per liter of fluid, we are using the dafualt value
    // Need to be changed to match the flow meter specification

    bool initialize();
    bool start(FlowCallback callback = nullptr);
    void stop();
    void update(unsigned internalMs = 1000); // default update interval is 1 second
    void reset();

    //Getters
    double getFlowRate() const { return flowRateLpm_; }
    double getTotalVolume() const { return totalVolumeLiters_; }
    uint64_t getTotalPulses() const { return totalPulses_; }
    bool isRunning() const { return isRunning_; }

private:
    // GPIO and pigpio handle
    int piHandle_;
    unsigned gpioPin_;
    int callbackId_;
    // Flow meter parameters
    double pulsePerLiter_;
    double literPerPulse_;
    // Flow measurement variables
    std::atomic<uint32_t> pulseCount_;
    uint16_t totalPulses_;
    double totalVolumeLiters_;
    double flowRateLpm_; // liters per minute
    //State
    std::atomic<bool> isRunning_;
    FlowCallback userCallback_;

    // Static callback function for GPIO edge detection
    static void pulseCallback(int pi, unsigned gpio, unsigned level, uint32_t tick, void* userData);

};
