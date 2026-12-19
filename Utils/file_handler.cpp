/**
 * @file Utils/file_handler.cpp
 * @brief Implementación de persistencia de procesos y exportación de reportes CSV/TXT.
 *
 * Estructuras de datos internas:
 *   - std::unordered_set<int> (usedPids): verifica duplicidad de PIDs en O(1) promedio
 *     durante la lectura de archivos.
 *   - std::unordered_map<int, std::string> (namesByPid): asocia cada PID con su etiqueta
 *     en O(1) promedio al imprimir los bloques del diagrama de Gantt.
 */

#include "Utils/file_handler.h"

#include <cctype>
#include <charconv>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace Utils::FileHandler {

namespace {

// Cantidad de comas de relleno para alinear las columnas de los reportes CSV.
constexpr std::size_t kSimCsvDetailCols = 11;    // 12 columnas: Tipo..Detalle
constexpr std::size_t kSimCsvGanttLeadCols = 6;  // Salto desde Tipo hasta Inicio
constexpr std::size_t kSimCsvGanttMidCols = 4;   // Salto desde Fin hasta Detalle
constexpr std::size_t kCmpCsvTailCols = 6;       // 7 columnas en reporte comparativo

/** @brief Elimina espacios en blanco al inicio y al final de una cadena. */
std::string trim(const std::string& text) {
    std::size_t start = 0;
    while (start < text.size() &&
           std::isspace(static_cast<unsigned char>(text[start]))) {
        ++start;
    }
    std::size_t end = text.size();
    while (end > start &&
           std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(start, end - start);
}

/** @brief Convierte una cadena a minúsculas para comparaciones sin distinción de caso. */
std::string toLower(std::string text) {
    for (char& ch : text) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return text;
}

/** @brief Determina si la ruta de archivo usa extensión .csv (sin importar mayúsculas). */
bool isCsv(const std::string& filepath) {
    const std::string name = toLower(filepath);
    return name.size() >= 4 && name.substr(name.size() - 4) == ".csv";
}

/** @brief Envuelve un valor en comillas CSV y escapa las comillas internas duplicándolas. */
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

/** @brief Formatea un valor decimal con precisión fija para textos y celdas CSV. */
std::string formatFixed(double value, int precision = 2) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(precision) << value;
    return oss.str();
}

/**
 * @brief Parsea un token de identificador ("P1", "p1" o "1") a un entero >= 0.
 *
 * Usa std::from_chars para convertir sin reservar memoria ni aceptar sufijos inválidos
 * (por ejemplo, "P1x" o "2.5" son rechazados).
 */
bool parsePidToken(const std::string& token, int& outPid, std::string& outName) {
    if (token.empty()) {
        return false;
    }

    std::size_t digitsStart = 0;
    if (token[0] == 'P' || token[0] == 'p') {
        digitsStart = 1;
    }
    if (digitsStart >= token.size()) {
        return false;
    }

    int parsedPid = -1;
    const char* begin = token.data() + digitsStart;
    const char* end = token.data() + token.size();
    const auto result = std::from_chars(begin, end, parsedPid);

    // result.ec != errc{} indica error de formato/rango; result.ptr != end indica texto sobrante.
    if (result.ec != std::errc{} || result.ptr != end || parsedPid < 0) {
        return false;
    }

    outPid = parsedPid;
    outName = "P" + std::to_string(parsedPid);
    return true;
}

/** @brief Construye la justificación textual por defecto del algoritmo ganador. */
std::string buildDefaultRationale(const SystemMetrics& best) {
    return "Menor tiempo promedio de espera (" + formatFixed(best.avgWaitingTime) +
           ") y tiempo promedio de retorno (" + formatFixed(best.avgTurnaroundTime) + ").";
}

}  // namespace

