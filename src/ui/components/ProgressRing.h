#pragma once

#include "ui/ThemeManager.h"

#include <QWidget>

class QVariantAnimation;

// Animated circular progress indicator with centre text.
class ProgressRing : public QWidget
{
    Q_OBJECT
public:
    explicit ProgressRing(QWidget *parent = nullptr);

    void setProgress(double fraction);               // 0..1 (values above 1 show the "over" colour)
    void setRole(Role role) { m_role = role; update(); }
    void setThickness(int px) { m_thickness = px; update(); }
    void setCenterText(const QString &big, const QString &small = QString());
    double progress() const { return m_target; }

    QSize sizeHint() const override { return { 180, 180 }; }
    QSize minimumSizeHint() const override { return { 96, 96 }; }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    double m_shown = 0;
    double m_target = 0;
    int m_thickness = 14;
    Role m_role = Role::Accent;
    QString m_big, m_small;
    QVariantAnimation *m_anim;
};
