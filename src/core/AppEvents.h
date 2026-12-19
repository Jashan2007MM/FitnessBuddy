#pragma once

#include <QObject>

// A tiny publish/subscribe hub. Repositories call notify() after every
// successful write; pages (Dashboard, History, ...) listen and refresh, so
// statistics stay current without the pages knowing about each other.
namespace Domain {
constexpr unsigned None = 0;
constexpr unsigned Profile = 1u << 0;
constexpr unsigned Weight = 1u << 1;
constexpr unsigned Water = 1u << 2;
constexpr unsigned Meals = 1u << 3;
constexpr unsigned Workouts = 1u << 4;
constexpr unsigned Settings = 1u << 5;
constexpr unsigned All = 0xFFFFu;
} // namespace Domain

class AppEvents : public QObject
{
    Q_OBJECT
public:
    static AppEvents &instance();
    void notify(unsigned domains) { emit dataChanged(domains); }

signals:
    void dataChanged(unsigned domains);

private:
    AppEvents() = default;
};
