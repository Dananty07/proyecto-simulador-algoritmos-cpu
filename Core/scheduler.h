#pragma once
// Core/scheduler.h — Clase base de todos los algoritmos de planificación.
// FCFS, SJF, RoundRobin y Priority heredan de aquí e implementan schedule().

#include <string>
#include <vector>

#include "Core/process.h"

// Un bloque del diagrama de Gantt: [start, end) ejecutando pid.
struct GanttEntry {
    static constexpr int kIdlePid = -1;  // CPU ociosa

    int pid;
    int start;
    int end;

    bool isIdle() const { return pid == kIdlePid; }
    int duration() const { return end - start; }
};

class Scheduler {
public:
    // Valida (lista no vacía, PIDs únicos) y ordena por llegada y luego por PID.
    explicit Scheduler(std::vector<Process> processes);
    virtual ~Scheduler() = default;

    // Reinicia el estado y ejecuta la simulación completa. Se puede llamar varias veces.
    void run();

    virtual std::string name() const = 0;

    // --- Resultados (para metrics.cpp y la interfaz) ---
    const std::vector<Process>&    processes() const { return processes_; }
    const std::vector<GanttEntry>& gantt()     const { return gantt_; }
    int totalTime() const { return clock_; }
    int contextSwitches() const;                 // cambios entre procesos distintos
    const Process* findProcess(int pid) const;   // nullptr si no existe

protected:
    // Cada algoritmo implementa su política aquí.
    // Debe terminar con todos los procesos en estado Terminated.
    virtual void schedule() = 0;

    // --- Herramientas para los algoritmos ---

    // Ejecuta p durante 'duration' unidades (como máximo, lo que le queda).
    // Registra el bloque en el Gantt, avanza el reloj, marca startTime/completionTime
    // y pasa a Ready los procesos que llegaron mientras tanto.
    void execute(Process& p, int duration);

    // Deja la CPU ociosa hasta 'time' (si time > reloj actual).
    void advanceIdleTo(int time);

    // Procesos en estado Ready, en orden de llegada (desempate por PID).
    std::vector<Process*> readyProcesses();

    // Procesos con from < arrivalTime <= to (útil en Round Robin para encolar
    // los que llegaron durante un quantum ANTES de reencolar al proceso desalojado).
    std::vector<Process*> arrivalsIn(int from, int to);

    // Menor tiempo de llegada entre los que aún no han llegado; -1 si no queda ninguno.
    int nextArrivalTime() const;

    bool allFinished() const;
    int  now() const { return clock_; }

    // Nota: los punteros a Process son válidos durante toda la simulación,
    // porque processes_ no cambia de tamaño dentro de run().
    std::vector<Process> processes_;

private:
    void updateArrivals();
    void addGantt(int pid, int start, int end);

    std::vector<GanttEntry> gantt_;
    int clock_ = 0;
};