CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -pthread
INCLUDES := -Iinclude
LDFLAGS := -pthread

BUILD_DIR := build
SRC_DIR := src

SERVER_TARGET := $(BUILD_DIR)/server
CLIENT_TARGET := $(BUILD_DIR)/client

SERVER_SRC := $(SRC_DIR)/server.cpp
CLIENT_SRC := $(SRC_DIR)/client_menu.cpp

all: $(SERVER_TARGET) $(CLIENT_TARGET)

$(SERVER_TARGET): $(SERVER_SRC)
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $^ -o $@ $(LDFLAGS)

$(CLIENT_TARGET): $(CLIENT_SRC)
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $^ -o $@ $(LDFLAGS)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean
