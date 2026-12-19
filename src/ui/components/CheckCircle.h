#pragma once

#include "ui/ThemeManager.h"

#include <QAbstractButton>

// Round tick-box used for "eaten" / "completed" toggles.
class CheckCircle : public QAbstractButton
{
    Q_OBJECT
public:
    explicit CheckCircle(QWidget *parent = nullptr);
    void setRole(Role role) { m_role = role; update(); }
    QSize sizeHint() const override { return { 26, 26 }; }

protected:
    void paintEvent(QPaintEvent *) override;
    void enterEvent(QEnterEvent *) override { m_hover = true; update(); }
    void leaveEvent(QEvent *) override { m_hover = false; update(); }

private:
    Role m_role = Role::Success;
    bool m_hover = false;
};
