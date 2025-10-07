#include <MqttClient.h>
#include <chrono>
#include <ctime>
#include <sstream>
#include <string>

// Copyright (c) 2025 Saksham Madan
//
// This file is part of a proprietary project. Unauthorized copying or distribution is prohibited.

std::string iso_utc_now() {
    std::time_t t = std::time(nullptr);
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", std::gmtime(&t));
    return std::string(buf);
}

std::string jsonExtract(const std::string& payload, const std::string& key) {
    std::string searchKey = "\"" + key + "\":";
    auto start = payload.find(searchKey);
    if (start != std::string::npos) {
        start += searchKey.length();
        auto end = payload.find(",", start);
        if (end == std::string::npos) {
            end = payload.find("}", start);
        }
        if (end != std::string::npos) {
            return payload.substr(start, end - start);
        }
    }
    return "";
}

std::string buildTelemetryJson(const std::string& ts,
                                   bool have_inlet,  double inlet_lpm,  double inlet_total,
                                   bool have_outlet, double outlet_lpm, double outlet_total,
                                   const std::string& inlet_state, const std::string& drain_state) {
    return "{ \"timestamp\": \"" + iso_utc_now() + 
           "\", \"inlet\": { \"lpm\": " + std::to_string(inlet_lpm) + 
           ", \"total\": " + std::to_string(inlet_total) + 
           ", \"state\": \"" + inlet_state + "\" }, \"outlet\": { \"lpm\": " + 
           std::to_string(outlet_lpm) + ", \"total\": " + std::to_string(outlet_total) + 
           ", \"state\": \"" + drain_state + "\" } }";
}

std::string buildAck(const std::string& valve, const std::string& cmd,
                             const std::string& result, const std::string& message) {
                                
   std::ostringstream os;
    os << "{\"ts\":\"" << iso_utc_now() << "\","
       << "\"valve\":\""   << valve   << "\","
       << "\"command\":\"" << cmd     << "\","
       << "\"result\":\""  << result  << "\","
       << "\"message\":\"" << message << "\"}";
    return os.str();
}
