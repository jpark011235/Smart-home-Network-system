CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pthread -Isrc
LDFLAGS = -lws2_32
SRC_DIR = src
BIN_DIR = bin

CLIENT_EXE = $(BIN_DIR)/client.exe
SERVER_EXE = $(BIN_DIR)/server.exe

COMMON_SRCS = $(SRC_DIR)/protocol.cpp
CLIENT_SRCS = $(SRC_DIR)/client.cpp $(COMMON_SRCS)
SERVER_SRCS = $(SRC_DIR)/server.cpp $(SRC_DIR)/light.cpp $(SRC_DIR)/thermostat.cpp $(COMMON_SRCS)

# Compatible directory creation for MSYS2
$(shell mkdir -p $(BIN_DIR))

all: $(SERVER_EXE) $(CLIENT_EXE)

$(CLIENT_EXE): $(CLIENT_SRCS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

$(SERVER_EXE): $(SERVER_SRCS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

clean:
	rm -f $(BIN_DIR)/*.exe

.PHONY: all clean
