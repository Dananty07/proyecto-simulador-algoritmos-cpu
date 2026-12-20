/**
 * @file Core/process.cpp
 * @brief Implementación de Process y validación de invariantes iniciales.
 */

#include "Core/process.h"

#include <stdexcept>
#include <utility>

Process::Process(int id, int arrival, int burst, int prio, std::string label)
    : pid(id),
      name(label.empty() ? "P" + std::to_string(id) : std::move(label)),
      arrivalTime(arrival),
      burstTime(burst),
      priority(prio),
      remainingTime(burst) {
    if (id < 0)      throw std::invalid_argument("El PID no puede ser negativo");
    if (arrival < 0) throw std::invalid_argument(name + ": el tiempo de llegada no puede ser negativo");
    if (burst <= 0)  throw std::invalid_argument(name + ": la ráfaga debe ser mayor que 0");
}

void Process::reset() {
    remainingTime  = burstTime;
    state          = ProcessState::New;
    startTime      = -1;
    completionTime = -1;
}

std::string_view toString(ProcessState state) {
    switch (state) {
        case ProcessState::New:        return "Nuevo";
        case ProcessState::Ready:      return "Listo";
        case ProcessState::Running:    return "Ejecutando";
        case ProcessState::Waiting:    return "En espera";
        case ProcessState::Terminated: return "Terminado";
    }
    return "Desconocido";
}