#pragma once

#include <QCheckBox>
#include <QHBoxLayout>
#include <QPushButton>
#include <QTableWidget>
#include <QWidget>
#include <functional>

// Small helpers that put ordinary Qt widgets (check box, buttons) into QTableWidget cells.
namespace tablecells {

inline QCheckBox *setCheckCell(QTableWidget *t, int row, int col, bool checked, const QString &tip, std::function<void(bool)> onClick)
{
    auto *holder = new QWidget(t);
    auto *lay = new QHBoxLayout(holder);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setAlignment(Qt::AlignCenter);
    auto *box = new QCheckBox(holder);
    box->setChecked(checked);
    box->setToolTip(tip);
    QObject::connect(box, &QCheckBox::clicked, box, [onClick](bool on) { onClick(on); });
    lay->addWidget(box);
    t->setCellWidget(row, col, holder);
    return box;
}

inline void setButtonsCell(QTableWidget *t, int row, int col, std::function<void()> onEdit, std::function<void()> onDelete)
{
    auto *holder = new QWidget(t);
    auto *lay = new QHBoxLayout(holder);
    lay->setContentsMargins(4, 2, 4, 2);
    lay->setSpacing(6);
    auto *edit = new QPushButton(QStringLiteral("Edit"), holder);
    auto *del = new QPushButton(QStringLiteral("Delete"), holder);
    QObject::connect(edit, &QPushButton::clicked, edit, [onEdit] { onEdit(); });
    QObject::connect(del, &QPushButton::clicked, del, [onDelete] { onDelete(); });
    lay->addWidget(edit);
    lay->addWidget(del);
    t->setCellWidget(row, col, holder);
}

inline QTableWidgetItem *textItem(const QString &text, Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter)
{
    auto *it = new QTableWidgetItem(text);
    it->setTextAlignment(align);
    return it;
}

} // namespace tablecells
