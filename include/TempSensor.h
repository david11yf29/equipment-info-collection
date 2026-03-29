#pragma once
#include "Sensor.h"

class TempSensor : public Sensor {
public:
    // min/max define the simulated operating range in Celsius
    explicit TempSensor(const std::string& id, double minC = 20.0, double maxC = 120.0);
    ~TempSensor() override;

    double read() const override;
    std::string unit() const override;

private:
    double minC_;
    double maxC_;
};