LoadResult loadProcessesFromFile(const std::string& filepath) {
    LoadResult result;
    std::ifstream input(filepath);
    if (!input) {
        result.errorMessage = "No se pudo abrir el archivo '" + filepath + "'.";
        return result;
    }

    // Tabla hash para detectar PIDs repetidos en tiempo O(1) promedio.
    std::unordered_set<int> usedPids;
    std::string line;
    int lineNumber = 0;

    while (std::getline(input, line)) {
        ++lineNumber;
        line = trim(line);

        // Ignorar líneas vacías y comentarios estilo '#' o '//'.
        if (line.empty() || line[0] == '#' ||
            (line.size() > 1 && line[0] == '/' && line[1] == '/')) {
            continue;
        }

        // Normalizar delimitadores comunes y comillas CSV a espacios para separar columnas.
        for (char& ch : line) {
            if (ch == ',' || ch == ';' || ch == '|' || ch == '"') {
                ch = ' ';
            }
        }

        std::istringstream row(line);
        std::string idToken;
        if (!(row >> idToken)) {
            continue;
        }

        // Ignorar filas de encabezado textual.
        const std::string firstWord = toLower(idToken);
        if (firstWord == "pid" || firstWord == "id" ||
            firstWord == "proceso" || firstWord == "process" ||
            firstWord == "conjunto" || firstWord == "nombre") {
            continue;
        }

        int arrival = 0;
        int burst = 0;
        int priority = 0;
        std::string extra;
        if (!(row >> arrival >> burst >> priority) || (row >> extra)) {
            result.warnings.push_back(
                "Línea " + std::to_string(lineNumber) + ": formato incorrecto; se omitió.");
            continue;
        }

        int pid = -1;
        std::string name;
        if (!parsePidToken(idToken, pid, name)) {
            result.warnings.push_back(
                "Línea " + std::to_string(lineNumber) +
                ": PID inválido ('" + idToken + "'); se omitió.");
            continue;
        }

        if (usedPids.contains(pid)) {
            result.warnings.push_back(
                "Línea " + std::to_string(lineNumber) +
                ": PID repetido (" + name + "); se omitió.");
            continue;
        }

        // La validación de rangos (arrival >= 0, burst > 0) recae en el constructor de Process.
        try {
            Process process(pid, arrival, burst, priority, name);
            usedPids.insert(pid);
            result.processes.push_back(std::move(process));
        } catch (const std::invalid_argument& ex) {
            result.warnings.push_back(
                "Línea " + std::to_string(lineNumber) + ": " + ex.what() + " Se omitió.");
        }
    }

    if (result.processes.empty()) {
        result.errorMessage = "El archivo no contiene procesos válidos.";
        return result;
    }

    result.success = true;
    return result;
}

bool saveProcessesToFile(
    const std::string& filepath,
    const std::vector<Process>& processes,
    std::string& errorMsg) {
    if (processes.empty()) {
        errorMsg = "No hay procesos para guardar.";
        return false;
    }

    std::ofstream output(filepath);
    if (!output) {
        errorMsg = "No se pudo crear el archivo '" + filepath + "'.";
        return false;
    }

    const bool csv = isCsv(filepath);
    output << (csv ? "PID,Llegada,Rafaga,Prioridad\n"
                   : "PID | Llegada | Rafaga | Prioridad\n");
    for (const Process& process : processes) {
        const std::string pidLabel = "P" + std::to_string(process.pid);
        const char* separator = csv ? "," : " | ";
        output << (csv ? quoteCsv(pidLabel) : pidLabel) << separator
               << process.arrivalTime << separator
               << process.burstTime << separator
               << process.priority << '\n';
    }

    if (!output) {
        errorMsg = "No se pudo guardar el archivo '" + filepath + "'.";
        return false;
    }
    return true;
}

