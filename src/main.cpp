#include "Alarm.h"
#include "DataLogger.h"
#include "GasFlowSensor.h"
#include "PressureSensor.h"
#include "TempSensor.h"
#include <iostream>
#include <memory>

int main() {
    std::cout << "=== Equipment Sensor System Starting ===\n\n";

    DataLogger logger;

    // Sensors only logged — DataLogger is their sole owner (use_count stays at 1)
    logger.addSensor(std::make_shared<TempSensor>("TEMP-01"));
    logger.addSensor(std::make_shared<TempSensor>("TEMP-02", 50.0, 200.0));
    logger.addSensor(std::make_shared<PressureSensor>("PRESS-01"));

    // Sensors also watched by Alarms — shared_ptr enables multiple owners
    auto sharedPressure = std::make_shared<PressureSensor>("PRESS-02", 0.5, 10.0);
    auto sharedFlow     = std::make_shared<GasFlowSensor>("FLOW-01", 0.0, 500.0);

    logger.addSensor(sharedPressure);  // logger co-owns
    logger.addSensor(sharedFlow);      // logger co-owns

    // Alarms share ownership of the same sensor objects
    Alarm pressAlarm("PressureHigh", sharedPressure, 7.0);   // trigger if > 7.0 mTorr
    Alarm flowAlarm("FlowLow",       sharedFlow,     50.0);   // trigger if > 50.0 sccm

    std::cout << "\nsharedPressure use_count = " << sharedPressure.use_count()
              << "  (logger + alarm = 2 owners + this local = 3)\n";

    // --- Log all sensors ---
    std::cout << "\nLogger holds " << logger.count() << " sensors.\n";
    logger.logAll();

    // --- Check alarms ---
    std::cout << "\n--- Alarm Checks ---\n";
    pressAlarm.check();
    flowAlarm.check();

    // --- Demonstrate ref count changes ---
    std::cout << "\n=== Releasing local shared_ptr handles ===\n";
    sharedPressure.reset();  // this scope no longer needs it; logger + alarm still hold it
    sharedFlow.reset();
    std::cout << "Local handles released. Sensor objects still alive (owned by logger & alarms).\n";

    std::cout << "\n=== System shutting down ===\n";
    // logger and alarms destroyed here in reverse declaration order:
    // flowAlarm → pressAlarm → logger
    // When the last shared_ptr to each sensor drops to zero, the sensor destructor runs.
    return 0;
}
