#ifndef COMMON_H
#define COMMON_H

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <atomic>
#include <thread>
#include <mutex>
#include <iostream>
#include <cstdint>
#include <sstream>

#ifdef _WIN32
#define snprintf _snprintf
#define sscanf sscanf_s
#endif

namespace Common
{
    // Networking classes

    // Simple IP address class
    class IPAddress
    {
    public:
        IPAddress() : octet{0, 0, 0, 0} {}

        IPAddress(uint8_t a, uint8_t b, uint8_t c, uint8_t d)
            : octet{a, b, c, d} {}

        IPAddress(const std::string &ip_str)
        {
            // Parse IP string "a.b.c.d"
            sscanf(ip_str.c_str(), "%hhu.%hhu.%hhu.%hhu",
                   &octet[0], &octet[1], &octet[2], &octet[3]);
        }

        std::string toString() const
        {
            char buffer[16];
            snprintf(buffer, sizeof(buffer), "%d.%d.%d.%d",
                     octet[0], octet[1], octet[2], octet[3]);
            return std::string(buffer);
        }

        // Get the network part of the IP with the given subnet mask
        IPAddress getNetwork(const IPAddress &subnet_mask) const
        {
            return IPAddress(
                octet[0] & subnet_mask.octet[0],
                octet[1] & subnet_mask.octet[1],
                octet[2] & subnet_mask.octet[2],
                octet[3] & subnet_mask.octet[3]);
        }

        // Check if IP is in the same subnet
        bool isInSubnet(const IPAddress &network, const IPAddress &subnet_mask) const
        {
            return getNetwork(subnet_mask).toString() == network.getNetwork(subnet_mask).toString();
        }

        bool operator==(const IPAddress &other) const
        {
            return octet[0] == other.octet[0] &&
                   octet[1] == other.octet[1] &&
                   octet[2] == other.octet[2] &&
                   octet[3] == other.octet[3];
        }

        uint8_t octet[4];
    };

    // Simple MAC address class
    class MACAddress
    {
    public:
        MACAddress()
        {
            for (int i = 0; i < 6; i++)
                octet[i] = 0;
        }

        MACAddress(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e, uint8_t f)
            : octet{a, b, c, d, e, f} {}

        MACAddress(const std::string &mac_str)
        {
            // Parse MAC string "aa:bb:cc:dd:ee:ff"
            sscanf(mac_str.c_str(), "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",
                   &octet[0], &octet[1], &octet[2],
                   &octet[3], &octet[4], &octet[5]);
        }

        std::string toString() const
        {
            char buffer[18];
            snprintf(buffer, sizeof(buffer), "%02x:%02x:%02x:%02x:%02x:%02x",
                     octet[0], octet[1], octet[2], octet[3], octet[4], octet[5]);
            return std::string(buffer);
        }

        bool operator==(const MACAddress &other) const
        {
            for (int i = 0; i < 6; i++)
            {
                if (octet[i] != other.octet[i])
                    return false;
            }
            return true;
        }

        uint8_t octet[6];
    };

    // Subnet class
    class Subnet
    {
    public:
        Subnet(const std::string &name, const IPAddress &network, const IPAddress &subnet_mask)
            : name_(name), network_(network), subnet_mask_(subnet_mask) {}

        std::string getName() const { return name_; }
        IPAddress getNetworkAddress() const { return network_; }
        IPAddress getSubnetMask() const { return subnet_mask_; }

        // Check if an IP address belongs to this subnet
        bool containsIP(const IPAddress &ip) const
        {
            return ip.isInSubnet(network_, subnet_mask_);
        }

    private:
        std::string name_;
        IPAddress network_;
        IPAddress subnet_mask_;
    };

    // ARP table for IP to MAC mapping
    class ARPTable
    {
    public:
        void insert(const IPAddress &ip, const MACAddress &mac)
        {
            std::lock_guard<std::mutex> lock(mutex_);
            table_[ip.toString()] = mac;
        }

        bool lookup(const IPAddress &ip, MACAddress &mac) const
        {
            std::lock_guard<std::mutex> lock(mutex_);
            auto it = table_.find(ip.toString());
            if (it != table_.end())
            {
                mac = it->second;
                return true;
            }
            return false;
        }

        void clear()
        {
            std::lock_guard<std::mutex> lock(mutex_);
            table_.clear();
        }

        void print() const
        {
            std::lock_guard<std::mutex> lock(mutex_);
            std::cout << "ARP Table (" << table_.size() << " entries):" << std::endl;
            for (const auto &entry : table_)
            {
                std::cout << "  " << entry.first << " -> " << entry.second.toString() << std::endl;
            }
        }

        std::string toString() const
        {
            std::lock_guard<std::mutex> lock(mutex_);
            std::ostringstream oss;
            oss << "ARP Table (" << table_.size() << " entries):" << std::endl;
            for (const auto &entry : table_)
            {
                oss << "  " << entry.first << " -> " << entry.second.toString() << std::endl;
            }
            return oss.str();
        }

