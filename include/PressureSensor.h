#pragma once
#include "Sensor.h"

class PressureSensor : public Sensor {
public:
    // min/max in mTorr (milliTorr) — typical vacuum process range
    explicit PressureSensor(const std::string& id, double minMTorr = 1.0, double maxMTorr = 100.0);
    ~PressureSensor() override;

    double read() const override;
    std::string unit() const override;

private:
    double minMTorr_;
    double maxMTorr_;
};
