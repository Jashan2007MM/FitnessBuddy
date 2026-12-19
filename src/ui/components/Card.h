#pragma once

#include "ui/IconProvider.h"
#include "ui/ThemeManager.h"

#include <QFrame>

class QLabel;
class QProgressBar;
class QPushButton;

// Rounded surface with a soft shadow. Every panel in the app is a Card.
class Card : public QFrame
{
    Q_OBJECT
public:
    explicit Card(QWidget *parent = nullptr);

private:
    void applyShadow();
};

// KPI tile: tinted icon, title, big value, subtitle, optional progress bar + badge.
class StatCard : public Card
{
    Q_OBJECT
public:
    explicit StatCard(QWidget *parent = nullptr);

    void setTitle(const QString &title);
    void setIcon(Icon icon, Role role);
    void setValue(const QString &value);
    void setSubtitle(const QString &text);
    // fraction < 0 hides the bar. state: "" | "ok" | "warn" | "bad" | "water" | "calories" ...
    void setProgress(double fraction, const QString &state = QString());
    void setBadge(const QString &text, const QString &tone = QStringLiteral("neutral"));

private:
    void refreshIcon();

    QLabel *m_icon;
    QLabel *m_title;
    QLabel *m_badge;
    QLabel *m_value;
    QLabel *m_subtitle;
    QProgressBar *m_bar;
    Icon m_iconId = Icon::Activity;
    Role m_role = Role::Accent;
};

// Friendly placeholder for "nothing here yet" with an optional call-to-action.
class EmptyState : public QWidget
{
    Q_OBJECT
public:
    explicit EmptyState(QWidget *parent = nullptr);

    void setContent(Icon icon, const QString &title, const QString &message,
                    const QString &actionText = QString());
    void setCompact(bool compact);

signals:
    void actionTriggered();

private:
    void refreshIcon();

    QLabel *m_icon;
    QLabel *m_title;
    QLabel *m_message;
    QPushButton *m_action;
    Icon m_iconId = Icon::Info;
    bool m_compact = false;
};

// "● Protein ........ 120 g" row used beside donut charts.
class LegendRow : public QWidget
{
    Q_OBJECT
public:
    explicit LegendRow(QWidget *parent = nullptr);
    void setContent(Role role, const QString &label, const QString &value);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QLabel *m_label;
    QLabel *m_value;
    Role m_role = Role::Accent;
};
