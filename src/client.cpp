#include "common.h"
#include <iostream>
#include <string>
#include <sstream>
#include <cstring>

#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib") // Winsock library

class Client
{
public:
    Client(const std::string &host, int port)
        : host_(host), port_(port), connected_(false), socket_(INVALID_SOCKET)
    {
        client_ip_ = Common::IPAddress(192, 168, 0, 100);
        client_mac_ = Common::MACAddress(0x00, 0x11, 0x22, 0x33, 0x44, 0x55);
    }

    ~Client()
    {
        disconnect();
    }

    bool connect()
    {
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
        {
            std::cerr << "WSAStartup failed" << std::endl;
            return false;
        }

        socket_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (socket_ == INVALID_SOCKET)
        {
            std::cerr << "Error creating socket" << std::endl;
            WSACleanup();
            return false;
        }

        sockaddr_in server_addr;
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(port_);
        inet_pton(AF_INET, host_.c_str(), &server_addr.sin_addr);

        if (::connect(socket_, (sockaddr *)&server_addr, sizeof(server_addr)) == SOCKET_ERROR)
        {
            std::cerr << "Connection failed" << std::endl;
            closesocket(socket_);
            WSACleanup();
            return false;
        }

        connected_ = true;
        std::cout << "Connected to server: " << host_ << ":" << port_ << std::endl;
        return true;
    }

    void disconnect()
    {
        if (connected_ && socket_ != INVALID_SOCKET)
        {
            closesocket(socket_);
            WSACleanup();
            socket_ = INVALID_SOCKET;
            connected_ = false;
            std::cout << "Disconnected from server" << std::endl;
        }
    }

    Common::Response sendRequest(const Common::Request &request)
    {
        if (!connected_ || socket_ == INVALID_SOCKET)
        {
            return Common::Response(Common::Response::Status::ERR, "Not connected to server");
        }

        Common::Request req = request;
        req.source_ip = client_ip_;
        req.source_mac = client_mac_;
        std::string request_str = req.toString();

        std::cout << "Sending request: " << request_str << std::endl;

        if (send(socket_, request_str.c_str(), (int)request_str.length(), 0) == SOCKET_ERROR)
        {
            return Common::Response(Common::Response::Status::ERR, "Failed to send request");
        }

        DWORD timeout = 5000;
        setsockopt(socket_, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout, sizeof(timeout));

        char buffer[1024] = {0};
        int bytes_read = recv(socket_, buffer, sizeof(buffer) - 1, 0);

        if (bytes_read <= 0)
        {
            std::cerr << "Error receiving response" << std::endl;
            disconnect();
            return Common::Response(Common::Response::Status::ERR, "Failed to receive response");
        }

        buffer[bytes_read] = '\0';
        std::cout << "Server response: " << buffer << std::endl;

        std::string status_str;
        std::istringstream iss(buffer);
        iss >> status_str;

        if (status_str == "OK")
            return Common::Response(Common::Response::Status::OK, "");
        else if (status_str == "ERROR")
            return Common::Response(Common::Response::Status::ERR, "");
        else
            return Common::Response(Common::Response::Status::NOT_FOUND, "");
    }

    Common::Response listDevices()
    {
        Common::Request request;
        request.device_id = "SYSTEM";
        request.action = "LIST";
        return sendRequest(request);
    }

    Common::Response getSubnets()
    {
        Common::Request request;
        request.device_id = "SYSTEM";
        request.action = "SUBNETS";
        return sendRequest(request);
    }

    Common::Response getARPTable()
    {
        Common::Request request;
        request.device_id = "SYSTEM";
        request.action = "ARP";
        return sendRequest(request);
    }

    Common::Response getRoutingTable()
    {
        Common::Request request;
        request.device_id = "SYSTEM";
        request.action = "ROUTES";
        return sendRequest(request);
    }

    Common::Response getDeviceStatus(const std::string &device_id)
    {
        Common::Request request;
        request.device_id = device_id;
        request.action = "GET";
        return sendRequest(request);
    }

    Common::Response getDeviceIP(const std::string &ip_str)
    {
        Common::Request request;
        request.device_id = "SYSTEM";
        request.action = "GETIP";
        request.params["ip"] = ip_str;
        return sendRequest(request);
    }

    Common::Response getProperty(const std::string &device_id, const std::string &property)
    {
        Common::Request request;
        request.device_id = device_id;
        request.action = "GET";
        request.params["property"] = property;
        return sendRequest(request);
    }

    Common::Response setProperty(const std::string &device_id, const std::string &property, const std::string &value)
    {
        Common::Request request;
        request.device_id = device_id;
        request.action = "SET";
        request.params["property"] = property;
        request.params["value"] = value;
        return sendRequest(request);
    }

private:
    std::string host_;
    int port_;
    bool connected_;
    SOCKET socket_;
    Common::IPAddress client_ip_;
    Common::MACAddress client_mac_;
};

// === Helper and Main ===

void printHelp()
{
    std::cout << "Smart Home Client Commands:\n"
              << "  help                      - Show this help\n"
              << "  list                      - List all devices\n"
              << "  subnets                   - List all subnets and their devices\n"
              << "  arp                       - Show ARP table\n"
              << "  routes                    - Show routing table\n"
              << "  get <device_id>           - Get status of a device\n"
              << "  getip <ip_address>        - Find a device by IP address\n"
              << "  get <device_id> <property>- Get a specific property of a device\n"
              << "  set <device_id> <property> <value> - Set a property on a device\n"
              << "  exit/quit                 - Exit the client\n";
}

int main(int argc, char *argv[])
{
    std::string server_host = "127.0.0.1";
    int server_port = 8080;

    if (argc >= 2)
        server_host = argv[1];
    if (argc >= 3)
        server_port = std::stoi(argv[2]);

    Client client(server_host, server_port);
    if (!client.connect())
    {
        std::cerr << "Failed to connect to server" << std::endl;
        return 1;
    }

    std::cout << "Smart Home Client (Windows Version)\n";
    std::cout << "Type 'help' for a list of commands\n";

    std::string line;
    while (true)
    {
        std::cout << "> ";
        std::getline(std::cin, line);
        std::istringstream iss(line);
        std::string command;
        iss >> command;

        if (command == "exit" || command == "quit")
            break;
        else if (command == "help")
            printHelp();
        else if (command == "list")
            client.listDevices();
        else if (command == "subnets")
            client.getSubnets();
        else if (command == "arp")
            client.getARPTable();
        else if (command == "routes")
            client.getRoutingTable();
        else if (command == "get")
        {
            std::string id, property;
            iss >> id >> property;
            if (id.empty())
            {
                std::cout << "Device ID required\n";
                continue;
            }
            if (property.empty())
                client.getDeviceStatus(id);
            else
                client.getProperty(id, property);
        }
        else if (command == "getip")
        {
            std::string ip;
            iss >> ip;
            if (ip.empty())
                std::cout << "IP address required\n";
            else
                client.getDeviceIP(ip);
        }
        else if (command == "set")
        {
            std::string id, property, value;
            iss >> id >> property;
            std::getline(iss, value);
            value = value.substr(value.find_first_not_of(" \t"));
            if (id.empty() || property.empty() || value.empty())
            {
                std::cout << "Usage: set <id> <property> <value>\n";
                continue;
            }
            std::cout << "Setting " << id << " " << property << " to '" << value << "'\n";
            client.setProperty(id, property, value);
        }
        else
        {
            std::cout << "Unknown command. Type 'help'.\n";
        }
    }

    client.disconnect();
    return 0;
}
