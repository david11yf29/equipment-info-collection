#include "TempSensor.h"
#include <iostream>
#include <random>
#include <string>

TempSensor::TempSensor(const std::string& id, double minC, double maxC)
    : Sensor(id), minC_(minC), maxC_(maxC) {
    std::cout << "[TempSensor] " << getId() << " — range [" << minC_ << ", " << maxC_ << "] °C\n";
}

TempSensor::~TempSensor() {
    std::cout << "[TempSensor] " << getId() << " — destroyed\n";
}

double TempSensor::read() const {
    // thread_local so each thread gets its own engine — safe and realistic
    thread_local static std::mt19937 rng{std::random_device{}()};
    std::uniform_real_distribution<double> dist(minC_, maxC_);
    return dist(rng);
}

std::string TempSensor::unit() const {
    return "°C";
}
