#include "common.h"
#include "light.h"
#include "thermostat.h"

#include <iostream>
#include <unordered_map>
#include <vector>
#include <memory>
#include <thread>
#include <mutex>
#include <atomic>
#include <sstream>
#include <algorithm>
#include <cstring>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#endif

using namespace Common;

class DeviceManager
{
public:
    void registerDevice(std::shared_ptr<Device> device)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        devices_[device->getId()] = device;
    }

    std::shared_ptr<Device> getDevice(const std::string &id)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = devices_.find(id);
        return it != devices_.end() ? it->second : nullptr;
    }

    std::vector<std::shared_ptr<Device>> getAllDevices()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<std::shared_ptr<Device>> list;
        for (auto &[id, dev] : devices_)
            list.push_back(dev);
        return list;
    }

    void startAllDevices()
    {
        for (auto &[id, dev] : devices_)
            dev->start();
    }

    void stopAllDevices()
    {
        for (auto &[id, dev] : devices_)
            dev->stop();
    }

private:
    std::unordered_map<std::string, std::shared_ptr<Device>> devices_;
    std::mutex mutex_;
};

class Server
{
public:
    Server(int port) : port_(port), running_(false) {}

    bool start()
    {
#ifdef _WIN32
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
        {
            std::cerr << "WSAStartup failed" << std::endl;
            return false;
        }
#endif
        createDevices();

        SOCKET server_socket = socket(AF_INET, SOCK_STREAM, 0);
        if (server_socket == INVALID_SOCKET)
        {
            std::cerr << "Socket creation failed" << std::endl;
            return false;
        }

        sockaddr_in server_addr{};
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(port_);
        server_addr.sin_addr.s_addr = INADDR_ANY;

        if (bind(server_socket, (sockaddr *)&server_addr, sizeof(server_addr)) == SOCKET_ERROR)
        {
            std::cerr << "Bind failed with error: " << WSAGetLastError() << std::endl;
            closesocket(server_socket);
            return false;
        }

        if (listen(server_socket, 5) == SOCKET_ERROR)
        {
            std::cerr << "Listen failed with error: " << WSAGetLastError() << std::endl;
            closesocket(server_socket);
            return false;
        }

        std::cout << "Server started on port " << port_ << std::endl;
        running_ = true;

        std::thread([this, server_socket]()
                    {
            while (running_)
            {
                sockaddr_in client_addr;
#ifdef _WIN32
                int client_len = sizeof(client_addr);
#else
                socklen_t client_len = sizeof(client_addr);
#endif
                SOCKET client_socket = accept(server_socket, (sockaddr *)&client_addr, &client_len);
                if (client_socket != INVALID_SOCKET)
                {
                    std::thread(&Server::handleClient, this, client_socket).detach();
                }
            } })
            .detach();

        return true;
    }

    void stop()
    {
        running_ = false;
#ifdef _WIN32
        WSACleanup();
#endif
        device_manager_.stopAllDevices();
    }

private:
    void handleClient(SOCKET client_socket)
    {
        char buffer[1024];

        while (true)
        {
            memset(buffer, 0, sizeof(buffer));
            int bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
            if (bytes_received <= 0)
                break;

            std::string request_str(buffer);
            std::cout << "Received: " << request_str << std::endl;

            Request request = Request::parse(request_str);

            Response response(Response::Status::OK, "");
            auto device = device_manager_.getDevice(request.device_id);
            if (device)
            {
                response = device->processRequest(request);
            }
            else
            {
                response = Response(Response::Status::NOT_FOUND, "Device not found");
            }

            std::string response_str = response.toString();
            send(client_socket, response_str.c_str(), (int)response_str.length(), 0);
        }

        std::cout << "Client disconnected." << std::endl;

#ifdef _WIN32
        closesocket(client_socket);
#else
        close(client_socket);
#endif
    }

    void createDevices()
    {
        auto light = std::make_shared<Light>("light1", "Living Room", IPAddress(192, 168, 1, 10), MACAddress(0x00, 0x01, 0x02, 0x03, 0x04, 0x05));
        auto thermostat = std::make_shared<Thermostat>("thermostat1", "Main Thermostat", IPAddress(192, 168, 2, 10), MACAddress(0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF));
        device_manager_.registerDevice(light);
        device_manager_.registerDevice(thermostat);
        device_manager_.startAllDevices();
    }

    int port_;
    std::atomic<bool> running_;
    DeviceManager device_manager_;
};

int main()
{
    Server server(8080);
    if (!server.start())
    {
        std::cerr << "Failed to start server" << std::endl;
        return 1;
    }

    std::cout << "Press Enter to quit..." << std::endl;
    std::cin.get();

    server.stop();
    return 0;
}