    private:
        mutable std::mutex mutex_;
        std::unordered_map<std::string, MACAddress> table_;
    };

    // Routing table entry
    struct RoutingEntry
    {
        IPAddress destination;
        IPAddress subnet_mask;
        IPAddress next_hop;
        std::string interface;
        int metric;
    };

    // Routing table
    class RoutingTable
    {
    public:
        void addRoute(const IPAddress &destination, const IPAddress &subnet_mask,
                      const IPAddress &next_hop, const std::string &interface, int metric = 1)
        {
            std::lock_guard<std::mutex> lock(mutex_);
            RoutingEntry entry = {destination, subnet_mask, next_hop, interface, metric};
            routes_.push_back(entry);
        }

        // Find the best route for a destination
        bool findRoute(const IPAddress &destination, RoutingEntry &route) const
        {
            std::lock_guard<std::mutex> lock(mutex_);

            RoutingEntry *best_route = nullptr;
            int best_metric = INT_MAX;

            for (const auto &entry : routes_)
            {
                if (destination.isInSubnet(entry.destination, entry.subnet_mask))
                {
                    if (entry.metric < best_metric)
                    {
                        best_route = const_cast<RoutingEntry *>(&entry);
                        best_metric = entry.metric;
                    }
                }
            }

            if (best_route)
            {
                route = *best_route;
                return true;
            }

            return false;
        }

        void clearRoutes()
        {
            std::lock_guard<std::mutex> lock(mutex_);
            routes_.clear();
        }

        void print() const
        {
            std::lock_guard<std::mutex> lock(mutex_);
            std::cout << "Routing Table (" << routes_.size() << " entries):" << std::endl;
            for (const auto &route : routes_)
            {
                std::cout << "  " << route.destination.toString() << "/"
                          << route.subnet_mask.toString() << " -> "
                          << route.next_hop.toString() << " via "
                          << route.interface << " (metric: " << route.metric << ")" << std::endl;
            }
        }

        std::string toString() const
        {
            std::lock_guard<std::mutex> lock(mutex_);
            std::ostringstream oss;
            oss << "Routing Table (" << routes_.size() << " entries):" << std::endl;
            for (const auto &route : routes_)
            {
                oss << "  " << route.destination.toString() << "/"
                    << route.subnet_mask.toString() << " -> "
                    << route.next_hop.toString() << " via "
                    << route.interface << " (metric: " << route.metric << ")" << std::endl;
            }
            return oss.str();
        }

    private:
        mutable std::mutex mutex_;
        std::vector<RoutingEntry> routes_;
    };

    // Simple protocol definitions
    struct Request
    {
        std::string device_id;
        std::string action;
        std::unordered_map<std::string, std::string> params;

        // Network-related fields
        IPAddress source_ip;
        IPAddress dest_ip;
        MACAddress source_mac;
        MACAddress dest_mac;

        static Request parse(const std::string &raw_request);
        std::string toString() const;
    };

    struct Response
    {
        enum Status
        {
            OK,
            ERR,
            NOT_FOUND
        };

        Status status;
        std::string message;

        // Network-related fields
        IPAddress source_ip;
        IPAddress dest_ip;
        MACAddress source_mac;
        MACAddress dest_mac;

        Response(Status s, const std::string &msg) : status(s), message(msg) {}
        std::string toString() const;
    };

    // Base Device class
    class Device
    {
    public:
        Device(const std::string &id, const std::string &name)
            : id_(id), name_(name), should_stop_(false) {}

        Device(const std::string &id, const std::string &name,
               const IPAddress &ip, const MACAddress &mac)
            : id_(id), name_(name), ip_(ip), mac_(mac), should_stop_(false) {}

        virtual ~Device()
        {
            stop();
        }

        std::string getId() const { return id_; }
        std::string getName() const { return name_; }
        IPAddress getIP() const { return ip_; }
        MACAddress getMAC() const { return mac_; }

        void setIP(const IPAddress &ip) { ip_ = ip; }
        void setMAC(const MACAddress &mac) { mac_ = mac; }

        void start()
        {
            should_stop_ = false;
            thread_ = std::thread(&Device::deviceThread, this);
            std::cout << "Started device: " << name_ << std::endl;
        }

        void stop()
        {
            if (thread_.joinable())
            {
                should_stop_ = true;
                thread_.join();
                std::cout << "Stopped device: " << name_ << std::endl;
            }
        }

        virtual Response processRequest(const Request &request) = 0;

    protected:
        virtual void deviceThread()
        {
            // Base implementation just sleeps
            while (!should_stop_)
            {
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
        }

        std::string id_;
        std::string name_;
        IPAddress ip_;
        MACAddress mac_;
        std::atomic<bool> should_stop_;
        std::thread thread_;
    };

}
#endif // COMMON_H
