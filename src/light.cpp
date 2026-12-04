#include "light.h"
#include <iostream>
#include <sstream>
#include <algorithm> // for std::min and std::max

Light::Light(const std::string &id, const std::string &name,
             const Common::IPAddress &ip, const Common::MACAddress &mac)
    : Common::Device(id, name, ip, mac), power_(false), brightness_(50)
{
}

bool Light::isPowered() const
{
    return power_.load();
}

void Light::setPower(bool on)
{
    power_.store(on);
    std::cout << "Light " << getName() << " (" << getIP().toString() << ") power set to "
              << (on ? "ON" : "OFF") << std::endl;
}

int Light::getBrightness() const
{
    return brightness_.load();
}

void Light::setBrightness(int level)
{
    int clamped = std::min(100, std::max(0, level));
    brightness_.store(clamped);
    std::cout << "Light " << getName() << " (" << getIP().toString() << ") brightness set to "
              << clamped << "%" << std::endl;
}

Common::Response Light::processRequest(const Common::Request &request)
{
    Common::Response response(Common::Response::Status::OK, "");

    response.source_ip = getIP();
    response.dest_ip = request.source_ip;
    response.source_mac = getMAC();
    response.dest_mac = request.source_mac;

    if (request.action == "GET")
    {
        if (request.params.count("property"))
        {
            std::string property = request.params.at("property");

            if (property == "power")
            {
                response.status = Common::Response::Status::OK;
                response.message = isPowered() ? "ON" : "OFF";
            }
            else if (property == "brightness")
            {
                response.status = Common::Response::Status::OK;
                response.message = std::to_string(getBrightness());
            }
            else
            {
                response.status = Common::Response::Status::ERR;
                response.message = "Unknown property: " + property;
            }
        }
        else
        {
            std::ostringstream oss;
            oss << "Power: " << (isPowered() ? "ON" : "OFF")
                << ", Brightness: " << getBrightness() << "%";
            response.status = Common::Response::Status::OK;
            response.message = oss.str();
        }
    }
    else if (request.action == "SET")
    {
        if (request.params.count("property") && request.params.count("value"))
        {
            std::string property = request.params.at("property");
            std::string value = request.params.at("value");

            if (property == "power")
            {
                if (value == "ON" || value == "on" || value == "1")
                {
                    setPower(true);
                    response.status = Common::Response::Status::OK;
                    response.message = "Power set to ON";
                }
                else if (value == "OFF" || value == "off" || value == "0")
                {
                    setPower(false);
                    response.status = Common::Response::Status::OK;
                    response.message = "Power set to OFF";
                }
                else
                {
                    response.status = Common::Response::Status::ERR;
                    response.message = "Invalid power value: " + value;
                }
            }
            else if (property == "brightness")
            {
                try
                {
                    int brightness_value = std::stoi(value);
                    setBrightness(brightness_value);
                    response.status = Common::Response::Status::OK;
                    response.message = "Brightness set to " + std::to_string(getBrightness());
                }
                catch (const std::exception &e)
                {
                    response.status = Common::Response::Status::ERR;
                    response.message = "Invalid brightness value: " + value;
                }
            }
            else
            {
                response.status = Common::Response::Status::ERR;
                response.message = "Unknown property: " + property;
            }
        }
        else if (request.params.count("power"))
        {
            std::string value = request.params.at("power");
            if (value == "ON" || value == "on" || value == "1")
            {
                setPower(true);
                response.status = Common::Response::Status::OK;
                response.message = "Power set to ON";
            }
            else if (value == "OFF" || value == "off" || value == "0")
            {
                setPower(false);
                response.status = Common::Response::Status::OK;
                response.message = "Power set to OFF";
            }
            else
            {
                response.status = Common::Response::Status::ERR;
                response.message = "Invalid power value: " + value;
            }
        }
        else if (request.params.count("brightness"))
        {
            try
            {
                int value = std::stoi(request.params.at("brightness"));
                setBrightness(value);
                response.status = Common::Response::Status::OK;
                response.message = "Brightness set to " + std::to_string(getBrightness());
            }
            catch (const std::exception &e)
            {
                response.status = Common::Response::Status::ERR;
                response.message = "Invalid brightness value";
            }
        }
        else
        {
            response.status = Common::Response::Status::ERR;
            response.message = "No property specified";
        }
    }
    else
    {
        response.status = Common::Response::Status::ERR;
        response.message = "Unknown action: " + request.action;
    }

    return response;
}

void Light::deviceThread()
{
    while (!should_stop_)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));

        if (isPowered())
        {
            // Simulated behavior when light is on
        }
    }
}
