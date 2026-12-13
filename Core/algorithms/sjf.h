#pragma once
/**
 * @file Core/algorithms/sjf.h
 * @brief Declaración del algoritmo SJF (Shortest Job First) No Apropiativo.
 *
 * Responsable: Miguel Veliz (Estratega de Despacho No Apropiativo).
 * Política: No apropiativa. De los procesos disponibles en la cola de listos,
 *           selecciona siempre aquel con menor tiempo de ráfaga (burstTime).
 *           Criterios de desempate: menor arrivalTime y, luego, menor pid.
 */

#include <string>
#include <vector>

#include "Core/scheduler.h"

class SJF : public Scheduler {
public:
    /**
     * @brief Construye el planificador SJF validando y ordenando los procesos.
     * @param processes Lista de procesos a simular (validada por Scheduler).
     */
    explicit SJF(std::vector<Process> processes);

    /**
     * @brief Devuelve el nombre descriptivo del algoritmo.
     */
    std::string name() const override;

protected:
    /**
     * @brief Ejecuta la simulación seleccionando la menor ráfaga disponible.
     */
    void schedule() override;
};