#ifndef THERMOSTAT_H
#define THERMOSTAT_H

#include "common.h"

class Thermostat : public Common::Device
{
public:
    Thermostat(const std::string &id, const std::string &name,
               const Common::IPAddress &ip, const Common::MACAddress &mac);

    // Thermostat-specific functionality
    float getCurrentTemperature() const;
    void setCurrentTemperature(float temp); // Used for simulation

    float getTargetTemperature() const;
    void setTargetTemperature(float temp);

    // Override from Device
    Common::Response processRequest(const Common::Request &request) override;

protected:
    // Thread function that simulates the thermostat operation
    void deviceThread() override;

private:
    std::atomic<float> current_temperature_;
    std::atomic<float> target_temperature_;
};

#endif // THERMOSTAT_H