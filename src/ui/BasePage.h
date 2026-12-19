#pragma once

#include "core/AppEvents.h"
#include "ui/components/Toast.h"

#include <QDate>
#include <QWidget>

// Every sidebar destination.
enum class PageId { Dashboard, Profile, Bmi, Calories, Water, Diet, Workouts, Progress, History, Settings };

// Common behaviour of all feature pages:
//  - knows the signed-in user,
//  - listens to AppEvents and reloads itself when data in one of its domains changes
//    (immediately when visible, on next show otherwise),
//  - gives pages a toast helper and a day-rollover hook.
class BasePage : public QWidget
{
    Q_OBJECT
public:
    explicit BasePage(unsigned domains, QWidget *parent = nullptr);

    // Reload everything from the database.
    virtual void refresh() = 0;
    // Pages with a date navigator jump to the given day.
    virtual void setDate(const QDate &) {}
    // Called when the calendar day changes while the app is open.
    virtual void dayRolledOver(const QDate &oldToday, const QDate &newToday);

    void markDirty() { m_dirty = true; }

signals:
    void navigateRequested(PageId page, const QDate &date);

protected:
    qint64 userId() const;
    void showEvent(QShowEvent *e) override;
    void toast(const QString &text, Toast::Kind kind = Toast::Kind::Success);
    void toastError(const QString &text);
    // Shows a friendly message plus the database error, if any.
    void reportDbError(const QString &what);
    void finishSetup();      // call at the end of each page constructor

private:
    void onDataChanged(unsigned domains);
    unsigned m_domains;
    bool m_dirty = true;
    bool m_queued = false;
};
