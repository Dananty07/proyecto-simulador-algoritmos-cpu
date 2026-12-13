#pragma once
/**
 * @file Core/algorithms/fcfs.h
 * @brief Declaración del algoritmo de planificación FCFS (First-Come, First-Served).
 *
 * Responsable: Miguel Veliz (Estratega de Despacho No Apropiativo).
 * Política: No apropiativa. Los procesos se despachan en estricto orden de llegada
 *           utilizando una cola FIFO (std::queue). Ante empates en el tiempo de
 *           llegada, se desempata por PID ascendente.
 */

#include <string>
#include <vector>

#include "Core/scheduler.h"

class FCFS : public Scheduler {
public:
    /**
     * @brief Construye el planificador FCFS validando y ordenando los procesos.
     * @param processes Lista de procesos a simular (validada por Scheduler).
     */
    explicit FCFS(std::vector<Process> processes);

    /**
     * @brief Devuelve el nombre descriptivo del algoritmo.
     */
    std::string name() const override;

protected:
    /**
     * @brief Ejecuta la simulación bajo política FIFO sin expulsión.
     */
    void schedule() override;
};