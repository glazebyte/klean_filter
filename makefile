CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g 
PKGS = glib-2.0 libpipewire-0.3
# Directories
SRC_DIR := src
BUILD_DIR := build
INCLUDE_DIR := include

PKGFLAGS += $(shell  pkg-config --cflags $(PKGS))
LDLIBS += $(shell pkg-config --libs $(PKGS))

SRCS := $(wildcard $(SRC_DIR)/*.cpp)
OBJS := $(SRCS:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/%.o)
TARGET := $(BUILD_DIR)/klean

# Default rule
all: $(TARGET)

# Build target
$(TARGET): $(OBJS)
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(OBJS) -o $(TARGET) $(LDLIBS)

# Compile each .cpp into .o
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@ $(PKGFLAGS) -I$(INCLUDE_DIR)

# Clean build files
clean:
	rm -rf $(BUILD_DIR)

# Run the program
run: all
	./$(TARGET)
