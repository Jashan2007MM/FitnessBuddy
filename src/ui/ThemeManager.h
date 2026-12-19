#pragma once

#include <QColor>
#include <QList>
#include <QObject>
#include <QString>

class QApplication;

// Semantic colours so custom-painted widgets follow the theme instead of hard-coding hex values.
enum class Role { Accent, Calories, Water, Protein, Carbs, Fat, Workout, Success, Warning, Danger, Info, Muted };

struct Palette {
    bool dark = false;
    QColor bg, sidebar, surface, surfaceAlt, border, text, textMuted, textFaint;
    QColor accent, accentHover, accentSoft, onAccent;
    QColor success, warning, danger, info;
    QColor calories, water, protein, carbs, fat, workout;
    QColor grid, shadow;

    QColor color(Role r) const
    {
        switch (r) {
        case Role::Accent: return accent;
        case Role::Calories: return calories;
        case Role::Water: return water;
        case Role::Protein: return protein;
        case Role::Carbs: return carbs;
        case Role::Fat: return fat;
        case Role::Workout: return workout;
        case Role::Success: return success;
        case Role::Warning: return warning;
        case Role::Danger: return danger;
        case Role::Info: return info;
        case Role::Muted: return textMuted;
        }
        return accent;
    }
};

// Owns the dark/light palette, the accent colour and the application style sheet.
// Custom-painted widgets read palette() and repaint on themeChanged().
class ThemeManager : public QObject
{
    Q_OBJECT
public:
    enum class Mode { Light, Dark, System };
    struct Accent {
        QString key;
        QString name;
        QColor color;
    };

    static ThemeManager &instance();
    static QList<Accent> accents();
    static QString modeKey(Mode m);
    static Mode modeFromKey(const QString &key);

    // Call once after QApplication exists: Fusion style, fonts, saved theme.
    void initialize(QApplication &app);

    Mode mode() const { return m_mode; }
    QString accentKey() const { return m_accentKey; }
    void setMode(Mode mode);
    void setAccent(const QString &key);
    bool isDark() const { return m_pal.dark; }
    const Palette &palette() const { return m_pal; }

    // Per-user persistence (the login screen uses the last-used values from QSettings).
    void loadForUser(qint64 userId);
    void saveForUser(qint64 userId) const;

signals:
    void themeChanged();

private:
    ThemeManager() = default;
    void rebuild();
    bool systemPrefersDark() const;
    QString buildStyleSheet() const;
    void writeAssets();

    QApplication *m_app = nullptr;
    Mode m_mode = Mode::System;
    QString m_accentKey = QStringLiteral("navy");
    Palette m_pal;
    QString m_chevronPath;
    QString m_checkPath;
    bool m_systemDark = false;
};
