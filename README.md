# ValveController

A C++ IoT application for Raspberry Pi that manages automated valve control systems using flow sensors, solenoid valves, and MQTT communication. The system monitors water flow through multiple meters and automatically controls valves based on configurable thresholds.

## Features

- **Multi-Unit Flow Monitoring**: Supports multiple flow meters with real-time flow rate and volume tracking
- **Automated Valve Control**: Intelligent valve coordination based on flow volume thresholds
- **MQTT Integration**: Remote monitoring and control capabilities via MQTT protocol
- **Dual Operating Modes**: 
  - **Auto Mode**: Automatic valve control based on sensor readings
  - **Manual Mode**: Manual control with monitoring only
- **Water Level Sensing**: Integrated water level monitoring
- **Cross-Platform Development**: Remote development and deployment to Raspberry Pi
- **Real-time Monitoring**: Live flow rate and total volume tracking

## Hardware Requirements

- Raspberry Pi (tested with Pi 4)
- Flow meters (1-inch and 2-inch supported)
- Solenoid valves for inlet and drain control
- Water level sensors
- GPIO connections for sensors and valve control

## Software Dependencies

- **pigpio**: GPIO control library for Raspberry Pi
- **mosquitto**: MQTT client library
- **OpenSSL**: Secure communication support
- **CMake 3.10+**: Build system
- **C++17 compiler**: Modern C++ features

## Project Structure

```
ValveController/
├── CMakeLists.txt          # Build configuration
├── README.md               # This file
├── include/                # Header files
│   ├── FlowMeter.h         # Flow sensor management
│   ├── SolenoidControl.h   # Valve control
│   ├── ValveCoordinator.h  # Valve logic coordination
│   ├── MqttClient.h        # MQTT communication
│   ├── SensorManager.h     # Sensor management
│   ├── WaterLevel.h        # Water level sensing
│   └── ModeManager.h       # Operating mode management
├── src/                    # Source files
│   ├── main.cpp            # Application entry point
│   ├── FlowMeter.cpp       # Flow meter implementation
│   ├── SolenoidControl.cpp # Valve control implementation
│   ├── ValveCoordinator.cpp# Coordination logic
│   ├── MqttClient.cpp      # MQTT client implementation
│   ├── SensorManager.cpp   # Sensor management
│   └── WaterLevel.cpp      # Water level implementation
├── sysroot/                # ARM libraries for cross-compilation
└── build/                  # Build artifacts
```

## Building the Project

### Prerequisites

1. Install required development tools on your development machine
2. Set up cross-compilation environment for ARM/Raspberry Pi
3. Ensure Raspberry Pi has pigpiod daemon installed

### Build Steps

1. **Clone the repository**:
   ```bash
   git clone <repository-url>
   cd ValveController
   ```

2. **Create build directory**:
   ```bash
   mkdir -p build
   cd build
   ```

3. **Configure with CMake**:
   ```bash
   cmake ..
   ```

4. **Build the project**:
   ```bash
   make -j$(nproc)
   ```

### Cross-Compilation Setup

The project is configured for cross-compilation to Raspberry Pi ARM architecture. Required libraries are included in the `sysroot/lib/` directory.

If you need to update the ARM libraries:
```bash
# Copy pigpio libraries from Raspberry Pi
scp pi@<RPI_IP>:/usr/lib/libpigpiod_if2.so* sysroot/lib/

# Copy headers
scp pi@<RPI_IP>:/usr/include/pigpiod_if2.h include/pigpio/
```

## Deployment

### Automated Deployment

The project includes CMake targets for easy deployment:

1. **Deploy binary to Raspberry Pi**:
   ```bash
   make deploy
   ```

2. **Start pigpiod daemon on Pi**:
   ```bash
   make start_pigpiod
   ```

3. **Run the application remotely**:
   ```bash
   make run
   ```

4. **Stop pigpiod daemon**:
   ```bash
   make stop_pigpiod
   ```

### Manual Deployment

1. **Copy binary to Raspberry Pi**:
   ```bash
   scp build/Sensors pi@<RPI_IP>:/home/pi/
   ```

2. **SSH to Raspberry Pi and run**:
   ```bash
   ssh pi@<RPI_IP>
   sudo pigpiod  # Start GPIO daemon
   ./Sensors <gpio_pin> <update_interval_ms>
   ```

## Configuration

### Command Line Arguments

```bash
./Sensors <gpio_pin> <update_interval_ms>
```

- `gpio_pin`: GPIO pin number for flow meter input
- `update_interval_ms`: Update interval in milliseconds (default: 1000)

### Flow Meter Calibration

Default calibration values are defined in `FlowConstants` namespace:
- 1-inch flow meter: 330 pulses per liter
- 2-inch flow meter: 12 pulses per liter

Adjust these values in `main.cpp` based on your specific flow meter specifications.

### Valve Thresholds

Configure volume thresholds for automatic valve control in the `ValveCoordinator` constructor:
- `threshold1`: First valve threshold volume
- `threshold2`: Second valve threshold volume  
- `threshold3`: Third valve threshold volume

## Operating Modes

### Auto Mode
- Monitors flow rates and volumes continuously
- Automatically controls valves based on volume thresholds
- Uses `ValveCoordinator` logic for intelligent valve management

### Manual Mode
- Monitors and displays flow data only
- No automatic valve control
- Suitable for testing and manual operation

## MQTT Integration

The system supports MQTT for remote monitoring and control:
- **Topics**: Configurable for publishing sensor data and receiving commands
- **Secure Connection**: SSL/TLS support via OpenSSL
- **Real-time Updates**: Live flow and valve status updates

## Development

### Code Style
- Modern C++17 features
- RAII resource management
- Thread-safe atomic operations
- Clear separation of concerns

### Key Classes

- **FlowMeter**: Thread-safe flow measurement with callback support
- **SolenoidControl**: GPIO-based valve control
- **ValveCoordinator**: Intelligent valve coordination logic
- **MqttClient**: Asynchronous MQTT communication
- **SensorManager**: Centralized sensor management
- **WaterLevel**: Water level monitoring

## Troubleshooting

### Common Issues

1. **Permission Denied**: Ensure pigpiod daemon is running with sudo privileges
2. **GPIO Access**: Verify GPIO pin numbers and connections
3. **Network Issues**: Check Raspberry Pi network connectivity for deployment
4. **Library Not Found**: Ensure all ARM libraries are present in sysroot/lib/

### Debugging

Enable verbose output and check:
- pigpiod daemon status: `sudo systemctl status pigpiod`
- GPIO pin states: Use pigpio utilities
- Network connectivity: `ping <RPI_IP>`

## License

Copyright (c) 2025 Saksham Madan. This project is proprietary software. Unauthorized copying or distribution is prohibited.

## Contributing

This is a private project. For questions or support, contact the project maintainer.

## Hardware Setup

### GPIO Connections
- Flow meters: Connect to specified GPIO pins with appropriate pull-up resistors
- Solenoid valves: Connect via relay modules to prevent GPIO damage
- Water level sensors: Connect according to sensor specifications

### Power Requirements
- Ensure adequate power supply for Raspberry Pi and all connected devices
- Use appropriate voltage levels for solenoid valves (typically 12V or 24V)
- Implement proper electrical isolation between control and power circuits
