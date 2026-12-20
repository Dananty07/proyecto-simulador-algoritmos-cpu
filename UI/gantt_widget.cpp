/**
 * @file UI/gantt_widget.cpp
 * @brief Implementación de GanttWidget y ComparisonChartWidget.
 */

#include "UI/gantt_widget.h"

#include <QColor>
#include <QFont>
#include <QPainter>
#include <QPen>
#include <QRect>

#include <algorithm>

namespace {

QColor colorForPid(int pid, bool idle) {
    if (idle) return QColor(148, 163, 184, 210);
    static const QColor palette[] = {
        QColor(46, 134, 193, 225), QColor(52, 152, 219, 225),
        QColor(26, 188, 156, 220), QColor(93, 173, 226, 230),
        QColor(72, 201, 176, 220), QColor(41, 128, 185, 225),
        QColor(133, 193, 233, 230), QColor(36, 113, 163, 225)
    };
    constexpr int n = static_cast<int>(sizeof(palette) / sizeof(palette[0]));
    return palette[(pid - 1 + n * 100) % n];
}

}  // namespace

GanttWidget::GanttWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(115);
}

void GanttWidget::setGantt(const std::vector<GanttEntry>& entries, const QString& title) {
    entries_.clear();
    for (const auto& e : entries) {
        if (e.duration() <= 0) continue;
        if (!entries_.empty() && entries_.back().pid == e.pid && entries_.back().end == e.start) {
            entries_.back().end = e.end;
        } else {
            entries_.push_back(e);
        }
    }
    title_ = title;
    updateGeometry();
    update();
}

void GanttWidget::clear() {
    entries_.clear();
    title_.clear();
    updateGeometry();
    update();
}

QSize GanttWidget::sizeHint() const {
    const int total = entries_.empty() ? 0 : entries_.back().end;
    return QSize(std::max(640, total * 36 + 60), 120);
}

void GanttWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), QColor(248, 252, 255, 240));

    QFont titleFont = p.font();
    titleFont.setBold(true);
    p.setFont(titleFont);
    p.setPen(QColor(22, 66, 110));
    p.drawText(14, 22, title_.isEmpty()
        ? "Diagrama de Gantt (ejecuta una simulación)"
        : "Diagrama de Gantt — " + title_);

    if (entries_.empty()) return;

    const int marginX = 20;
    const int barY = 36;
    const int barH = 44;
    const int totalTime = std::max(1, entries_.back().end);
    const int availW = std::max(100, width() - marginX * 2);
    const double pxPerUnit = static_cast<double>(availW) / totalTime;

    QFont tickFont = p.font();
    tickFont.setBold(false);
    tickFont.setPointSize(9);

    for (const auto& e : entries_) {
        const int x1 = marginX + static_cast<int>(e.start * pxPerUnit);
        const int x2 = marginX + static_cast<int>(e.end * pxPerUnit);
        const int w = std::max(2, x2 - x1);
        const bool idle = e.isIdle();

        QRect block(x1, barY, w, barH);
        p.setBrush(colorForPid(e.pid, idle));
        p.setPen(QPen(QColor(27, 79, 114, 180), 1));
        p.drawRoundedRect(block, 3, 3);

        QRect gloss(x1 + 1, barY + 1, std::max(1, w - 2), barH / 2 - 1);
        p.fillRect(gloss, QColor(255, 255, 255, 70));

        p.setPen(Qt::white);
        QFont labelFont = tickFont;
        labelFont.setBold(true);
        p.setFont(labelFont);
        if (w >= 20) p.drawText(block, Qt::AlignCenter, idle ? "--" : QString("P%1").arg(e.pid));

        p.setFont(tickFont);
        p.setPen(QColor(22, 66, 110));
        p.drawText(x1 - 4, barY + barH + 18, QString::number(e.start));
    }

    const int endX = marginX + static_cast<int>(entries_.back().end * pxPerUnit);
    p.drawText(endX - 6, barY + barH + 18, QString::number(entries_.back().end));
}

ComparisonChartWidget::ComparisonChartWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(180);
}

void ComparisonChartWidget::setResults(const std::vector<SystemMetrics>& results) {
    results_ = results;
    update();
}

void ComparisonChartWidget::clear() {
    results_.clear();
    update();
}

void ComparisonChartWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), QColor(248, 252, 255, 240));

    p.setPen(QColor(22, 66, 110));
    QFont titleFont = p.font();
    titleFont.setBold(true);
    p.setFont(titleFont);
    p.drawText(14, 22, "Comparación Visual (Espera, Retorno y Respuesta Promedio — menor es mejor)");

    if (results_.empty()) return;

    double maxVal = 1.0;
    for (const auto& r : results_) {
        maxVal = std::max({maxVal, r.avgWaitingTime, r.avgTurnaroundTime, r.avgResponseTime});
    }

    const int topMargin = 46;
    const int bottomMargin = 36;
    const int leftMargin = 46;
    const int chartH = std::max(40, height() - topMargin - bottomMargin);
    const int chartW = std::max(100, width() - leftMargin - 20);
    const int groupW = chartW / static_cast<int>(results_.size());
    const int barW = std::min(34, std::max(10, (groupW - 26) / 3));

    QFont smallFont = p.font();
    smallFont.setBold(false);
    smallFont.setPointSize(8);
    p.setFont(smallFont);

    p.setPen(QColor(127, 179, 213));
    p.drawLine(leftMargin, topMargin + chartH, width() - 16, topMargin + chartH);

    const QColor colors[3] = {
        QColor(46, 134, 193, 220),
        QColor(26, 188, 156, 210),
        QColor(133, 193, 233, 235)
    };

    for (std::size_t i = 0; i < results_.size(); ++i) {
        const auto& r = results_[i];
        const double vals[3] = {r.avgWaitingTime, r.avgTurnaroundTime, r.avgResponseTime};
        const int startX = leftMargin + static_cast<int>(i) * groupW + (groupW - barW * 3 - 8) / 2;

        for (int b = 0; b < 3; ++b) {
            const int h = static_cast<int>((vals[b] / maxVal) * chartH);
            const int x = startX + b * (barW + 4);
            const int y = topMargin + chartH - h;
            QRect bar(x, y, barW, h);
            p.setBrush(colors[b]);
            p.setPen(QPen(QColor(27, 79, 114, 150), 1));
            p.drawRoundedRect(bar, 2, 2);

            p.setPen(QColor(22, 66, 110));
            p.drawText(x - 4, y - 18, barW + 8, 14, Qt::AlignCenter,
                       QString::number(vals[b], 'f', 1));
        }

        QString shortName = QString::fromStdString(r.algorithmName).section('(', 0, 0).trimmed();
        if (shortName.isEmpty()) shortName = QString::fromStdString(r.algorithmName);
        p.drawText(leftMargin + static_cast<int>(i) * groupW, topMargin + chartH + 6,
                   groupW, 18, Qt::AlignCenter, shortName);
    }

    const char* labels[3] = {"Espera", "Retorno", "Respuesta"};
    int lx = width() - 250;
    for (int b = 0; b < 3; ++b) {
        p.fillRect(lx, 11, 12, 12, colors[b]);
        p.setPen(QColor(22, 66, 110));
        p.drawText(lx + 16, 21, labels[b]);
        lx += 78;
    }
}