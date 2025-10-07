#pragma once

#include <string>
#include <functional>

enum class SystemMode {
    AUTO,
    MANUAL
};

class ModeManager {
public:
    ModeManager() : currentMode_(SystemMode::MANUAL) {}
    SystemMode getCurrentMode() const { return currentMode_; }

    bool setMode(const std::string& modeStr) {
        if (modeStr == "AUTO" || modeStr == "auto") {
            currentMode_ = SystemMode::AUTO;
            return true;
        } else if (modeStr == "MANUAL" || modeStr == "manual") {
            currentMode_ = SystemMode::MANUAL;
            return true;
        }
        return false;
    }

    std::string getModeString() const {
        return (currentMode_ == SystemMode::AUTO) ? "AUTO" : "MANUAL";
    }

private:
    SystemMode currentMode_;
};