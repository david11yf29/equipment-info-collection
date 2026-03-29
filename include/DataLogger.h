#pragma once
#include "Sensor.h"
#include <memory>
#include <vector>

class DataLogger {
public:
    // Accepts shared ownership — caller may hold other shared_ptr copies (e.g. Alarm)
    void addSensor(std::shared_ptr<Sensor> sensor);

    // Reads all sensors and prints to stdout
    void logAll() const;

    std::size_t count() const;

private:
    std::vector<std::shared_ptr<Sensor>> sensors_;
};
