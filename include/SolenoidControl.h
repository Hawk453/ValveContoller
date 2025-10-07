#pragma once

#include <pigpiod_if2.h>
#include <functional>

class SolenoidControl {
public:

    enum state {
        CLOSED = 0,
        OPEN = 1
    };

    using StateCallback = std::function<void(state)>;

    SolenoidControl(int piHandle, unsigned gpioPin, bool activeHigh = true);
    ~SolenoidControl();

    bool intialize();
    void setStateCallback(StateCallback callback);

    bool open();
    bool close();
    bool toggle();  // Add toggle method

    state getState() const { return currentState_; }

    void update(double threshold, double volume);

private:
    int piHandle_;
    unsigned gpioPin_;
    bool activeHigh_;

    state currentState_;
    StateCallback callback_;

    void setState(state newState);
    void setGpioOutput(bool active);

};

