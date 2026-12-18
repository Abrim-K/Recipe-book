#include "RecipeChart.h"
#include <QPainter>
#include <algorithm>

RecipeChart::RecipeChart(QWidget *parent) : QWidget(parent)
{
    setMinimumHeight(180);
}

void RecipeChart::setCategoryCounts(const QMap<QString,int> &counts)
{
    m_counts = counts;
    update();
}

void RecipeChart::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), palette().base());
    if (m_counts.isEmpty()) {
        painter.drawText(rect(), Qt::AlignCenter, tr("Нет данных для диаграммы"));
        return;
    }
    int max = 1;
    for (int value : m_counts) max = std::max(max, value);
    const int width = rect().width();
    const int height = rect().height();
    const int count = m_counts.size();
    const int barWidth = std::max(20, (width - 30) / std::max(1, count) - 10);
    int x = 15;
    int i = 0;
    const QColor colors[] = {QColor("#e07a5f"), QColor("#81b29a"), QColor("#3d405b"),
                             QColor("#f2cc8f"), QColor("#98c1d9")};
    for (auto it = m_counts.cbegin(); it != m_counts.cend(); ++it, ++i) {
        const int barHeight = (height - 45) * it.value() / max;
        const QRect bar(x, height - 35 - barHeight, barWidth, barHeight);
        painter.fillRect(bar, colors[i % 5]);
        painter.drawText(QRect(x - 5, height - 32, barWidth + 10, 28),
                         Qt::AlignHCenter | Qt::AlignTop, it.key());
        painter.drawText(bar.adjusted(0, -18, 0, 0), Qt::AlignCenter, QString::number(it.value()));
        x += barWidth + 15;
    }
}
