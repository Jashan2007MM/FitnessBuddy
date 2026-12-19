#pragma once

#include "ui/IconProvider.h"
#include "ui/ThemeManager.h"

#include <QWidget>

class QLabel;

// Compact row: tinted icon badge, title + subtitle, trailing value.
class ListRow : public QWidget
{
    Q_OBJECT
public:
    explicit ListRow(QWidget *parent = nullptr);
    void setContent(Icon icon, Role role, const QString &title, const QString &subtitle, const QString &trailing);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QLabel *m_icon;
    QLabel *m_title;
    QLabel *m_subtitle;
    QLabel *m_trailing;
    Role m_role = Role::Accent;
};
