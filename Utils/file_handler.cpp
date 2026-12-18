#include <cctype>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace Utils::FileHandler {

// Resultado de leer un archivo: procesos válidos, avisos y error si lo hubo.
struct LoadResult {
    bool success = false;
    std::vector<Core::Process> processes;
    std::vector<std::string> warnings;
    std::string error_message;
};
   
LoadResult loadProcessesFromFile(const std::string& filepath);
bool saveProcessesToFile(
    const std::string& filepath,
    const std::vector<Core::Process>& processes,
    std::string& error_msg);
bool exportSimulationReport(
    const std::string& filepath,
    const Core::SimulationResult& result,
    std::string& error_msg);
bool exportComparisonReport(
    const std::string& filepath,
    const std::vector<Core::SimulationResult>& results,
    const Core::ComparisonSummary& summary,
    std::string& error_msg);

namespace {

// Quitar espacios antes y después de una línea.
std::string trim(const std::string& text) {
    std::size_t start = 0;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start]))) {
        ++start;
    }
    std::size_t end = text.size();
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(start, end - start);
}

// Convertir a minúsculas para aceptar la extensión .CSV o .csv.
std::string lower(std::string text) {
    for (char& ch : text) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return text;
}

bool isCsv(const std::string& filepath) {
    const std::string name = lower(filepath);
    return name.size() >= 4 && name.substr(name.size() - 4) == ".csv";
}

// Poner comillas en un dato CSV y duplicar las comillas que ya tenga.
std::string quoteCsv(const std::string& value) {
    std::string quoted = "\"";
    for (char ch : value) {
        if (ch == '"') {
            quoted += '"';
        }
        quoted += ch;
    }
    return quoted + '"';
}

} // namespace

LoadResult loadProcessesFromFile(const std::string& filepath) {
    LoadResult result;
    std::ifstream input(filepath);
    if (!input) {
        result.error_message = "No se pudo abrir el archivo '" + filepath + "'.";
        return result;
    }

    std::string line;
    int line_number = 0;

    while (std::getline(input, line)) {
        ++line_number;
        line = trim(line);
        if (line.empty() || line[0] == '#' ||
            (line.size() > 1 && line[0] == '/' && line[1] == '/')) {
            continue;
        }

        // Cambiar los separadores conocidos por espacios para leer las columnas.
        for (char& ch : line) {
            if (ch == ',' || ch == ';' || ch == '|') {
                ch = ' ';
            }
        }

        std::istringstream row(line);
        std::string id;
        if (!(row >> id)) {
            continue;
        }

        const std::string first_word = lower(id);
        if (first_word == "pid" || first_word == "id" ||
            first_word == "proceso" || first_word == "process" ||
            first_word == "conjunto") {
            continue;
        }

        // Cada fila debe tener un nombre y tres números.
        int arrival = 0;
        int burst = 0;
        int priority = 0;
        std::string extra;
        if (!(row >> arrival >> burst >> priority) || (row >> extra)) {
            result.warnings.push_back(
                "Línea " + std::to_string(line_number) + ": formato incorrecto; se omitió.");
            continue;
        }

        Core::Process process(id, arrival, burst, priority);
        std::string error;
        if (!process.isValid(error)) {
            result.warnings.push_back(
                "Línea " + std::to_string(line_number) + ": " + error + " Se omitió.");
            continue;
        }
        bool already_used = false;
        for (const Core::Process& loaded_process : result.processes) {
            if (loaded_process.pid == id) {
                already_used = true;
                break;
            }
        }
        if (already_used) {
            result.warnings.push_back(
                "Línea " + std::to_string(line_number) + ": PID repetido; se omitió.");
            continue;
        }

        result.processes.push_back(process);
    }

    if (result.processes.empty()) {
        result.error_message = "El archivo no contiene procesos válidos.";
        return result;
    }

    result.success = true;
    return result;
}

bool saveProcessesToFile(
    const std::string& filepath,
    const std::vector<Core::Process>& processes,
    std::string& error_msg) {
    std::ofstream output(filepath);
    if (!output) {
        error_msg = "No se pudo crear el archivo '" + filepath + "'.";
        return false;
    }

    // La extensión decide si se usan comas o barras como separador.
    const bool csv = isCsv(filepath);
    output << (csv ? "PID,Llegada,Rafaga,Prioridad\n"
                   : "PID | Llegada | Duración | Prioridad\n");
    for (const Core::Process& process : processes) {
        const char* separator = csv ? "," : " | ";
        output << (csv ? quoteCsv(process.pid) : process.pid) << separator
               << process.arrival_time << separator
               << process.burst_time << separator
               << process.priority << '\n';
    }

    if (!output) {
        error_msg = "No se pudo guardar el archivo '" + filepath + "'.";
        return false;
    }
    return true;
}

