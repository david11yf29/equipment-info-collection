#pragma once
#include "Sensor.h"
#include <memory>
#include <string>

class Alarm {
public:
    // Alarm shares ownership of the sensor — does NOT take exclusive ownership
    Alarm(const std::string& name, std::shared_ptr<Sensor> sensor, double threshold);

    // Reads the sensor and prints a warning if value exceeds threshold
    void check() const;

    // How many owners currently share this sensor
    long sensorUseCount() const;

private:
    std::string name_;
    std::shared_ptr<Sensor> sensor_;
    double threshold_;
};
