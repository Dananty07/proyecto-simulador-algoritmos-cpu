#pragma once
/**
 * @file Core/scheduler.h
 * @brief Clase base abstracta de todos los algoritmos de planificación.
 *
 * Responsable: Manuel Rodríguez (Forjador del Núcleo y Estructuras PCB).
 * Scheduler lleva el reloj de la simulación, el historial del diagrama de Gantt
 * y las llegadas de los procesos. FCFS, SJF, RoundRobin y Priority heredan de
 * esta clase e implementan solo name() y schedule(), la política de cada uno.
 */

#include <string>
#include <vector>

#include "Core/process.h"

/**
 * @brief Un bloque del diagrama de Gantt: el intervalo [start, end) en que corre pid.
 */
struct GanttEntry {
    static constexpr int kIdlePid = -1;  ///< pid que representa la CPU ociosa.

    int pid;    ///< Proceso que ocupa la CPU, o kIdlePid si está ociosa.
    int start;  ///< Inicio del bloque (incluido).
    int end;    ///< Fin del bloque (excluido).

    bool isIdle() const { return pid == kIdlePid; }
    int duration() const { return end - start; }
};

class Scheduler {
public:
    /**
     * @brief Valida la lista y la ordena por llegada y luego por PID.
     * @throws std::invalid_argument si la lista está vacía o hay PIDs repetidos.
     */
    explicit Scheduler(std::vector<Process> processes);
    virtual ~Scheduler() = default;

    /**
     * @brief Reinicia el estado y ejecuta la simulación completa.
     *
     * Se puede llamar varias veces sobre el mismo objeto.
     * @throws std::logic_error si el algoritmo termina con procesos pendientes.
     */
    void run();

    /** @brief Nombre del algoritmo, para mostrarlo en tablas y reportes. */
    virtual std::string name() const = 0;

    // --- Resultados (para metrics.cpp y la interfaz) ---
    const std::vector<Process>&    processes() const { return processes_; }
    const std::vector<GanttEntry>& gantt()     const { return gantt_; }
    int totalTime() const { return clock_; }     ///< Instante final de la simulación.
    int contextSwitches() const;                 ///< Cambios entre procesos distintos (sin contar la CPU ociosa).
    const Process* findProcess(int pid) const;   ///< nullptr si no existe.

protected:
    /**
     * @brief Política de planificación de cada algoritmo.
     *
     * Debe terminar con todos los procesos en estado Terminated.
     */
    virtual void schedule() = 0;

    // --- Herramientas para los algoritmos ---

    /**
     * @brief Ejecuta p durante 'duration' unidades (como máximo, lo que le queda).
     *
     * Registra el bloque en el Gantt, avanza el reloj, marca startTime y
     * completionTime, y pasa a Ready los procesos que llegaron mientras tanto.
     * @throws std::invalid_argument si duration <= 0.
     * @throws std::logic_error si p ya terminó o todavía no ha llegado.
     */
    void execute(Process& p, int duration);

    /** @brief Deja la CPU ociosa hasta 'time' (si time es mayor que el reloj actual). */
    void advanceIdleTo(int time);

    /** @brief Procesos en estado Ready, en orden de llegada (desempate por PID). */
    std::vector<Process*> readyProcesses();

    /**
     * @brief Procesos con from < arrivalTime <= to.
     *
     * Útil en Round Robin para encolar los que llegaron durante un quantum
     * ANTES de reencolar al proceso desalojado.
     */
    std::vector<Process*> arrivalsIn(int from, int to);

    /** @brief Menor tiempo de llegada entre los que aún no han llegado; -1 si no queda ninguno. */
    int nextArrivalTime() const;

    bool allFinished() const;
    int  now() const { return clock_; }  ///< Instante actual del reloj.

    /**
     * Lista de procesos de la simulación. Los punteros a sus elementos son
     * válidos durante toda la simulación, porque el vector no cambia de tamaño
     * dentro de run().
     */
    std::vector<Process> processes_;

private:
    void updateArrivals();                         ///< Pasa a Ready los procesos con arrivalTime <= reloj.
    void addGantt(int pid, int start, int end);    ///< Agrega un bloque, o alarga el anterior si es el mismo proceso.

    std::vector<GanttEntry> gantt_;  ///< Historial del diagrama de Gantt.
    int clock_ = 0;                  ///< Reloj de la simulación.
};