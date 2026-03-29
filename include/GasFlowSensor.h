#pragma once
#include "Sensor.h"

class GasFlowSensor : public Sensor {
public:
    // min/max in sccm (standard cubic centimetres per minute) — industry-standard gas flow unit
    explicit GasFlowSensor(const std::string& id, double minSccm = 0.0, double maxSccm = 500.0);
    ~GasFlowSensor() override;

    double read() const override;
    std::string unit() const override;

private:
    double minSccm_;
    double maxSccm_;
};
