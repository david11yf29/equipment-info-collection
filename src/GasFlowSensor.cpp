#include "GasFlowSensor.h"
#include <iostream>
#include <random>
#include <string>

GasFlowSensor::GasFlowSensor(const std::string& id, double minSccm, double maxSccm)
    : Sensor(id), minSccm_(minSccm), maxSccm_(maxSccm) {
    std::cout << "[GasFlowSensor] " << getId() << " — range [" << minSccm_ << ", " << maxSccm_ << "] sccm\n";
}

GasFlowSensor::~GasFlowSensor() {
    std::cout << "[GasFlowSensor] " << getId() << " — destroyed\n";
}

double GasFlowSensor::read() const {
    thread_local static std::mt19937 rng{std::random_device{}()};
    std::uniform_real_distribution<double> dist(minSccm_, maxSccm_);
    return dist(rng);
}

std::string GasFlowSensor::unit() const {
    return "sccm";
}
