#include "PressureSensor.h"
#include <iostream>
#include <random>
#include <string>

PressureSensor::PressureSensor(const std::string& id, double minMTorr, double maxMTorr)
    : Sensor(id), minMTorr_(minMTorr), maxMTorr_(maxMTorr) {
    std::cout << "[PressureSensor] " << getId() << " — range [" << minMTorr_ << ", " << maxMTorr_ << "] mTorr\n";
}

PressureSensor::~PressureSensor() {
    std::cout << "[PressureSensor] " << getId() << " — destroyed\n";
}

double PressureSensor::read() const {
    thread_local static std::mt19937 rng{std::random_device{}()};
    std::uniform_real_distribution<double> dist(minMTorr_, maxMTorr_);
    return dist(rng);
}

std::string PressureSensor::unit() const {
    return "mTorr";
}
