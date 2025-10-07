#include <pigpiod_if2.h>
#include <atomic>
#include <functional>

class WaterLevel {
public:
    using WaterLevelCallback = std::function<void(double)>;

    WaterLevel(int piHandle, unsigned gpioPin);
    ~WaterLevel();
    bool initialize();
    bool setupCallback(WaterLevelCallback callback);
    bool checkLevel();

private:
    int piHandle_;
    unsigned gpioPin_;
    WaterLevelCallback userCallback_;
    std::atomic<bool> isInitialized_;
    static void levelCallback(int pi, unsigned gpio, unsigned level, uint32_t tick, void* userData);
};