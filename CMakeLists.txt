cmake_minimum_required(VERSION 3.10.0)
project(Sensors VERSION 0.1.0 LANGUAGES C CXX)

# ---------------------
# C++ standard
# ---------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------
# Source & headers
# ---------------------
include_directories(include)

file(GLOB_RECURSE SOURCES "src/*.cpp" "src/*.c")
file(GLOB_RECURSE HEADERS "include/*.h" "include/*.hpp")

# ---------------------
# Raspberry Pi deployment configuration
# ---------------------
set(RPI_HOST "100.78.166.58" CACHE STRING "Raspberry Pi hostname or IP address")
set(RPI_USER "pi" CACHE STRING "Raspberry Pi username")
set(RPI_TARGET_DIR "/home/pi" CACHE STRING "Target directory on Raspberry Pi")

# ---------------------
# pigpio configuration for dockercross
# ---------------------
set(PIGPIO_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/include/pigpio" CACHE PATH "pigpio headers directory")
set(PIGPIO_SYSROOT_LIB "${CMAKE_SOURCE_DIR}/sysroot/lib" CACHE PATH "ARM sysroot lib directory containing pigpio libraries")

# Check if required headers exist
if(NOT EXISTS "${PIGPIO_INCLUDE_DIR}/pigpiod_if2.h")
    message(WARNING "pigpiod_if2.h not found at ${PIGPIO_INCLUDE_DIR}/pigpiod_if2.h")
    message(STATUS "To get headers, run: scp ${RPI_USER}@${RPI_HOST}:/usr/include/pigpiod_if2.h include/pigpio/")
endif()

# Check if required libraries exist
if(NOT EXISTS "${PIGPIO_SYSROOT_LIB}/libpigpiod_if2.so")
    message(WARNING "libpigpiod_if2.so not found in ${PIGPIO_SYSROOT_LIB}")
    message(STATUS "To get libraries, run: scp ${RPI_USER}@${RPI_HOST}:/usr/lib/libpigpiod_if2.so* sysroot/lib/")
endif()

# ---------------------
# Build configuration
# ---------------------
add_executable(Sensors ${SOURCES} ${HEADERS})
target_compile_features(Sensors PRIVATE cxx_std_17)
target_compile_options(Sensors PRIVATE -O2)
target_include_directories(Sensors PRIVATE "${PIGPIO_INCLUDE_DIR}" "${CMAKE_SOURCE_DIR}/include")

# Find and link libpigpiod_if2, libmosquitto, and OpenSSL
find_library(PIGPIOD_IF2_LIB pigpiod_if2 PATHS "${PIGPIO_SYSROOT_LIB}" NO_DEFAULT_PATH REQUIRED)
find_library(MOSQUITTO_LIB mosquitto PATHS "${PIGPIO_SYSROOT_LIB}" NO_DEFAULT_PATH REQUIRED)
find_library(SSL_LIB ssl PATHS "${PIGPIO_SYSROOT_LIB}" NO_DEFAULT_PATH REQUIRED)
find_library(CRYPTO_LIB crypto PATHS "${PIGPIO_SYSROOT_LIB}" NO_DEFAULT_PATH REQUIRED)
target_link_libraries(Sensors PRIVATE "${PIGPIOD_IF2_LIB}" "${MOSQUITTO_LIB}" "${SSL_LIB}" "${CRYPTO_LIB}" pthread)

# Set runtime library search path
set_target_properties(Sensors PROPERTIES
    BUILD_WITH_INSTALL_RPATH ON
    INSTALL_RPATH "\$ORIGIN"
)

# ---------------------
# Deployment targets
# ---------------------
add_custom_target(deploy
    COMMAND scp -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null -F /dev/null ${CMAKE_BINARY_DIR}/Sensors ${RPI_USER}@${RPI_HOST}:${RPI_TARGET_DIR}/
    DEPENDS Sensors
    COMMENT "Deploying Sensors binary to Raspberry Pi at ${RPI_USER}@${RPI_HOST}:${RPI_TARGET_DIR}/"
    VERBATIM
)

add_custom_target(run
    COMMAND ssh -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null -F /dev/null ${RPI_USER}@${RPI_HOST} "${RPI_TARGET_DIR}/Sensors 17 1000"
    COMMENT "Running Sensors on Raspberry Pi (no sudo needed with pigpiod_if2!)"
    VERBATIM
)

# Helper target to start pigpiod on the Pi
add_custom_target(start_pigpiod
    COMMAND ssh -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null -F /dev/null ${RPI_USER}@${RPI_HOST} "sudo pigpiod"
    COMMENT "Starting pigpiod daemon on Raspberry Pi"
    VERBATIM
)

# Helper target to stop pigpiod on the Pi
add_custom_target(stop_pigpiod
    COMMAND ssh -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null -F /dev/null ${RPI_USER}@${RPI_HOST} "sudo killall pigpiod"
    COMMENT "Stopping pigpiod daemon on Raspberry Pi"
    VERBATIM
)

