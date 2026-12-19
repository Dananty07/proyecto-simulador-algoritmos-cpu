#pragma once
/**
 * @file Core/algorithms/round_robin.h
 * @brief Planificación por turnos con quantum entero configurable.
 *
 * Responsable: David Apolinar (Orquestador de Conmutación y Quantum).
 * La cola sigue el orden FIFO. Las llegadas durante el turno, incluido su
 * instante final, se incorporan antes de devolver el proceso a la cola.
 */

#include <string>
#include <string_view>
#include <vector>

#include "Core/scheduler.h"

class RoundRobin : public Scheduler {
public:
    RoundRobin(std::vector<Process> processes, int quantum);

    /** Convierte la entrada de consola en un entero positivo, sin aceptar sufijos. */
    static int parseQuantum(std::string_view input);

    /** Cambia el quantum para la siguiente llamada a run(). Rechaza valores <= 0. */
    void setQuantum(int quantum);
    int quantum() const { return quantum_; }

    std::string name() const override;

protected:
    void schedule() override;

private:
    int quantum_;
};
