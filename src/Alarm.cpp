#include "Alarm.h"
#include <iostream>
#include <iomanip>

Alarm::Alarm(const std::string& name, std::shared_ptr<Sensor> sensor, double threshold)
    : name_(name), sensor_(std::move(sensor)), threshold_(threshold) {
    std::cout << "[Alarm] " << name_ << " — watching sensor '"
              << sensor_->getId() << "', threshold=" << threshold_ << " " << sensor_->unit() << "\n";
}

void Alarm::check() const {
    double value = sensor_->read();
    std::cout << std::fixed << std::setprecision(2);
    if (value > threshold_) {
        std::cout << "  [ALARM] " << name_ << " TRIGGERED: "
                  << sensor_->getId() << " = " << value << " " << sensor_->unit()
                  << " > threshold " << threshold_ << "\n";
    } else {
        std::cout << "  [Alarm] " << name_ << " OK: "
                  << sensor_->getId() << " = " << value << " " << sensor_->unit() << "\n";
    }
}

long Alarm::sensorUseCount() const {
    return sensor_.use_count();
}
