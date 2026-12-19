/**
 * @file test_utils.cpp
 * @brief Pruebas unitarias y de integración para Utils::FileHandler y Utils::ProcessGenerator.
 */


#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>


#include "Core/algorithms/fcfs.h"
#include "Core/algorithms/priority.h"
#include "Core/algorithms/round_robin.h"
#include "Core/algorithms/sjf.h"
#include "Core/metrics.h"
#include "Utils/file_handler.h"
#include "Utils/process_generator.h"


namespace {


namespace fs = std::filesystem;
namespace FH = Utils::FileHandler;
namespace PG = Utils::ProcessGenerator;


void check(bool condition, const char* expr, int line) {
    if (!condition) {
        std::cerr << "[FALLO] Línea " << line << ": " << expr << '\n';
        std::exit(EXIT_FAILURE);
    }
}


#define CHECK(expr) check((expr), #expr, __LINE__)


std::string readAllText(const fs::path& filepath) {
    std::ifstream in(filepath);
    CHECK(static_cast<bool>(in));
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}


void testProcessGenerator() {
    PG::GenerationParams params;
    params.count = 6;
    params.minArrival = 3;
    params.maxArrival = 9;
    params.minBurst = 2;
    params.maxBurst = 7;
    params.minPriority = 1;
    params.maxPriority = 4;
    params.seed = 42;
    params.ensureArrivalAtZero = false;


    const auto batchA = PG::generateRandomBatch(params);
    const auto batchB = PG::generateRandomBatch(params);
    CHECK(batchA.size() == 6);
    CHECK(batchB.size() == 6);


    for (std::size_t i = 0; i < batchA.size(); ++i) {
        CHECK(batchA[i].pid == static_cast<int>(i + 1));
        CHECK(batchA[i].name == "P" + std::to_string(i + 1));
        CHECK(batchA[i].arrivalTime >= 3 && batchA[i].arrivalTime <= 9);
        CHECK(batchA[i].burstTime >= 2 && batchA[i].burstTime <= 7);
        CHECK(batchA[i].priority >= 1 && batchA[i].priority <= 4);
        CHECK(batchA[i].arrivalTime == batchB[i].arrivalTime);
        CHECK(batchA[i].burstTime == batchB[i].burstTime);
        CHECK(batchA[i].priority == batchB[i].priority);
    }


    // Corrección defensiva de rangos invertidos y bandera ensureArrivalAtZero
    PG::GenerationParams inverted;
    inverted.count = 0;
    inverted.minArrival = -5;
    inverted.maxArrival = -10;
    inverted.minBurst = 0;
    inverted.maxBurst = -2;
    inverted.minPriority = 5;
    inverted.maxPriority = 1;
    inverted.seed = 7;
    inverted.ensureArrivalAtZero = true;


    const auto safeBatch = PG::generateRandomBatch(inverted);
    CHECK(safeBatch.size() == 1);
    CHECK(safeBatch[0].arrivalTime == 0);
    CHECK(safeBatch[0].burstTime == 1);
    CHECK(safeBatch[0].priority == 5);


    // Integración directa con el Core
    FCFS fcfs(batchA);
    fcfs.run();
    const SystemMetrics m = calculateMetrics(fcfs);
    CHECK(m.perProcess.size() == 6);
    CHECK(m.idleTime >= 3);
}
void testEditLoadedProcess(const fs::path& outDir) {
    const fs::path filePath = outDir / "editable_set.csv";
    std::string error;
    CHECK(FH::saveProcessesToFile(filePath.string(), PG::presetBasic(), error));


    FH::LoadResult loaded = FH::loadProcessesFromFile(filePath.string());
    CHECK(loaded.success);


    // 1. Edición parcial: cambiar solo ráfaga y prioridad de P2 (mantiene llegada = 1)
    PG::ProcessEdit validEdit;
    validEdit.burstTime = 6;
    validEdit.priority = 2;
    CHECK(PG::editProcess(loaded.processes, 2, validEdit, error));
    CHECK(error.empty());
    CHECK(loaded.processes[1].pid == 2);
    CHECK(loaded.processes[1].arrivalTime == 1);
    CHECK(loaded.processes[1].burstTime == 6);
    CHECK(loaded.processes[1].remainingTime == 6);
    CHECK(loaded.processes[1].priority == 2);


    // 2. Cambiar PID actualiza automáticamente el nombre por defecto ("P2" -> "P10")
    PG::ProcessEdit renamePid;
    renamePid.pid = 10;
    CHECK(PG::editProcess(loaded.processes, 2, renamePid, error));
    CHECK(loaded.processes[1].pid == 10);
    CHECK(loaded.processes[1].name == "P10");


    // 3. Rechazar ediciones inválidas sin corromper el proceso original
    PG::ProcessEdit duplicatePid;
    duplicatePid.pid = 1;  // Ya existe P1
    CHECK(!PG::editProcess(loaded.processes, 10, duplicatePid, error));
    CHECK(!error.empty());


    PG::ProcessEdit invalidBurst;
    invalidBurst.burstTime = 0;  // Core::Process exige burstTime > 0
    CHECK(!PG::editProcess(loaded.processes, 10, invalidBurst, error));
    CHECK(loaded.processes[1].burstTime == 6);  // Intacto


    PG::ProcessEdit invalidArrival;
    invalidArrival.arrivalTime = -3;
    CHECK(!PG::editProcess(loaded.processes, 10, invalidArrival, error));
    CHECK(loaded.processes[1].arrivalTime == 1);  // Intacto


    // PID inexistente
    CHECK(!PG::editProcess(loaded.processes, 999, validEdit, error));


    // 4. Guardar cambios al archivo, recargar y verificar ejecución en el Core
    CHECK(FH::saveProcessesToFile(filePath.string(), loaded.processes, error));
    const FH::LoadResult reloaded = FH::loadProcessesFromFile(filePath.string());
    CHECK(reloaded.success);
    CHECK(reloaded.processes[1].pid == 10);
    CHECK(reloaded.processes[1].burstTime == 6);


    FCFS fcfs(reloaded.processes);
    fcfs.run();
    // Suma de ráfagas: 8 + 6 + 9 + 5 = 28
    CHECK(fcfs.totalTime() == 28);
}


void testSaveAndLoadRoundTrip(const fs::path& outDir) {
    const auto original = PG::presetBasic();
    std::string error;


    // 1. Ida y vuelta en CSV (verifica limpieza de comillas)
    const fs::path csvPath = outDir / "set1_roundtrip.csv";
    CHECK(FH::saveProcessesToFile(csvPath.string(), original, error));
    const FH::LoadResult loadedCsv = FH::loadProcessesFromFile(csvPath.string());
    CHECK(loadedCsv.success);
    CHECK(loadedCsv.warnings.empty());
    CHECK(loadedCsv.processes.size() == original.size());
    for (std::size_t i = 0; i < original.size(); ++i) {
        CHECK(loadedCsv.processes[i].pid == original[i].pid);
        CHECK(loadedCsv.processes[i].name == original[i].name);
        CHECK(loadedCsv.processes[i].arrivalTime == original[i].arrivalTime);
        CHECK(loadedCsv.processes[i].burstTime == original[i].burstTime);
        CHECK(loadedCsv.processes[i].priority == original[i].priority);
    }


    // 2. Ida y vuelta en TXT con separador '|'
    const fs::path txtPath = outDir / "set1_roundtrip.txt";
    CHECK(FH::saveProcessesToFile(txtPath.string(), original, error));
    const FH::LoadResult loadedTxt = FH::loadProcessesFromFile(txtPath.string());
    CHECK(loadedTxt.success);
    CHECK(loadedTxt.warnings.empty());
    CHECK(loadedTxt.processes.size() == original.size());


    // 3. Rechazar guardado de lista vacía
    CHECK(!FH::saveProcessesToFile((outDir / "empty.csv").string(), {}, error));
    CHECK(!error.empty());
}


void testDirtyFilesAndErrors(const fs::path& outDir) {
    const FH::LoadResult missing =
        FH::loadProcessesFromFile((outDir / "no_existe.csv").string());
    CHECK(!missing.success);
    CHECK(!missing.errorMessage.empty());


    const fs::path dirtyPath = outDir / "dirty_input.txt";
    {
        std::ofstream out(dirtyPath);
        out << "# Comentario inicial\n"
            << "// Otro comentario\n"
            << "PID,Llegada,Rafaga,Prioridad\n"
            << "P1, 0, 8, 3\n"
            << "2; 1; 4; 1\n"
            << "P3 | 2 | 9 | 4\n"
            << "P1, 5, 3, 2\n"
            << "P4, -1, 5, 2\n"
            << "P5, 0, 0, 2\n"
            << "P6x, 0, 4, 2\n"
            << "P7, 0, 4\n"
            << "P8, 0, 4, 2, extra\n";
    }


    const FH::LoadResult res = FH::loadProcessesFromFile(dirtyPath.string());
    CHECK(res.success);
    CHECK(res.processes.size() == 3);
    CHECK(res.processes[1].pid == 2 && res.processes[1].name == "P2");
    CHECK(res.warnings.size() == 6);
}


void testReportExports(const fs::path& outDir) {
    const auto lote = PG::presetBasic();


    FCFS fcfs(lote);
    SJF sjf(lote);
    Priority prio(lote, true);
    RoundRobin rr(lote, 3);


    fcfs.run();
    sjf.run();
    prio.run();
    rr.run();


    const std::vector<SystemMetrics> results = {
        calculateMetrics(fcfs),
        calculateMetrics(sjf),
        calculateMetrics(prio),
        calculateMetrics(rr),
    };


    const auto bestIt = std::min_element(
        results.begin(), results.end(),
        [](const SystemMetrics& a, const SystemMetrics& b) {
            return a.avgWaitingTime < b.avgWaitingTime;
        });


    std::string error;
    const fs::path simCsv = outDir / "reporte_sjf.csv";
    const fs::path simTxt = outDir / "reporte_sjf.txt";
    CHECK(FH::exportSimulationReport(simCsv.string(), results[1], sjf.gantt(), error));
    CHECK(FH::exportSimulationReport(simTxt.string(), results[1], sjf.gantt(), error));


    const std::string simCsvContent = readAllText(simCsv);
    CHECK(simCsvContent.find("SJF") != std::string::npos);
    CHECK(simCsvContent.find("Throughput") != std::string::npos);
    CHECK(simCsvContent.find("Gantt") != std::string::npos);


    const fs::path cmpCsv = outDir / "reporte_comparativo.csv";
    const fs::path cmpTxt = outDir / "reporte_comparativo.txt";
    CHECK(FH::exportComparisonReport(cmpCsv.string(), results, *bestIt, error));
    CHECK(FH::exportComparisonReport(cmpTxt.string(), results, *bestIt, error));


    const std::string cmpTxtContent = readAllText(cmpTxt);
    CHECK(cmpTxtContent.find("Mejor algoritmo:") != std::string::npos);
    CHECK(cmpTxtContent.find("Round Robin") != std::string::npos);
}


}  // namespace


int main() {
    const fs::path outDir = "../test_utils_out";
    fs::create_directories(outDir);


    testProcessGenerator();
    testSaveAndLoadRoundTrip(outDir);
    testDirtyFilesAndErrors(outDir);
    testReportExports(outDir);
    testEditLoadedProcess(outDir);


    std::cout << "[OK] Todas las pruebas de Utils (FileHandler + ProcessGenerator + Core) pasaron.\n"
              << "     Reportes generados para inspección en: " << fs::absolute(outDir) << '\n';
    return EXIT_SUCCESS;
}
