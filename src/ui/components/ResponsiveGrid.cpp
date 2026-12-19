#include "ui/components/ResponsiveGrid.h"

#include <QEvent>
#include <QGridLayout>
#include <QTimer>

ResponsiveGrid::ResponsiveGrid(QWidget *parent) : QWidget(parent)
{
    m_grid = new QGridLayout(this);
    m_grid->setContentsMargins(0, 0, 0, 0);
    m_grid->setSpacing(m_gap);
    // The widget may be narrower than the sum of its columns; we re-flow instead of growing.
    m_grid->setSizeConstraint(QLayout::SetNoConstraint);
}

void ResponsiveGrid::setMinItemWidth(int w)
{
    m_minWidth = qMax(80, w);
    scheduleRelayout();
}

void ResponsiveGrid::setGap(int g)
{
    m_gap = g;
    m_grid->setSpacing(g);
    scheduleRelayout();
}

void ResponsiveGrid::adoptChildren()
{
    const QObjectList kids = children();
    for (QObject *o : kids) {
        auto *w = qobject_cast<QWidget *>(o);
        if (!w) continue;
        bool ok = false;
        const int span = w->property("gridSpan").toInt(&ok);
        addItem(w, ok ? span : 1);
    }
}

void ResponsiveGrid::addItem(QWidget *w, int span)
{
    w->setParent(this);
    QSizePolicy sp = w->sizePolicy();
    sp.setHorizontalPolicy(QSizePolicy::Ignored);      // equal columns: stretch decides, not content
    w->setSizePolicy(sp);
    w->installEventFilter(this);
    m_items.append({ w, span });
    scheduleRelayout();
}

QSize ResponsiveGrid::minimumSizeHint() const
{
    // Width: a single column is always enough because we re-flow. Height: what the rows
    // need at the CURRENT column count - reporting 0 here lets a scroll area squash the
    // page instead of scrolling.
    return QSize(m_minWidth, m_grid->minimumSize().height());
}

int ResponsiveGrid::columnsFor(int width, int visibleCount) const
{
    int cols = (width + m_gap) / (m_minWidth + m_gap);
    return qBound(1, cols, qMax(1, visibleCount));
}

void ResponsiveGrid::resizeEvent(QResizeEvent *e)
{
    QWidget::resizeEvent(e);
    int visible = 0;
    for (const Item &it : m_items)
        if (!it.w->isHidden()) ++visible;
    if (columnsFor(width(), visible) != m_cols)
        relayout();
}

bool ResponsiveGrid::eventFilter(QObject *watched, QEvent *e)
{
    if (e->type() == QEvent::HideToParent || e->type() == QEvent::ShowToParent)
        scheduleRelayout();
    return QWidget::eventFilter(watched, e);
}

void ResponsiveGrid::scheduleRelayout()
{
    if (m_queued) return;
    m_queued = true;
    QTimer::singleShot(0, this, [this] {
        m_queued = false;
        relayout();
    });
}

void ResponsiveGrid::relayout()
{
    QList<Item> visible;
    for (const Item &it : m_items)
        if (!it.w->isHidden()) visible.append(it);

    const int cols = columnsFor(width() > 0 ? width() : m_minWidth, visible.size());
    for (const Item &it : m_items)
        m_grid->removeWidget(it.w);
    for (int c = 0; c < qMax(cols, m_cols) + 1; ++c)
        m_grid->setColumnStretch(c, c < cols ? 1 : 0);

    int row = 0, col = 0;
    for (const Item &it : visible) {
        int span = it.span <= 0 ? cols : qMin(it.span, cols);
        if (col + span > cols) {
            ++row;
            col = 0;
        }
        m_grid->addWidget(it.w, row, col, 1, span);
        col += span;
        if (col >= cols) {
            ++row;
            col = 0;
        }
    }
    m_cols = cols;
    m_grid->invalidate();
    updateGeometry();
}
