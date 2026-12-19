CXX      ?= g++
CXXFLAGS ?= -std=c++20 -Wall -Wextra -Wpedantic -O2 -I.
TARGET   := simulador
BUILD    := build

# Utils/ se agrega aqui cuando este corregido: $(wildcard Utils/*.cpp)
SRC := main.cpp $(wildcard Core/*.cpp) $(wildcard Core/algorithms/*.cpp) $(wildcard UI/*.cpp)
OBJ := $(SRC:%.cpp=$(BUILD)/%.o)

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(BUILD)/%.o: %.cpp
	mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD) $(TARGET)

-include $(OBJ:.o=.d)
