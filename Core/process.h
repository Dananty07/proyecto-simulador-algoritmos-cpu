#pragma once
// Core/process.h — Bloque de Control de Procesos (PCB)

#include <string>
#include <string_view>

enum class ProcessState { New, Ready, Running, Waiting, Terminated };

std::string_view toString(ProcessState state);

struct Process {
    // --- Datos de entrada (la simulación no los modifica) ---
    int pid;
    std::string name;
    int arrivalTime;   // instante de llegada
    int burstTime;     // burst time de CPU
    int priority;      // menor número = mayor prioridad

    // --- Datos de ejecución (los actualiza Scheduler) ---
    int remainingTime;
    ProcessState state = ProcessState::New;
    int startTime = -1;       // primera vez que tomó la CPU (-1 = nunca)
    int completionTime = -1;  // instante en que terminó  (-1 = no ha terminado)

    // Lanza std::invalid_argument si los datos no son válidos.
    Process(int id, int arrival, int burst, int prio = 0, std::string label = "");

    bool hasStarted() const { return startTime >= 0; }
    bool isFinished() const { return state == ProcessState::Terminated; }

    // Devuelve el PCB a su estado inicial para poder repetir la simulación.
    void reset();
};