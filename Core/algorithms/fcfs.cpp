/**
 * @file Core/algorithms/fcfs.cpp
 * @brief Implementación del algoritmo de planificación FCFS (First-Come, First-Served).
 *
 * Estructura de datos principal:
 *   - std::queue<Process*> (FIFO): garantiza que el primer proceso en entrar a la
 *     cola de listos sea el primero en recibir la CPU.
 *
 * Complejidad temporal:
 *   - Cada proceso entra y sale de la cola exactamente una vez -> O(n) en el bucle
 *     de despacho (más O(n log n) del ordenamiento inicial en Scheduler).
 */

#include "Core/algorithms/fcfs.h"

#include <queue>
#include <utility>

FCFS::FCFS(std::vector<Process> processes)
    : Scheduler(std::move(processes)) {}

std::string FCFS::name() const {
    return "FCFS (First-Come, First-Served)";
}

void FCFS::schedule() {
    // Cola de listos FIFO. Los punteros apuntan a elementos de processes_,
    // que permanecen estables durante toda la ejecución de Scheduler::run().
    std::queue<Process*> readyQueue;

    // Encolar procesos que ya se encuentran en estado Ready en t = 0.
    // Scheduler garantiza que processes_ está ordenado por (arrivalTime, pid).
    for (Process* p : readyProcesses()) {
        readyQueue.push(p);
    }

    while (!allFinished()) {
        // Si no hay procesos listos, la CPU permanece ociosa hasta la próxima llegada.
        if (readyQueue.empty()) {
            const int nextArrival = nextArrivalTime();
            if (nextArrival < 0) break;  // Salvaguarda defensiva

            const int prevClock = now();
            advanceIdleTo(nextArrival);

            // Incorporar los procesos que arribaron en el intervalo (prevClock, now()].
            for (Process* p : arrivalsIn(prevClock, now())) {
                readyQueue.push(p);
            }
            continue;
        }

        // Extraer el proceso más antiguo en la cola FIFO.
        Process* current = readyQueue.front();
        readyQueue.pop();

        // Despacho no apropiativo: ejecuta toda su ráfaga sin interrupciones.
        const int prevClock = now();
        execute(*current, current->remainingTime);

        // Admitir los procesos que llegaron mientras 'current' ocupaba la CPU.
        for (Process* p : arrivalsIn(prevClock, now())) {
            readyQueue.push(p);
        }
    }
}