bool exportSimulationReport(
    const std::string& filepath,
    const SystemMetrics& metrics,
    const std::vector<GanttEntry>& gantt,
    std::string& errorMsg) {
    if (metrics.perProcess.empty()) {
        errorMsg = "No hay métricas de procesos para exportar.";
        return false;
    }

    std::ofstream output(filepath);
    if (!output) {
        errorMsg = "No se pudo crear el archivo '" + filepath + "'.";
        return false;
    }

    // Mapa hash PID -> nombre para rotular cada segmento del Gantt en O(1) promedio.
    std::unordered_map<int, std::string> namesByPid;
    namesByPid.reserve(metrics.perProcess.size());
    for (const ProcessMetrics& pm : metrics.perProcess) {
        namesByPid[pm.pid] = pm.name.empty() ? ("P" + std::to_string(pm.pid)) : pm.name;
    }

    auto ganttLabel = [&](const GanttEntry& entry) -> std::string {
        if (entry.isIdle()) {
            return "IDLE";
        }
        const auto it = namesByPid.find(entry.pid);
        return it != namesByPid.end() ? it->second : ("P" + std::to_string(entry.pid));
    };

    output << std::fixed << std::setprecision(2);
    if (isCsv(filepath)) {
        const std::string detailPad(kSimCsvDetailCols, ',');
        const std::string ganttLeadPad(kSimCsvGanttLeadCols, ',');
        const std::string ganttMidPad(kSimCsvGanttMidCols, ',');

        output << "Tipo,PID,Nombre,Llegada,Rafaga,Prioridad,Inicio,Fin,Retorno,Espera,Respuesta,Detalle\n";
        output << "Algoritmo" << detailPad << quoteCsv(metrics.algorithmName) << '\n';

        for (const ProcessMetrics& pm : metrics.perProcess) {
            output << "Proceso," << pm.pid << ','
                   << quoteCsv(pm.name) << ','
                   << pm.arrivalTime << ','
                   << pm.burstTime << ','
                   << pm.priority << ','
                   << pm.startTime << ','
                   << pm.completionTime << ','
                   << pm.turnaroundTime << ','
                   << pm.waitingTime << ','
                   << pm.responseTime << ",\n";
        }

        output << "Promedio Retorno" << detailPad << metrics.avgTurnaroundTime << '\n'
               << "Promedio Espera" << detailPad << metrics.avgWaitingTime << '\n'
               << "Promedio Respuesta" << detailPad << metrics.avgResponseTime << '\n'
               << "Uso de CPU (%)" << detailPad << metrics.cpuUtilization << '\n'
               << "Throughput" << detailPad << formatFixed(metrics.throughput, 4) << '\n'
               << "Tiempo Total" << detailPad << metrics.totalTime << '\n'
               << "Tiempo Ocupado" << detailPad << metrics.busyTime << '\n'
               << "Tiempo Ocioso" << detailPad << metrics.idleTime << '\n'
               << "Cambios de Contexto" << detailPad << metrics.contextSwitches << '\n';

        for (const GanttEntry& entry : gantt) {
            output << "Gantt" << ganttLeadPad << entry.start << ',' << entry.end
                   << ganttMidPad << quoteCsv(ganttLabel(entry)) << '\n';
        }
    } else {
        output << "Algoritmo: " << metrics.algorithmName << "\n\n"
               << "PID\tNombre\tLlegada\tRafaga\tPrio\tInicio\tFin\tRetorno\tEspera\tRespuesta\n";
        for (const ProcessMetrics& pm : metrics.perProcess) {
            output << pm.pid << '\t'
                   << pm.name << '\t'
                   << pm.arrivalTime << '\t'
                   << pm.burstTime << '\t'
                   << pm.priority << '\t'
                   << pm.startTime << '\t'
                   << pm.completionTime << '\t'
                   << pm.turnaroundTime << '\t'
                   << pm.waitingTime << '\t'
                   << pm.responseTime << '\n';
        }
        output << "\nDiagrama de Gantt:\n";
        for (const GanttEntry& entry : gantt) {
            output << "[" << entry.start << " - " << entry.end << "]: "
                   << ganttLabel(entry) << '\n';
        }
        output << "\nResumen de métricas:\n"
               << "  Promedio de retorno:   " << metrics.avgTurnaroundTime << '\n'
               << "  Promedio de espera:    " << metrics.avgWaitingTime << '\n'
               << "  Promedio de respuesta: " << metrics.avgResponseTime << '\n'
               << "  Uso de CPU:            " << metrics.cpuUtilization << "%\n"
               << "  Throughput:            " << formatFixed(metrics.throughput, 4)
               << " procesos/u.t.\n"
               << "  Tiempo total:          " << metrics.totalTime
               << " (Ocupado: " << metrics.busyTime
               << ", Ocioso: " << metrics.idleTime << ")\n"
               << "  Cambios de contexto:   " << metrics.contextSwitches << '\n';
    }

    if (!output) {
        errorMsg = "No se pudo guardar el reporte '" + filepath + "'.";
        return false;
    }
    return true;
}

bool exportComparisonReport(
    const std::string& filepath,
    const std::vector<SystemMetrics>& results,
    const SystemMetrics& best,
    std::string& errorMsg,
    const std::string& rationale) {
    if (results.empty()) {
        errorMsg = "No hay resultados para comparar.";
        return false;
    }

    std::ofstream output(filepath);
    if (!output) {
        errorMsg = "No se pudo crear el archivo '" + filepath + "'.";
        return false;
    }

    const std::string finalRationale =
        rationale.empty() ? buildDefaultRationale(best) : rationale;

    output << std::fixed << std::setprecision(2);
    if (isCsv(filepath)) {
        const std::string tailPad(kCmpCsvTailCols, ',');
        output << "Algoritmo,Retorno Promedio,Espera Promedio,Respuesta Promedio,"
                  "Uso de CPU (%),Throughput,Cambios de Contexto\n";
        for (const SystemMetrics& result : results) {
            output << quoteCsv(result.algorithmName) << ','
                   << result.avgTurnaroundTime << ','
                   << result.avgWaitingTime << ','
                   << result.avgResponseTime << ','
                   << result.cpuUtilization << ','
                   << formatFixed(result.throughput, 4) << ','
                   << result.contextSwitches << '\n';
        }
        output << quoteCsv("Mejor algoritmo: " + best.algorithmName) << tailPad << '\n'
               << quoteCsv("Conclusión: " + finalRationale) << tailPad << '\n';
    } else {
        output << "Algoritmo\tRetorno\tEspera\tRespuesta\tCPU(%)\tThroughput\tCambios\n";
        for (const SystemMetrics& result : results) {
            output << result.algorithmName << '\t'
                   << result.avgTurnaroundTime << '\t'
                   << result.avgWaitingTime << '\t'
                   << result.avgResponseTime << '\t'
                   << result.cpuUtilization << '\t'
                   << formatFixed(result.throughput, 4) << '\t'
                   << result.contextSwitches << '\n';
        }
        output << "\nMejor algoritmo: " << best.algorithmName << '\n'
               << "Conclusión: " << finalRationale << '\n';
    }

    if (!output) {
        errorMsg = "No se pudo guardar el reporte comparativo '" + filepath + "'.";
        return false;
    }
    return true;
}

}  // namespace Utils::FileHandler