#pragma once
/**
 * @file Core/process.h
 * @brief Bloque de Control de Procesos (PCB) y estados del ciclo de vida de un proceso.
 *
 * Responsable: Manuel Rodríguez (Forjador del Núcleo y Estructuras PCB).
 * Cada Process guarda sus datos de entrada (llegada, ráfaga, prioridad), que no
 * cambian durante la simulación, y sus datos de ejecución, que actualiza Scheduler.
 * El constructor valida los datos, así que nunca existe un Process inválido.
 */

#include <string>
#include <string_view>

/**
 * @brief Los 5 estados clásicos de un proceso.
 *
 * Flujo usado por el simulador: New -> Ready <-> Running -> Terminated.
 * Waiting (bloqueado por E/S) se incluye por completitud del modelo teórico,
 * pero ningún algoritmo lo usa, porque el simulador modela solo ráfagas de CPU
 * y no operaciones de entrada/salida.
 */
enum class ProcessState { New, Ready, Running, Waiting, Terminated };

/** @brief Nombre del estado en español, para mostrarlo en la interfaz. */
std::string_view toString(ProcessState state);

/**
 * @brief Bloque de Control de Procesos (PCB).
 */
struct Process {
    // --- Datos de entrada (la simulación no los modifica) ---
    int pid;           ///< Identificador único del proceso.
    std::string name;  ///< Nombre para mostrar (por defecto "P<pid>").
    int arrivalTime;   ///< Instante de llegada al sistema (>= 0).
    int burstTime;     ///< Ráfaga total de CPU (> 0).
    int priority;      ///< Prioridad: menor número = mayor prioridad.

    // --- Datos de ejecución (los actualiza Scheduler) ---
    int remainingTime;                       ///< CPU que le falta por usar.
    ProcessState state = ProcessState::New;  ///< Estado actual.
    int startTime = -1;       ///< Primera vez que tomó la CPU (-1 = nunca).
    int completionTime = -1;  ///< Instante en que terminó (-1 = no ha terminado).

    /**
     * @brief Crea un proceso validando sus datos.
     * @throws std::invalid_argument si el PID o la llegada son negativos, o la ráfaga es <= 0.
     */
    Process(int id, int arrival, int burst, int prio = 0, std::string label = "");

    /** @brief true si el proceso ya usó la CPU al menos una vez. */
    bool hasStarted() const { return startTime >= 0; }

    /** @brief true si el proceso está en estado Terminated. */
    bool isFinished() const { return state == ProcessState::Terminated; }

    /** @brief Devuelve el PCB a su estado inicial para poder repetir la simulación. */
    void reset();
};