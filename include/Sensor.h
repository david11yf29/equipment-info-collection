#pragma once
#include <string>

class Sensor {
public:
    explicit Sensor(const std::string& id);
    virtual ~Sensor();

    const std::string& getId() const;

    // Pure virtual: each sensor type must implement its own read logic
    virtual double read() const = 0;
    virtual std::string unit() const = 0;

private:
    std::string id_;
};
