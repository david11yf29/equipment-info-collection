#include "DataLogger.h"
#include <iomanip>
#include <iostream>

void DataLogger::addSensor(std::shared_ptr<Sensor> sensor) {
    sensors_.push_back(std::move(sensor));
}

void DataLogger::logAll() const {
    std::cout << "\n--- Sensor Log (" << sensors_.size() << " sensors) ---\n";
    std::cout << std::fixed << std::setprecision(2);
    for (const auto& s : sensors_) {
        std::cout << "  [" << s->getId() << "] " << s->read() << " " << s->unit() << "\n";
    }
    std::cout << "-----------------------------------\n";
}

std::size_t DataLogger::count() const {
    return sensors_.size();
}
