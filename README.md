# Smart Home Network System

A smart home system implementation with networking features including subnetting, routing, and ARP.

## Overview

This system consists of:

- A server that manages the smart home devices across multiple subnets
- A client that connects to the server to control the devices
- Two types of devices: lights and thermostats
- Networking features: IP addressing, MAC addressing, subnetting, routing, and ARP

## Network Architecture

The system implements a simple network architecture:

### Subnetting

The devices are organized into subnets based on their type:

- **Lights Subnet**: 192.168.1.0/24 (for light devices)
- **Thermostats Subnet**: 192.168.2.0/24 (for thermostat devices)
- **Security Subnet**: 192.168.3.0/24 (for future security devices)

### Routing

The system includes a routing table to direct traffic between subnets:

- Direct routes to each subnet
- A default route for external traffic

### ARP (Address Resolution Protocol)

The system maintains an ARP table to map IP addresses to MAC addresses:

- Each device registers its IP and MAC when it joins the system
- ARP lookups occur when routing requests between devices

## Features

- Control lights (power on/off, brightness)
- Control thermostats (get current temperature, set target temperature)
- Text-based protocol with network headers
- Interactive client with command-line interface
- Multi-threaded server with device simulation
- Network visibility (subnet lists, ARP table, routing table)

## Building the Project

### Prerequisites

- C++17 compatible compiler
- POSIX-compatible OS (Linux, macOS)
- pthread support

### Build Instructions

To build both the server and client:

```bash
make
```

To clean the build:

```bash
make clean
```

## Usage

### Starting the Server

```bash
./bin/server
```

The server runs on port 8080 by default and creates several example devices across different subnets.

### Starting the Client

```bash
./bin/client [server_ip] [server_port]
```

By default, the client connects to `127.0.0.1:8080` if no arguments are provided.

### Client Commands

Basic commands:

- `help` - Show help message
- `list` - List all available devices
- `exit` or `quit` - Exit the client

Network commands:

- `subnets` - List all subnets and their devices
- `arp` - Show ARP table (printed on server)
- `routes` - Show routing table (printed on server)

Device commands:

- `get <device_id>` - Get status of a device by ID
- `getip <ip_address>` - Get status of a device by IP address
- `get <device_id> <property>` - Get specific property value
- `set <device_id> <property> <value>` - Set a property value

### Examples

```
> list
> subnets
> arp
> routes
> get light1
> getip 192.168.1.10
> get thermostat1 current_temp
> set light1 power ON
> set light1 brightness 75
> set thermostat1 target_temp 22.5
```

## Project Structure

- `src/common.h` - Common definitions, Device class, and networking classes
- `src/protocol.cpp` - Protocol implementation with network support
- `src/light.h/cpp` - Light device implementation with IP/MAC
- `src/thermostat.h/cpp` - Thermostat device implementation with IP/MAC
- `src/server.cpp` - Server implementation with NetworkManager and DeviceManager
- `src/client.cpp` - Client implementation with networking support

## Network Design Details

### IP Addressing

- Each device is assigned a unique IP address within its subnet
- Lights use 192.168.1.x addresses
- Thermostats use 192.168.2.x addresses
- Future security devices would use 192.168.3.x addresses

### Subnet Masks

- All subnets use a /24 mask (255.255.255.0) allowing up to 254 devices per subnet

### Routing

- Each subnet has a direct route configured
- Traffic between devices in different subnets is routed based on destination IP
- The routing table shows all available routes and their metrics

### ARP Protocol

- The ARP table tracks IP to MAC address mappings
- When a device is registered, its IP and MAC are added to the ARP table
- Before sending a request to a device, the system performs ARP resolution
