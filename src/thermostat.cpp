#include "thermostat.h"
#include <iostream>
#include <sstream>
#include <cmath>
#include <algorithm> // For std::min and std::max on Windows

Thermostat::Thermostat(const std::string &id, const std::string &name,
                       const Common::IPAddress &ip, const Common::MACAddress &mac)
    : Common::Device(id, name, ip, mac)
{
    // Initialize with default temperatures
    current_temperature_.store(22.0f); // 22°C
    target_temperature_.store(21.0f);  // 21°C
}

float Thermostat::getCurrentTemperature() const
{
    return current_temperature_.load();
}

void Thermostat::setCurrentTemperature(float temp)
{
    current_temperature_.store(temp);
    std::cout << "Thermostat " << getName() << " (" << getIP().toString()
              << ") current temperature set to " << temp << "°C" << std::endl;
}

float Thermostat::getTargetTemperature() const
{
    return target_temperature_.load();
}

void Thermostat::setTargetTemperature(float temp)
{
    // Clamp temperature between reasonable values (10-30°C)
    float clamped = std::min(30.0f, std::max(10.0f, temp));
    target_temperature_.store(clamped);
    std::cout << "Thermostat " << getName() << " (" << getIP().toString()
              << ") target temperature set to " << clamped << "°C" << std::endl;
}

Common::Response Thermostat::processRequest(const Common::Request &request)
{
    // Create response with appropriate network information
    Common::Response response(Common::Response::Status::OK, "");

    // Set network-related fields for the response
    response.source_ip = getIP();
    response.dest_ip = request.source_ip;
    response.source_mac = getMAC();
    response.dest_mac = request.source_mac;

    if (request.action == "GET")
    {
        if (request.params.count("property"))
        {
            std::string property = request.params.at("property");

            if (property == "current_temp")
            {
                response.status = Common::Response::Status::OK;
                response.message = std::to_string(getCurrentTemperature());
            }
            else if (property == "target_temp")
            {
                response.status = Common::Response::Status::OK;
                response.message = std::to_string(getTargetTemperature());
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
            oss << "Current: " << getCurrentTemperature() << "°C, "
                << "Target: " << getTargetTemperature() << "°C";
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

            if (property == "target_temp")
            {
                try
                {
                    float temp_value = std::stof(value);
                    setTargetTemperature(temp_value);
                    response.status = Common::Response::Status::OK;
                    response.message = "Target temperature set to " +
                                       std::to_string(getTargetTemperature()) + "°C";
                }
                catch (const std::exception &e)
                {
                    response.status = Common::Response::Status::ERR;
                    response.message = "Invalid temperature value: " + value;
                }
            }
            else
            {
                response.status = Common::Response::Status::ERR;
                response.message = "Unknown property: " + property;
            }
        }
        else if (request.params.count("target_temp"))
        {
            try
            {
                float value = std::stof(request.params.at("target_temp"));
                setTargetTemperature(value);
                response.status = Common::Response::Status::OK;
                response.message = "Target temperature set to " +
                                   std::to_string(getTargetTemperature()) + "°C";
            }
            catch (const std::exception &e)
            {
                response.status = Common::Response::Status::ERR;
                response.message = "Invalid temperature value";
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

void Thermostat::deviceThread()
{
    while (!should_stop_)
    {
        std::this_thread::sleep_for(std::chrono::seconds(2));

        float current = current_temperature_.load();
        float target = target_temperature_.load();
        float diff = target - current;

        if (std::abs(diff) > 0.1f)
        {
            float adjustment = diff * 0.1f;
            float new_temp = current + adjustment;
            current_temperature_.store(new_temp);

            if (std::abs(adjustment) > 0.1f)
            {
                std::cout << "Thermostat " << getName() << " (" << getIP().toString()
                          << ") temperature changed to " << current_temperature_.load()
                          << "°C" << std::endl;
            }
        }
    }
}
