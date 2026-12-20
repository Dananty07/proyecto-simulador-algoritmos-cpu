/**
 * @file Core/algorithms/priority.cpp
 * @brief Despacho por prioridades con una cola de listos ordenada.
 */

#include "Core/algorithms/priority.h"

#include <algorithm>
#include <limits>
#include <queue>
#include <stdexcept>
#include <utility>

namespace {

// En una priority_queue, devolver true indica que el primer proceso
// queda detrás del segundo. El valor de prioridad más bajo sale primero.
struct PriorityComparator {
    bool operator()(const Process* a, const Process* b) const {
        if (a->priority != b->priority)
            return a->priority > b->priority;
        if (a->arrivalTime != b->arrivalTime)
            return a->arrivalTime > b->arrivalTime;
        return a->pid > b->pid;
    }
};

}  // namespace

Priority::Priority(std::vector<Process> processes, bool preemptive)
    : Scheduler(std::move(processes)), preemptive_(preemptive) {}

std::string Priority::name() const {
    return preemptive_ ? "Prioridades (apropiativo)" : "Prioridades (no apropiativo)";
}

void Priority::schedule() {
    std::priority_queue<Process*, std::vector<Process*>, PriorityComparator> readyQueue;
    for (Process* process : readyProcesses()) {
        readyQueue.push(process);
    }

    while (!allFinished()) {
        if (readyQueue.empty()) {
            const int nextArrival = nextArrivalTime();
            if (nextArrival < 0) break;

            // Si no hay listos, el reloj avanza directamente a la próxima llegada.
            advanceIdleTo(nextArrival);
            for (Process* process : readyProcesses()) {
                readyQueue.push(process);
            }
            continue;
        }

        Process* selected = readyQueue.top();
        readyQueue.pop();

        const int start = now();
        int duration = selected->remainingTime;
        if (preemptive_) {
            // Reevaluar solo cuando llega alguien o termina el proceso actual.
            const int nextArrival = nextArrivalTime();
            if (nextArrival >= 0) {
                duration = std::min(duration, nextArrival - start);
            }
        }

        if (duration > std::numeric_limits<int>::max() - start) {
            throw std::overflow_error("Prioridades: la simulación excede el rango del reloj");
        }
        execute(*selected, duration);

        for (Process* arrival : arrivalsIn(start, now())) {
            readyQueue.push(arrival);
        }
        // Si queda trabajo, compite con los recién llegados. En un empate
        // conserva su turno por antigüedad y Scheduler une los bloques contiguos.
        if (!selected->isFinished()) {
            readyQueue.push(selected);
        }
    }
}