bool exportSimulationReport(
    const std::string& filepath,
    const Core::SimulationResult& result,
    std::string& error_msg) {
    std::ofstream output(filepath);
    if (!output) {
        error_msg = "No se pudo crear el archivo '" + filepath + "'.";
        return false;
    }

    output << std::fixed << std::setprecision(2);
    // CSV es útil para hojas de cálculo; TXT es más cómodo para leer.
    if (isCsv(filepath)) {
        output << "Tipo,PID,Llegada,Duración,Prioridad,Inicio,Fin,Retorno,Espera,Respuesta,Detalle\n";
        output << "Algoritmo" << std::string(10, ',')
               << quoteCsv(result.algorithm_name) << '\n';
        for (const Core::Process& process : result.processes) {
            output << "Proceso," << quoteCsv(process.pid) << ','
                   << process.arrival_time << ','
                   << process.burst_time << ','
                   << process.priority << ','
                   << process.start_time << ','
                   << process.completion_time << ','
                   << process.turnaround_time << ','
                   << process.waiting_time << ','
                   << process.response_time << ",\n";
        }
        output << "Promedio" << std::string(10, ',') << result.metrics.avg_turnaround_time << '\n'
               << "Espera" << std::string(10, ',') << result.metrics.avg_waiting_time << '\n'
               << "Respuesta" << std::string(10, ',') << result.metrics.avg_response_time << '\n'
               << "Uso de CPU" << std::string(10, ',') << result.metrics.cpu_utilization << "%\n";
        for (const Core::GanttEntry& entry : result.gantt) {
            output << "CPU,,,,," << entry.start_time << ',' << entry.end_time
                   << ",,,," << quoteCsv(entry.is_idle ? "Inactiva" : entry.pid) << '\n';
        }
    } else {
        output << "Método: " << result.algorithm_name << "\n\n"
               << "PID\tLlegada\tDuración\tPrioridad\tInicio\tFin\tRetorno\tEspera\tRespuesta\n";
        for (const Core::Process& process : result.processes) {
            output << process.pid << '\t'
                   << process.arrival_time << '\t'
                   << process.burst_time << '\t'
                   << process.priority << '\t'
                   << process.start_time << '\t'
                   << process.completion_time << '\t'
                   << process.turnaround_time << '\t'
                   << process.waiting_time << '\t'
                   << process.response_time << '\n';
        }
        output << "\nOrden de ejecución:\n";
        for (const Core::GanttEntry& entry : result.gantt) {
            output << entry.start_time << " - " << entry.end_time << ": "
                   << (entry.is_idle ? "Inactiva" : entry.pid) << '\n';
        }
        output << "\nPromedio de tiempo total: " << result.metrics.avg_turnaround_time
               << "\nPromedio de espera: " << result.metrics.avg_waiting_time
               << "\nPromedio de respuesta: " << result.metrics.avg_response_time
               << "\nUso de CPU: " << result.metrics.cpu_utilization << "%\n";
    }

    if (!output) {
        error_msg = "No se pudo guardar el reporte '" + filepath + "'.";
        return false;
    }
    return true;
}

bool exportComparisonReport(
    const std::string& filepath,
    const std::vector<Core::SimulationResult>& results,
    const Core::ComparisonSummary& summary,
    std::string& error_msg) {
    std::ofstream output(filepath);
    if (!output) {
        error_msg = "No se pudo crear el archivo '" + filepath + "'.";
        return false;
    }

    output << std::fixed << std::setprecision(2);
    if (isCsv(filepath)) {
        output << "Algoritmo,Tiempo total promedio,Espera promedio,"
                  "Respuesta promedio,Uso de CPU (%)\n";
        for (const Core::SimulationResult& result : results) {
            if (!result.success) {
                continue;
            }
            output << quoteCsv(result.algorithm_name) << ','
                   << result.metrics.avg_turnaround_time << ','
                   << result.metrics.avg_waiting_time << ','
                   << result.metrics.avg_response_time << ','
                   << result.metrics.cpu_utilization << '\n';
        }
        output << quoteCsv("Mejor método: " + summary.best_algorithm_name) << ",,,,\n"
               << quoteCsv("Conclusión: " + summary.rationale) << ",,,,\n";
    } else {
        output << "Método\tTiempo total\tEspera\tRespuesta\tUso de CPU (%)\n";
        for (const Core::SimulationResult& result : results) {
            if (!result.success) {
                continue;
            }
            output << result.algorithm_name << '\t'
                   << result.metrics.avg_turnaround_time << '\t'
                   << result.metrics.avg_waiting_time << '\t'
                   << result.metrics.avg_response_time << '\t'
                   << result.metrics.cpu_utilization << '\n';
        }
        output << "\nMejor método: " << summary.best_algorithm_name
               << "\n" << summary.rationale << '\n';
    }

    if (!output) {
        error_msg = "No se pudo guardar el reporte '" + filepath + "'.";
        return false;
    }
    return true;
}

} // namespace Utils::FileHandler
