#include "Sensor.h"
#include <iostream>

Sensor::Sensor(const std::string& id) : id_(id) {
    std::cout << "[Sensor] " << id_ << " — connection opened\n";
}

Sensor::~Sensor() {
    std::cout << "[Sensor] " << id_ << " — connection closed\n";
}

const std::string& Sensor::getId() const {
    return id_;
}
