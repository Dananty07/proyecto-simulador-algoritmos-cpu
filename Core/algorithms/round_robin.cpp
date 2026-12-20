/**
 * @file Core/algorithms/round_robin.cpp
 * @brief Turnos de CPU en una cola FIFO con quantum validado.
 */

#include "Core/algorithms/round_robin.h"

#include <algorithm>
#include <charconv>
#include <limits>
#include <queue>
#include <stdexcept>
#include <utility>

namespace {

void validateQuantum(int quantum) {
    if (quantum <= 0) {
        throw std::invalid_argument("Round Robin: el quantum debe ser mayor que cero");
    }
}

}  // namespace

int RoundRobin::parseQuantum(std::string_view input) {
    if (input.empty()) {
        throw std::invalid_argument("Round Robin: falta el quantum");
    }
    int value = 0;
    const char* end = input.data() + input.size();
    const auto result = std::from_chars(input.data(), end, value);
    // La conversión debe consumir toda la entrada. "2.5" y "2abc" no valen 2.
    if (result.ec != std::errc{} || result.ptr != end) {
        throw std::invalid_argument("Round Robin: escriba un entero positivo dentro del rango de int");
    }
    validateQuantum(value);
    return value;
}

RoundRobin::RoundRobin(std::vector<Process> processes, int quantum)
    : Scheduler(std::move(processes)) {
    setQuantum(quantum);
}

void RoundRobin::setQuantum(int quantum) {
    // Validar antes de asignar conserva el valor anterior en caso de error.
    validateQuantum(quantum);
    quantum_ = quantum;
}

std::string RoundRobin::name() const {
    return "Round Robin (q=" + std::to_string(quantum_) + ")";
}

void RoundRobin::schedule() {
    // La cola es local para que cada llamada a run() empiece desde cero.
    std::queue<Process*> readyQueue;
    for (Process* process : readyProcesses()) {
        readyQueue.push(process);
    }

    while (!allFinished()) {
        if (readyQueue.empty()) {
            const int nextArrival = nextArrivalTime();
            if (nextArrival < 0) break;

            // Tras un hueco, solo están listos los que acaban de llegar.
            advanceIdleTo(nextArrival);
            for (Process* process : readyProcesses()) {
                readyQueue.push(process);
            }
            continue;
        }

        Process* current = readyQueue.front();
        readyQueue.pop();

        const int turnStart = now();
        const int duration = std::min(quantum_, current->remainingTime);
        if (duration > std::numeric_limits<int>::max() - turnStart) {
            throw std::overflow_error("Round Robin: la simulación excede el rango del reloj");
        }
        execute(*current, duration);

        // arrivalsIn cubre (turnStart, now()]. Los que ya esperaban conservan
        // su lugar. Las nuevas llegadas pasan delante del que agotó su turno.
        for (Process* arrival : arrivalsIn(turnStart, now())) {
            readyQueue.push(arrival);
        }
        if (!current->isFinished()) {
            readyQueue.push(current);
        }
    }
}
