CXX      ?= g++
CXXFLAGS ?= -std=c++20 -Wall -Wextra -Wpedantic -O2 -I.
TARGET   := simulador
BUILD    := build
QT_BUILD := build_qt

# Excluir archivos exclusivos de Qt para evitar doble main() o dependencia de Qt6 en CLI
UI_CLI_SRC := $(filter-out UI/main_gui.cpp UI/main_window.cpp UI/gantt_widget.cpp UI/utils_dialogs.cpp,$(wildcard UI/*.cpp))
SRC := main.cpp $(wildcard Core/*.cpp) $(wildcard Core/algorithms/*.cpp) $(wildcard Utils/*.cpp) $(UI_CLI_SRC)
OBJ := $(SRC:%.cpp=$(BUILD)/%.o)

.PHONY: all gui run clean clean-gui

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(BUILD)/%.o: %.cpp
	mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

gui:
	cmake -S . -B $(QT_BUILD)
	cmake --build $(QT_BUILD)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD) $(TARGET)

clean-gui:
	rm -rf $(QT_BUILD)

-include $(OBJ:.o=.d)