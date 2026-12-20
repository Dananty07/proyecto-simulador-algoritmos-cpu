#pragma once
/**
 * @file UI/utils_dialogs.h
 * @brief Diálogos auxiliares de Qt para generación aleatoria y exportación de reportes.
 */

#include <QWidget>

#include <vector>

#include "Core/metrics.h"
#include "Core/process.h"
#include "Core/scheduler.h"

namespace UI::Dialogs {

bool runRandomGeneratorDialog(QWidget* parent, int maxProcesses,
                              std::vector<Process>& outProcesses);

void saveProcessesDialog(QWidget* parent, const std::vector<Process>& processes);

void exportSimulationDialog(QWidget* parent, bool hasResult,
                            const SystemMetrics& metrics,
                            const std::vector<GanttEntry>& gantt);

void exportComparisonDialog(QWidget* parent, bool hasResult,
                            const std::vector<SystemMetrics>& results,
                            const SystemMetrics& best);

}  // namespace UI::Dialogs