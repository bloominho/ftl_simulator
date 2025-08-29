BUILD_DIR := build

CXX = g++
CXXFLAGS = -std=c++11 -Wall -g
LDFLAGS =

TARGET := $(BUILD_DIR)/ftl_simulator
SRCS := $(wildcard *.cpp)
OBJS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(SRCS))

all: $(TARGET)

$(TARGET): $(OBJS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS) $(LDFLAGS)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: %.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR)

test: clean all
	./$(BUILD_DIR)/ftl_simulator

.PHONY: all clean