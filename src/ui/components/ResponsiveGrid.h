#pragma once

#include <QList>
#include <QWidget>

class QGridLayout;

// A container that re-flows its children into as many equal columns as fit
// (like a CSS grid with `repeat(auto-fit, minmax(minItemWidth, 1fr))`).
//
// In Qt Designer: drop widgets straight into a ResponsiveGrid (promoted QWidget),
// set the dynamic property "gridSpan" (int) on a child to make it span several
// columns (0 = the whole row), then call adoptChildren() once after setupUi().
class ResponsiveGrid : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(int minItemWidth READ minItemWidth WRITE setMinItemWidth)
    Q_PROPERTY(int gap READ gap WRITE setGap)
public:
    explicit ResponsiveGrid(QWidget *parent = nullptr);

    int minItemWidth() const { return m_minWidth; }
    void setMinItemWidth(int w);
    int gap() const { return m_gap; }
    void setGap(int g);

    void adoptChildren();
    void addItem(QWidget *w, int span = 1);   // span 0 = full row
    void relayout();                          // call after toggling visibility yourself (normally automatic)

    QSize minimumSizeHint() const override;

protected:
    void resizeEvent(QResizeEvent *e) override;
    bool eventFilter(QObject *watched, QEvent *e) override;

private:
    void scheduleRelayout();
    int columnsFor(int width, int visibleCount) const;

    struct Item {
        QWidget *w;
        int span;
    };
    QList<Item> m_items;
    QGridLayout *m_grid;
    int m_minWidth = 240;
    int m_gap = 18;
    int m_cols = 0;
    bool m_queued = false;
};
