cmake_minimum_required(VERSION 3.16)
project(SimuladorCPU LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

set(CORE_SOURCES
    Core/process.cpp
    Core/scheduler.cpp
    Core/metrics.cpp
    Core/algorithms/fcfs.cpp
    Core/algorithms/sjf.cpp
    Core/algorithms/round_robin.cpp
    Core/algorithms/priority.cpp
)

set(UTILS_SOURCES
    Utils/file_handler.cpp
    Utils/process_generator.cpp
)

set(GUI_SOURCES
    UI/gantt_widget.h
    UI/gantt_widget.cpp
    UI/main_window.h
    UI/main_window.cpp
    UI/utils_dialogs.h
    UI/utils_dialogs.cpp
    UI/main_gui.cpp
)

add_executable(simulador_gui
    ${CORE_SOURCES}
    ${UTILS_SOURCES}
    ${GUI_SOURCES}
)

target_include_directories(simulador_gui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(simulador_gui PRIVATE Qt6::Widgets)