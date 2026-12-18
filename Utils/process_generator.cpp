#include <cstddef>
#include <random>
#include <string>
#include <vector>

namespace Utils::ProcessGenerator {

// Opciones que el usuario elige para crear procesos de prueba.
struct GenerationParams {
    int count = 5;
    int min_arrival = 0;
    int max_arrival = 10;
    int min_burst = 1;
    int max_burst = 12;
    int min_priority = 1;
    int max_priority = 5;
    unsigned int seed = 0;
};

std::vector<Core::Process> generateRandomBatch(const GenerationParams& params);

std::vector<Core::Process> generateRandomBatch(const GenerationParams& params) {
    // Corregir rangos para que siempre se puedan generar valores válidos.
    const int count = params.count < 1 ? 1 : params.count;
    const int min_arrival = params.min_arrival < 0 ? 0 : params.min_arrival;
    const int max_arrival = params.max_arrival < min_arrival ? min_arrival : params.max_arrival;
    const int min_burst = params.min_burst < 1 ? 1 : params.min_burst;
    const int max_burst = params.max_burst < min_burst ? min_burst : params.max_burst;
    const int min_priority = params.min_priority < 0 ? 0 : params.min_priority;
    const int max_priority = params.max_priority < min_priority ? min_priority : params.max_priority;

    // La semilla 0 produce valores distintos; otra semilla permite repetirlos.
    std::mt19937 random_engine;
    if (params.seed == 0) {
        std::random_device random_device;
        random_engine.seed(random_device());
    } else {
        random_engine.seed(params.seed);
    }

    std::uniform_int_distribution<int> arrival_distribution(min_arrival, max_arrival);
    std::uniform_int_distribution<int> burst_distribution(min_burst, max_burst);
    std::uniform_int_distribution<int> priority_distribution(min_priority, max_priority);

    std::vector<Core::Process> processes;
    processes.reserve(static_cast<std::size_t>(count));

    // El primer proceso llega en cero para que la simulación pueda empezar.
    for (int i = 1; i <= count; ++i) {
        const int arrival = i == 1 ? 0 : arrival_distribution(random_engine);
        const int burst = burst_distribution(random_engine);
        const int priority = priority_distribution(random_engine);
        processes.emplace_back("P" + std::to_string(i), arrival, burst, priority);
    }
    return processes;
}
  
} // namespace Utils::ProcessGenerator
