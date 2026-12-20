/**
 * @file UI/utils_dialogs.cpp
 * @brief Implementación de diálogos auxiliares para Utils en la GUI Qt 6.
 */

#include "UI/utils_dialogs.h"

#include <QCheckBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QMessageBox>
#include <QSpinBox>
#include <QVBoxLayout>

#include <cstdint>
#include <string>

#include "Utils/file_handler.h"
#include "Utils/process_generator.h"

namespace UI::Dialogs {
namespace {

QString defaultExportDir() {
    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates = {
        QDir::current().filePath("data"),
        QDir(appDir).filePath("../data"),
        QDir(appDir).filePath("data"),
    };
    for (const QString& candidate : candidates) {
        const QDir dir(candidate);
        if (dir.exists()) return dir.canonicalPath();
    }
    return QDir::currentPath();
}

}  // namespace

bool runRandomGeneratorDialog(QWidget* parent, int maxProcesses,
                              std::vector<Process>& outProcesses) {
    QDialog dialog(parent);
    dialog.setWindowTitle("Generador Aleatorio de Procesos");

    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout();

    auto* countSpin = new QSpinBox(&dialog);
    countSpin->setRange(1, maxProcesses);
    countSpin->setValue(5);

    auto* minArrSpin = new QSpinBox(&dialog);
    minArrSpin->setRange(0, 1000);
    minArrSpin->setValue(0);

    auto* maxArrSpin = new QSpinBox(&dialog);
    maxArrSpin->setRange(0, 1000);
    maxArrSpin->setValue(10);

    auto* minBurstSpin = new QSpinBox(&dialog);
    minBurstSpin->setRange(1, 1000);
    minBurstSpin->setValue(1);

    auto* maxBurstSpin = new QSpinBox(&dialog);
    maxBurstSpin->setRange(1, 1000);
    maxBurstSpin->setValue(12);

    auto* minPrioSpin = new QSpinBox(&dialog);
    minPrioSpin->setRange(0, 99);
    minPrioSpin->setValue(1);

    auto* maxPrioSpin = new QSpinBox(&dialog);
    maxPrioSpin->setRange(0, 99);
    maxPrioSpin->setValue(5);

    auto* seedSpin = new QSpinBox(&dialog);
    seedSpin->setRange(0, 999999);
    seedSpin->setValue(0);

    auto* zeroCheck = new QCheckBox("Forzar llegada 0 en P1", &dialog);
    zeroCheck->setChecked(true);

    form->addRow("Cantidad:", countSpin);
    form->addRow("Llegada mín.:", minArrSpin);
    form->addRow("Llegada máx.:", maxArrSpin);
    form->addRow("Ráfaga mín.:", minBurstSpin);
    form->addRow("Ráfaga máx.:", maxBurstSpin);
    form->addRow("Prioridad mín.:", minPrioSpin);
    form->addRow("Prioridad máx.:", maxPrioSpin);
    form->addRow("Semilla (0 = azar):", seedSpin);
    form->addRow("", zeroCheck);
    layout->addLayout(form);

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) return false;

    Utils::ProcessGenerator::GenerationParams params;
    params.count = countSpin->value();
    params.minArrival = minArrSpin->value();
    params.maxArrival = std::max(minArrSpin->value(), maxArrSpin->value());
    params.minBurst = minBurstSpin->value();
    params.maxBurst = std::max(minBurstSpin->value(), maxBurstSpin->value());
    params.minPriority = minPrioSpin->value();
    params.maxPriority = std::max(minPrioSpin->value(), maxPrioSpin->value());
    params.seed = static_cast<std::uint32_t>(seedSpin->value());
    params.ensureArrivalAtZero = zeroCheck->isChecked();

    outProcesses = Utils::ProcessGenerator::generateRandomBatch(params);
    return !outProcesses.empty();
}

void saveProcessesDialog(QWidget* parent, const std::vector<Process>& processes) {
    if (processes.empty()) {
        QMessageBox::warning(parent, "Sin procesos", "No hay procesos válidos para guardar.");
        return;
    }
    const QString path = QFileDialog::getSaveFileName(
        parent, "Guardar procesos", defaultExportDir() + "/procesos.csv",
        "CSV (*.csv);;Texto (*.txt)");
    if (path.isEmpty()) return;

    std::string err;
    if (!Utils::FileHandler::saveProcessesToFile(path.toStdString(), processes, err)) {
        QMessageBox::warning(parent, "Error al guardar", QString::fromStdString(err));
        return;
    }
    QMessageBox::information(parent, "Guardado", "Procesos guardados correctamente.");
}

void exportSimulationDialog(QWidget* parent, bool hasResult,
                            const SystemMetrics& metrics,
                            const std::vector<GanttEntry>& gantt) {
    if (!hasResult) {
        QMessageBox::warning(parent, "Sin simulación",
                             "Ejecuta una simulación individual antes de exportar.");
        return;
    }
    const QString path = QFileDialog::getSaveFileName(
        parent, "Exportar reporte de simulación", defaultExportDir() + "/simulacion.csv",
        "CSV (*.csv);;Texto (*.txt)");
    if (path.isEmpty()) return;

    std::string err;
    if (!Utils::FileHandler::exportSimulationReport(path.toStdString(), metrics, gantt, err)) {
        QMessageBox::warning(parent, "Error al exportar", QString::fromStdString(err));
        return;
    }
    QMessageBox::information(parent, "Exportado", "Reporte de simulación guardado.");
}

void exportComparisonDialog(QWidget* parent, bool hasResult,
                            const std::vector<SystemMetrics>& results,
                            const SystemMetrics& best) {
    if (!hasResult || results.empty()) {
        QMessageBox::warning(parent, "Sin comparación",
                             "Ejecuta 'Comparar los 4' antes de exportar.");
        return;
    }
    const QString path = QFileDialog::getSaveFileName(
        parent, "Exportar reporte comparativo", defaultExportDir() + "/comparacion.csv",
        "CSV (*.csv);;Texto (*.txt)");
    if (path.isEmpty()) return;

    std::string err;
    if (!Utils::FileHandler::exportComparisonReport(path.toStdString(), results, best, err)) {
        QMessageBox::warning(parent, "Error al exportar", QString::fromStdString(err));
        return;
    }
    QMessageBox::information(parent, "Exportado", "Reporte comparativo guardado.");
}

}  // namespace UI::Dialogs