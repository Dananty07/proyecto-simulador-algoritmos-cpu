/**
 * @file Core/algorithms/sjf.cpp
 * @brief Implementación del algoritmo SJF (Shortest Job First) No Apropiativo.
 *
 * Estructura de datos principal:
 *   - std::priority_queue<Process*, std::vector<Process*>, SjfComparator> (Min-Heap):
 *     mantiene en el tope el proceso listo con menor burstTime en tiempo O(log n)
 *     por inserción y extracción.
 *
 * Reglas de prioridad (Min-Heap):
 *   1. Menor tiempo de ráfaga (burstTime).
 *   2. En caso de empate, menor tiempo de llegada (arrivalTime — criterio FCFS).
 *   3. Si persiste el empate, menor identificador de proceso (pid).
 */

#include "Core/algorithms/sjf.h"

#include <queue>
#include <utility>

namespace {

/**
 * @brief Comparador para construir un Min-Heap sobre punteros a Process.
 *
 * En std::priority_queue, devolver 'true' indica que 'a' tiene MENOR prioridad
 * que 'b' (por lo que 'b' emergerá antes en top()).
 */
struct SjfComparator {
    bool operator()(const Process* a, const Process* b) const {
        if (a->burstTime != b->burstTime)
            return a->burstTime > b->burstTime;
        if (a->arrivalTime != b->arrivalTime)
            return a->arrivalTime > b->arrivalTime;
        return a->pid > b->pid;
    }
};

}  // namespace

SJF::SJF(std::vector<Process> processes)
    : Scheduler(std::move(processes)) {}

std::string SJF::name() const {
    return "SJF (Shortest Job First - No Apropiativo)";
}

void SJF::schedule() {
    // Min-Heap de procesos listos ordenados por menor ráfaga de CPU.
    std::priority_queue<Process*, std::vector<Process*>, SjfComparator> readyQueue;

    // Insertar los procesos que ya llegaron en t = 0.
    for (Process* p : readyProcesses()) {
        readyQueue.push(p);
    }

    while (!allFinished()) {
        // Si la cola de listos está vacía, avanzar el reloj en estado ocioso (IDLE).
        if (readyQueue.empty()) {
            const int nextArrival = nextArrivalTime();
            if (nextArrival < 0) break;  // Salvaguarda defensiva

            const int prevClock = now();
            advanceIdleTo(nextArrival);

            for (Process* p : arrivalsIn(prevClock, now())) {
                readyQueue.push(p);
            }
            continue;
        }

        // Seleccionar el proceso listo con la ráfaga más corta.
        Process* current = readyQueue.top();
        readyQueue.pop();

        // Despacho no apropiativo: corre de forma continua hasta terminar.
        const int prevClock = now();
        execute(*current, current->remainingTime);

        // Encolar todos los procesos que arribaron durante la ejecución de 'current'.
        for (Process* p : arrivalsIn(prevClock, now())) {
            readyQueue.push(p);
        }
    }
}