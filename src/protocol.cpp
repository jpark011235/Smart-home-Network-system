#include "common.h"
#include <sstream>

// Parse a raw request string into a structured Request object
Common::Request Common::Request::parse(const std::string &raw_request)
{
    Common::Request request;
    std::istringstream iss(raw_request);

    // Format: DEVICE_ID ACTION param1=value1 param2=value2
    iss >> request.device_id >> request.action;

    // Parse parameters
    std::string param;
    while (iss >> param)
    {
        // Check if this is a special network parameter
        if (param.substr(0, 10) == "source_ip=")
        {
            request.source_ip = Common::IPAddress(param.substr(10));
        }
        else if (param.substr(0, 8) == "dest_ip=")
        {
            request.dest_ip = Common::IPAddress(param.substr(8));
        }
        else if (param.substr(0, 11) == "source_mac=")
        {
            request.source_mac = Common::MACAddress(param.substr(11));
        }
        else if (param.substr(0, 9) == "dest_mac=")
        {
            request.dest_mac = Common::MACAddress(param.substr(9));
        }
        else
        {
            // Regular parameter
            size_t pos = param.find('=');
            if (pos != std::string::npos)
            {
                std::string key = param.substr(0, pos);
                std::string value = param.substr(pos + 1);
                request.params[key] = value;
            }
        }
    }

    return request;
}

// Convert a Request to string format
std::string Common::Request::toString() const
{
    std::ostringstream oss;
    oss << device_id << " " << action;

    // Add parameters
    for (const auto &param : params)
    {
        oss << " " << param.first << "=" << param.second;
    }

    // Add network-related fields if present
    if (!(source_ip == Common::IPAddress()))
    {
        oss << " source_ip=" << source_ip.toString();
    }

    if (!(dest_ip == Common::IPAddress()))
    {
        oss << " dest_ip=" << dest_ip.toString();
    }

    if (!(source_mac == Common::MACAddress()))
    {
        oss << " source_mac=" << source_mac.toString();
    }

    if (!(dest_mac == Common::MACAddress()))
    {
        oss << " dest_mac=" << dest_mac.toString();
    }

    return oss.str();
}

// Convert a Response to string format
std::string Common::Response::toString() const
{
    std::ostringstream oss;

    // First part is status code
    oss << (status == Status::OK ? "OK" : status == Status::ERR ? "ERROR"
                                                                : "NOT_FOUND");

    // Second part is the message
    oss << " " << message;

    // Add network-related fields if present
    if (!(source_ip == Common::IPAddress()))
    {
        oss << " source_ip=" << source_ip.toString();
    }

    if (!(dest_ip == Common::IPAddress()))
    {
        oss << " dest_ip=" << dest_ip.toString();
    }

    if (!(source_mac == Common::MACAddress()))
    {
        oss << " source_mac=" << source_mac.toString();
    }

    if (!(dest_mac == Common::MACAddress()))
    {
        oss << " dest_mac=" << dest_mac.toString();
    }

    return oss.str();
}
