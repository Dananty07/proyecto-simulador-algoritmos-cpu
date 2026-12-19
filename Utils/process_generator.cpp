/**
 * @file Utils/process_generator.cpp
 * @brief Implementación del generador aleatorio de procesos y presets de prueba.
 *
 * Generación pseudoaleatoria:
 *   - Usa std::mt19937 (Mersenne Twister) junto con std::uniform_int_distribution
 *     en lugar de std::rand() para garantizar distribución uniforme sin sesgo de módulo
 *     y reproducibilidad exacta cuando se proporciona una semilla > 0.
 *   - Reserva capacidad en std::vector<Process> con reserve() para evitar realojamientos.
 */

#include "Utils/process_generator.h"

#include <cstddef>
#include <random>
#include <string>
#include <stdexcept>
#include <utility>

namespace Utils::ProcessGenerator {

std::vector<Process> generateRandomBatch(const GenerationParams& params) {
    // Normalizar rangos defensivamente para que cada Process cumpla las invariantes de Core.
    const int count = params.count < 1 ? 1 : params.count;
    const int minArrival = params.minArrival < 0 ? 0 : params.minArrival;
    const int maxArrival = params.maxArrival < minArrival ? minArrival : params.maxArrival;
    const int minBurst = params.minBurst < 1 ? 1 : params.minBurst;
    const int maxBurst = params.maxBurst < minBurst ? minBurst : params.maxBurst;
    const int minPriority = params.minPriority < 0 ? 0 : params.minPriority;
    const int maxPriority = params.maxPriority < minPriority ? minPriority : params.maxPriority;

    // Semilla 0 obtiene entropía del sistema; una semilla fija repite exactamente el mismo lote.
    std::mt19937 randomEngine;
    if (params.seed == 0) {
        std::random_device rd;
        randomEngine.seed(rd());
    } else {
        randomEngine.seed(params.seed);
    }

    std::uniform_int_distribution<int> arrivalDist(minArrival, maxArrival);
    std::uniform_int_distribution<int> burstDist(minBurst, maxBurst);
    std::uniform_int_distribution<int> priorityDist(minPriority, maxPriority);

    std::vector<Process> processes;
    processes.reserve(static_cast<std::size_t>(count));

    for (int i = 1; i <= count; ++i) {
        const int arrival = (i == 1 && params.ensureArrivalAtZero)
                                ? 0
                                : arrivalDist(randomEngine);
        const int burst = burstDist(randomEngine);
        const int priority = priorityDist(randomEngine);
        processes.emplace_back(i, arrival, burst, priority, "P" + std::to_string(i));
    }

    return processes;
}

bool editProcess(
    std::vector<Process>& processes,
    int targetPid,
    const ProcessEdit& changes,
    std::string& errorMsg) {
    // 1. Localizar el proceso objetivo por su PID actual.
    std::size_t targetIndex = processes.size();
    for (std::size_t i = 0; i < processes.size(); ++i) {
        if (processes[i].pid == targetPid) {
            targetIndex = i;
            break;
        }
    }
    if (targetIndex == processes.size()) {
        errorMsg = "No existe ningún proceso con PID " + std::to_string(targetPid) + ".";
        return false;
    }

    const Process& current = processes[targetIndex];
    const int newPid = changes.pid.value_or(current.pid);
    const int newArrival = changes.arrivalTime.value_or(current.arrivalTime);
    const int newBurst = changes.burstTime.value_or(current.burstTime);
    const int newPriority = changes.priority.value_or(current.priority);

    // 2. Si cambia el PID, verificar que no choque con otro proceso del lote.
    if (newPid != current.pid) {
        for (std::size_t i = 0; i < processes.size(); ++i) {
            if (i != targetIndex && processes[i].pid == newPid) {
                errorMsg = "Ya existe otro proceso con PID " + std::to_string(newPid) + ".";
                return false;
            }
        }
    }

    // 3. Mantener el nombre personalizado; si usaba el formato por defecto "P<pid>", actualizarlo.
    std::string newName;
    if (changes.name.has_value()) {
        newName = *changes.name;
    } else if (newPid != current.pid &&
               current.name == "P" + std::to_string(current.pid)) {
        newName = "P" + std::to_string(newPid);
    } else {
        newName = current.name;
    }

    // 4. Reconstruir un Process temporal para validar rangos y reiniciar remainingTime.
    try {
        Process updated(newPid, newArrival, newBurst, newPriority, newName);
        processes[targetIndex] = std::move(updated);
        errorMsg.clear();
        return true;
    } catch (const std::invalid_argument& ex) {
        errorMsg = ex.what();
        return false;
    }
}

std::vector<Process> presetBasic() {
    return {
        Process(1, 0, 8, 3, "P1"),
        Process(2, 1, 4, 1, "P2"),
        Process(3, 2, 9, 4, "P3"),
        Process(4, 3, 5, 2, "P4"),
    };
}

std::vector<Process> presetVaried() {
    return {
        Process(1, 0, 10, 2, "P1"),
        Process(2, 2, 3, 1, "P2"),
        Process(3, 4, 6, 3, "P3"),
        Process(4, 6, 1, 1, "P4"),
        Process(5, 8, 4, 2, "P5"),
    };
}

std::vector<Process> presetPersonal() {
    return {
        Process(5, 20, 2, 1, "P5"),
        Process(3, 4, 3, 3, "P3"),
        Process(2, 2, 3, 1, "P2"),
        Process(4, 5, 3, 2, "P4"),
        Process(1, 2, 5, 2, "P1"),
    };
}

}  // namespace Utils::ProcessGenerator