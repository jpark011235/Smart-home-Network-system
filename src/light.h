#ifndef LIGHT_H
#define LIGHT_H

#include "common.h"
#include <atomic> // Ensure atomic types are supported

class Light : public Common::Device
{
public:
    Light(const std::string &id, const std::string &name,
          const Common::IPAddress &ip, const Common::MACAddress &mac);

    // Light-specific functionality
    bool isPowered() const;
    void setPower(bool on);

    int getBrightness() const;
    void setBrightness(int level);

    // Override from Device
    Common::Response processRequest(const Common::Request &request) override;

protected:
    // Thread function that simulates the light operation
    void deviceThread() override;

private:
    std::atomic<bool> power_;
    std::atomic<int> brightness_;
};

#endif // LIGHT_H
