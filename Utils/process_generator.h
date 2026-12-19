#pragma once
/**
 * @file Utils/process_generator.h
 * @brief Generación aleatoria reproducible, edición segura y conjuntos oficiales de prueba.
 *
 * Responsable: Roberto Ramírez (UI y Utilidades).
 * Construye lotes de procesos aleatorios con rangos validados, permite editar procesos
 * existentes respetando las invariantes de Core/process.h y ofrece los tres conjuntos
 * predefinidos (Básicos, Variados y Personal) para pruebas y demostraciones.
 */

#include <optional>
#include <string>
#include <vector>

#include "Core/process.h"

namespace Utils::ProcessGenerator {

/**
 * @brief Parámetros configurables para generar un lote aleatorio de procesos.
 */
struct GenerationParams {
    int count = 5;
    int minArrival = 0;
    int maxArrival = 10;
    int minBurst = 1;
    int maxBurst = 12;
    int minPriority = 1;
    int maxPriority = 5;
    unsigned int seed = 0;  // 0 = semilla aleatoria; > 0 = secuencia reproducible
    bool ensureArrivalAtZero = false;
};

/**
 * @brief Campos opcionales para editar un proceso existente.
 *
 * Cualquier campo dejado en std::nullopt conserva el valor actual del proceso.
 */
struct ProcessEdit {
    std::optional<int> pid;
    std::optional<int> arrivalTime;
    std::optional<int> burstTime;
    std::optional<int> priority;
    std::optional<std::string> name;
};

/**
 * @brief Genera un lote aleatorio de procesos válidos respetando los rangos indicados.
 */
std::vector<Process> generateRandomBatch(const GenerationParams& params);

/**
 * @brief Edita los atributos de un proceso identificado por targetPid.
 *
 * Valida unicidad de PID y reconstruye un Process temporal dentro de try/catch para
 * garantizar las invariantes de Core/process.h sin alterar el lote si ocurre un error.
 */
bool editProcess(
    std::vector<Process>& processes,
    int targetPid,
    const ProcessEdit& changes,
    std::string& errorMsg);

/** @brief Conjunto 1 del enunciado: 4 procesos básicos. */
std::vector<Process> presetBasic();

/** @brief Conjunto 2 del enunciado: 5 procesos con ráfagas y prioridades variadas. */
std::vector<Process> presetVaried();

/** @brief Conjunto 3 personal del equipo: entrada desordenada, empates y huecos IDLE. */
std::vector<Process> presetPersonal();

}  // namespace Utils::ProcessGenerator