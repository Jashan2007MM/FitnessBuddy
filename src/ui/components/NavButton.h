#pragma once

#include "ui/IconProvider.h"

#include <QAbstractButton>

// Sidebar navigation entry: icon + label, rounded highlight, collapses to icon-only.
class NavButton : public QAbstractButton
{
    Q_OBJECT
public:
    explicit NavButton(QWidget *parent = nullptr);

    void setIconId(Icon icon) { m_icon = icon; update(); }
    void setCompact(bool compact);
    bool isCompact() const { return m_compact; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *) override;
    void enterEvent(QEnterEvent *) override { m_hover = true; update(); }
    void leaveEvent(QEvent *) override { m_hover = false; update(); }

private:
    Icon m_icon = Icon::Home;
    bool m_compact = false;
    bool m_hover = false;
};
