CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -O2
BUILD_DIR := build
SRC_DIR := src
TARGET := $(BUILD_DIR)/xbox-forwarder
INSPECTOR_TARGET := $(BUILD_DIR)/packet-inspector

SOURCES := $(wildcard $(SRC_DIR)/*.cpp)
SOURCES += $(wildcard $(SRC_DIR)/Inputs/*.cpp)
SOURCES := $(filter-out $(SRC_DIR)/main.cpp,$(SOURCES))
OBJECTS := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SOURCES))
MAIN_OBJECT := $(BUILD_DIR)/main.o
INSPECTOR_OBJECT := $(BUILD_DIR)/tools/PacketInspector.o

.PHONY: all clean run packet-inspector

all: $(TARGET)

$(TARGET): $(OBJECTS) $(MAIN_OBJECT)
	$(CXX) $(CXXFLAGS) $^ -o $@

packet-inspector: $(INSPECTOR_TARGET)

$(INSPECTOR_TARGET): $(INSPECTOR_OBJECT)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/tools/%.o: tools/%.cpp | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -I$(SRC_DIR) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

run: all
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR)
