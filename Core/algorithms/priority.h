#pragma once
/**
 * @file Core/algorithms/priority.h
 * @brief Planificación por prioridades, con o sin desalojo.
 *
 * Responsable: David Apolinar (Orquestador de Conmutación y Quantum).
 * Un valor numérico menor indica mayor prioridad, según Core/process.h.
 * En caso de empate se respeta el orden de llegada y luego el PID menor.
 */

#include <string>
#include <vector>

#include "Core/scheduler.h"

class Priority : public Scheduler {
public:
    /** Por defecto, una prioridad superior interrumpe la ejecución. Use false para evitarlo. */
    explicit Priority(std::vector<Process> processes, bool preemptive = true);

    std::string name() const override;

protected:
    void schedule() override;

private:
    bool preemptive_;
};
