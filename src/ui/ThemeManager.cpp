#include "ui/ThemeManager.h"

#include "repo/SettingsRepository.h"
#include "ui/IconProvider.h"

#include <QApplication>
#include <QDir>
#include <QFont>
#include <QGuiApplication>
#include <QPalette>
#include <QSettings>
#include <QStandardPaths>
#include <QStyleFactory>
#include <QStyleHints>
#include <QTransform>

namespace {

QString css(const QColor &c)
{
    if (c.alpha() == 255)
        return c.name(QColor::HexRgb);
    return QStringLiteral("rgba(%1,%2,%3,%4)").arg(c.red()).arg(c.green()).arg(c.blue()).arg(c.alpha());
}

QColor withAlpha(QColor c, int alpha)
{
    c.setAlpha(alpha);
    return c;
}

} // namespace

ThemeManager &ThemeManager::instance()
{
    static ThemeManager t;
    return t;
}

QList<ThemeManager::Accent> ThemeManager::accents()
{
    return {
        { "navy", "Navy blue", QColor("#1F4E8C") },
        { "blue", "Blue", QColor("#2563EB") },
        { "teal", "Teal", QColor("#0F766E") },
        { "green", "Green", QColor("#15803D") },
        { "orange", "Orange", QColor("#C2410C") },
        { "red", "Red", QColor("#B91C1C") },
    };
}

QString ThemeManager::modeKey(Mode m)
{
    switch (m) {
    case Mode::Light: return QStringLiteral("light");
    case Mode::Dark: return QStringLiteral("dark");
    default: return QStringLiteral("system");
    }
}

ThemeManager::Mode ThemeManager::modeFromKey(const QString &key)
{
    if (key == QLatin1String("light")) return Mode::Light;
    if (key == QLatin1String("dark")) return Mode::Dark;
    return Mode::System;
}

bool ThemeManager::systemPrefersDark() const
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
#else
    return m_systemDark;
#endif
}

void ThemeManager::initialize(QApplication &app)
{
    m_app = &app;
    m_systemDark = app.palette().color(QPalette::Window).lightness() < 128;   // before we restyle
    if (QStyle *fusion = QStyleFactory::create(QStringLiteral("Fusion")))
        app.setStyle(fusion);

    QFont f = app.font();
    f.setPointSizeF(qMax(10.0, f.pointSizeF()));
    app.setFont(f);

    QSettings s;
    m_mode = modeFromKey(s.value(QStringLiteral("theme/mode"), QStringLiteral("light")).toString());
    m_accentKey = s.value(QStringLiteral("theme/accent"), QStringLiteral("navy")).toString();

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        if (m_mode == Mode::System)
            rebuild();
    });
#endif
    rebuild();
}

void ThemeManager::setMode(Mode mode)
{
    if (m_mode == mode)
        return;
    m_mode = mode;
    QSettings().setValue(QStringLiteral("theme/mode"), modeKey(mode));
    rebuild();
}

void ThemeManager::setAccent(const QString &key)
{
    if (m_accentKey == key)
        return;
    m_accentKey = key;
    QSettings().setValue(QStringLiteral("theme/accent"), key);
    rebuild();
}

void ThemeManager::loadForUser(qint64 userId)
{
    const Mode mode = modeFromKey(SettingsRepository::get(userId, QStringLiteral("theme.mode"), modeKey(m_mode)));
    const QString accent = SettingsRepository::get(userId, QStringLiteral("theme.accent"), m_accentKey);
    const bool changed = (mode != m_mode) || (accent != m_accentKey);
    m_mode = mode;
    m_accentKey = accent;
    QSettings s;
    s.setValue(QStringLiteral("theme/mode"), modeKey(m_mode));
    s.setValue(QStringLiteral("theme/accent"), m_accentKey);
    if (changed)
        rebuild();
}

void ThemeManager::saveForUser(qint64 userId) const
{
    SettingsRepository::set(userId, QStringLiteral("theme.mode"), modeKey(m_mode));
    SettingsRepository::set(userId, QStringLiteral("theme.accent"), m_accentKey);
}

void ThemeManager::rebuild()
{
    const bool dark = (m_mode == Mode::Dark) || (m_mode == Mode::System && systemPrefersDark());

    QColor accent = accents().first().color;      // navy blue
    bool known = false;
    for (const Accent &a : accents())
        if (a.key == m_accentKey) {
            accent = a.color;
            known = true;
        }
    if (!known)
        m_accentKey = accents().first().key;       // e.g. a colour name saved by an older version

    Palette p;
    p.dark = dark;
    if (dark) {
        p.bg = "#0E1117";        p.sidebar = "#0A0D12";    p.surface = "#161B22";
        p.surfaceAlt = "#1E242D"; p.border = "#2A313C";
        p.text = "#E6EAF2";      p.textMuted = "#9AA5B8";  p.textFaint = "#6B778C";
        p.success = "#34D399";   p.warning = "#FBBF24";    p.danger = "#F87171";  p.info = "#38BDF8";
        p.grid = QColor(255, 255, 255, 18);
        p.shadow = QColor(0, 0, 0, 120);
        p.accent = accent.lighter(112);
    } else {
        p.bg = "#F4F6F9";        p.sidebar = "#EAEFF5";    p.surface = "#FFFFFF";
        p.surfaceAlt = "#F4F6F9"; p.border = "#CBD3DF";
        p.text = "#1F2937";      p.textMuted = "#54606F";  p.textFaint = "#8591A1";
        p.success = "#15803D";   p.warning = "#B45309";    p.danger = "#B91C1C";  p.info = "#1D6FA5";
        p.grid = QColor(15, 23, 42, 20);
        p.shadow = QColor(15, 23, 42, 38);
        p.accent = accent;
    }
    p.accentHover = dark ? p.accent.lighter(115) : p.accent.darker(112);
    p.accentSoft = withAlpha(p.accent, dark ? 40 : 30);
    p.onAccent = Qt::white;
    p.calories = dark ? QColor("#FB923C") : QColor("#F97316");
    p.water = dark ? QColor("#38BDF8") : QColor("#0EA5E9");
    p.protein = dark ? QColor("#60A5FA") : QColor("#3B82F6");
    p.carbs = dark ? QColor("#FBBF24") : QColor("#F59E0B");
    p.fat = dark ? QColor("#F472B6") : QColor("#EC4899");
    p.workout = dark ? QColor("#34D399") : QColor("#10B981");
    m_pal = p;

    if (m_app) {
        QPalette pal;
        pal.setColor(QPalette::Window, p.bg);
        pal.setColor(QPalette::WindowText, p.text);
        pal.setColor(QPalette::Base, p.surfaceAlt);
        pal.setColor(QPalette::AlternateBase, p.surface);
        pal.setColor(QPalette::Text, p.text);
        pal.setColor(QPalette::Button, p.surfaceAlt);
        pal.setColor(QPalette::ButtonText, p.text);
        pal.setColor(QPalette::ToolTipBase, p.surface);
        pal.setColor(QPalette::ToolTipText, p.text);
        pal.setColor(QPalette::Highlight, p.accent);
        pal.setColor(QPalette::HighlightedText, p.onAccent);
        pal.setColor(QPalette::PlaceholderText, p.textFaint);
        pal.setColor(QPalette::Link, p.accent);
        pal.setColor(QPalette::Disabled, QPalette::Text, p.textFaint);
        pal.setColor(QPalette::Disabled, QPalette::ButtonText, p.textFaint);
        pal.setColor(QPalette::Disabled, QPalette::WindowText, p.textFaint);
        m_app->setPalette(pal);
        writeAssets();
        m_app->setStyleSheet(buildStyleSheet());
    }
    emit themeChanged();
}

// The few QSS images (combo arrow, check mark) are rendered once per theme into the cache folder.
void ThemeManager::writeAssets()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir().mkpath(dir);
    const QString tag = m_pal.dark ? QStringLiteral("d") : QStringLiteral("l");
    m_chevronPath = QDir(dir).filePath(QStringLiteral("chevron-%1.png").arg(tag));
    m_checkPath = QDir(dir).filePath(QStringLiteral("check.png"));
    IconProvider::pixmap(Icon::ChevronRight, m_pal.textMuted, 14).transformed(QTransform().rotate(90)).save(m_chevronPath);
    IconProvider::pixmap(Icon::Check, Qt::white, 14).save(m_checkPath);
    m_chevronPath = QDir::fromNativeSeparators(m_chevronPath);
    m_checkPath = QDir::fromNativeSeparators(m_checkPath);
}

QString ThemeManager::buildStyleSheet() const
{
    const Palette &p = m_pal;
    const QList<QPair<QString, QString>> tokens = {
        { "@bg@", css(p.bg) }, { "@sidebar@", css(p.sidebar) }, { "@surface@", css(p.surface) },
        { "@alt@", css(p.surfaceAlt) }, { "@border@", css(p.border) }, { "@text@", css(p.text) },
        { "@muted@", css(p.textMuted) }, { "@faint@", css(p.textFaint) }, { "@accent@", css(p.accent) },
        { "@accentHover@", css(p.accentHover) }, { "@accentSoft@", css(p.accentSoft) },
        { "@onAccent@", css(p.onAccent) }, { "@success@", css(p.success) }, { "@warning@", css(p.warning) },
        { "@danger@", css(p.danger) }, { "@info@", css(p.info) },
        { "@successSoft@", css(withAlpha(p.success, 36)) }, { "@warningSoft@", css(withAlpha(p.warning, 40)) },
        { "@dangerSoft@", css(withAlpha(p.danger, 36)) }, { "@infoSoft@", css(withAlpha(p.info, 36)) },
        { "@dangerHover@", css(p.dark ? p.danger.lighter(110) : p.danger.darker(110)) },
        { "@chevron@", m_chevronPath }, { "@check@", m_checkPath },
    };

    QString qss = QStringLiteral(R"QSS(
* { outline: none; }
QWidget { color: @text@; font-size: 13px; }
QMainWindow, QDialog, QMessageBox { background: @bg@; }
QLabel { background: transparent; }
QFrame#Sidebar { background: @sidebar@; border: none; border-right: 1px solid @border@; }
QFrame#Hero { background: @accent@; }
QFrame#Hero QLabel { color: white; }
QFrame#Hero QLabel[role="herosub"] { color: rgba(255,255,255,0.80); font-size: 14px; }
QFrame#Hero QLabel[role="herotitle"] { font-size: 28px; font-weight: 700; }
QFrame#HeroChip { background: rgba(255,255,255,0.14); border-radius: 4px; }

QLabel[role="title"] { font-size: 21px; font-weight: 700; }
QLabel[role="h2"] { font-size: 15px; font-weight: 600; }
QLabel[role="h3"] { font-size: 13px; font-weight: 600; }
QLabel[role="subtitle"] { color: @muted@; font-size: 13px; }
QLabel[role="muted"] { color: @muted@; }
QLabel[role="small"] { color: @muted@; font-size: 12px; }
QLabel[role="caption"] { color: @muted@; font-size: 11px; font-weight: 600; }
QLabel[role="value"] { font-size: 22px; font-weight: 700; }
QLabel[role="bigvalue"] { font-size: 32px; font-weight: 700; }
QLabel[role="error"] { color: @danger@; font-size: 12px; }
QLabel[role="ok"] { color: @success@; font-size: 12px; }
QLabel[tone] { border-radius: 4px; padding: 2px 8px; font-size: 12px; font-weight: 600; }
QLabel[tone="success"] { background: @successSoft@; color: @success@; }
QLabel[tone="warning"] { background: @warningSoft@; color: @warning@; }
QLabel[tone="danger"] { background: @dangerSoft@; color: @danger@; }
QLabel[tone="info"] { background: @infoSoft@; color: @info@; }
QLabel[tone="accent"] { background: @accentSoft@; color: @accent@; }
QLabel[tone="neutral"] { background: @alt@; color: @muted@; }

Card { background: @surface@; border: 1px solid @border@; border-radius: 6px; }
Card[flat="true"] { background: @alt@; border: none; border-radius: 6px; }
QFrame[rowItem="true"] { background: @alt@; border: none; border-radius: 6px; }
QFrame[rowItem="true"]:hover { background: @accentSoft@; }
QFrame#Divider { background: @border@; border: none; max-height: 1px; min-height: 1px; }

QPushButton { background: @surface@; border: 1px solid @border@; border-radius: 5px; padding: 6px 14px; font-weight: 500; }
QPushButton:hover { background: @alt@; border-color: @faint@; }
QPushButton:pressed { background: @border@; }
QPushButton:disabled { color: @faint@; background: @alt@; border-color: @border@; }
QPushButton[variant="primary"] { background: @accent@; border: 1px solid @accent@; color: @onAccent@; }
QPushButton[variant="primary"]:hover { background: @accentHover@; border-color: @accentHover@; }
QPushButton[variant="primary"]:disabled { background: @accentSoft@; border-color: transparent; color: @faint@; }
QPushButton[variant="danger"] { background: @danger@; border: 1px solid @danger@; color: white; }
QPushButton[variant="danger"]:hover { background: @dangerHover@; }
QPushButton[variant="outlineDanger"] { background: transparent; border: 1px solid @danger@; color: @danger@; }
QPushButton[variant="outlineDanger"]:hover { background: @dangerSoft@; }
QPushButton[variant="ghost"] { background: transparent; border: 1px solid transparent; color: @muted@; }
QPushButton[variant="ghost"]:hover { background: @alt@; color: @text@; }
QPushButton[variant="link"] { background: transparent; border: none; color: @accent@; padding: 4px 2px; }
QPushButton[variant="link"]:hover { text-decoration: underline; }
QPushButton[variant="chip"] { background: @surface@; border: 1px solid @border@; border-radius: 5px; padding: 5px 14px; color: @muted@; }
QPushButton[variant="chip"]:hover { color: @text@; }
QPushButton[variant="chip"]:checked { background: @accentSoft@; border: 1px solid @accent@; color: @accent@; }
QPushButton[variant="icon"] { background: transparent; border: none; border-radius: 5px; padding: 5px; }
QPushButton[variant="icon"]:hover { background: @alt@; }
QToolButton { background: transparent; border: none; border-radius: 8px; padding: 6px; }
QToolButton:hover { background: @alt@; }
QToolButton::menu-indicator { image: none; }

QLineEdit, QSpinBox, QDoubleSpinBox, QDateEdit, QComboBox, QPlainTextEdit, QTextEdit {
    background: @surface@; border: 1px solid @border@; border-radius: 5px; padding: 5px 8px;
    selection-background-color: @accent@; selection-color: @onAccent@; min-height: 20px; }
QLineEdit:hover, QSpinBox:hover, QDoubleSpinBox:hover, QDateEdit:hover, QComboBox:hover { border-color: @faint@; }
QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QDateEdit:focus, QComboBox:focus,
QPlainTextEdit:focus, QTextEdit:focus { border: 1px solid @accent@; }
QLineEdit[invalid="true"], QSpinBox[invalid="true"], QDoubleSpinBox[invalid="true"],
QDateEdit[invalid="true"], QComboBox[invalid="true"] { border: 1px solid @danger@; }
QLineEdit:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled, QComboBox:disabled { color: @faint@; }
QSpinBox::up-button, QSpinBox::down-button, QDoubleSpinBox::up-button, QDoubleSpinBox::down-button { width: 0px; border: none; }
QDateEdit::drop-down, QComboBox::drop-down { border: none; width: 28px; subcontrol-origin: padding; subcontrol-position: center right; }
QDateEdit::down-arrow, QComboBox::down-arrow { image: url(@chevron@); width: 14px; height: 14px; }
QComboBox QAbstractItemView, QCompleter QAbstractItemView { background: @surface@; border: 1px solid @border@; padding: 4px;
    selection-background-color: @accentSoft@; selection-color: @text@; outline: 0; }
QComboBox QAbstractItemView::item { min-height: 28px; padding: 2px 8px; }
QCalendarWidget QWidget { background: @surface@; color: @text@; }
QCalendarWidget QAbstractItemView { selection-background-color: @accent@; selection-color: @onAccent@; background: @surface@; }
QCalendarWidget QToolButton { color: @text@; background: transparent; padding: 4px 8px; border-radius: 6px; }
QCalendarWidget QToolButton:hover { background: @alt@; }
QCalendarWidget QMenu { background: @surface@; }
QCalendarWidget QSpinBox { padding: 2px 6px; }
QMenu { background: @surface@; border: 1px solid @border@; padding: 6px; }
QMenu::item { padding: 8px 20px; border-radius: 6px; }
QMenu::item:selected { background: @accentSoft@; color: @text@; }
QMenu::separator { height: 1px; background: @border@; margin: 6px 8px; }
QToolTip { background: @surface@; color: @text@; border: 1px solid @border@; padding: 6px 8px; }

QCheckBox { spacing: 8px; background: transparent; }
QCheckBox::indicator { width: 18px; height: 18px; border-radius: 5px; border: 1px solid @faint@; background: transparent; }
QCheckBox::indicator:hover { border-color: @accent@; }
QCheckBox::indicator:checked { background: @accent@; border: 1px solid @accent@; image: url(@check@); }

QProgressBar { background: @border@; border: none; border-radius: 3px; min-height: 8px; max-height: 8px; text-align: center; color: transparent; }
QProgressBar::chunk { background: @accent@; border-radius: 3px; }
QProgressBar[state="ok"]::chunk { background: @success@; }
QProgressBar[state="warn"]::chunk { background: @warning@; }
QProgressBar[state="bad"]::chunk { background: @danger@; }
QProgressBar[state="protein"]::chunk { background: PROTEIN; }
QProgressBar[state="carbs"]::chunk { background: CARBS; }
QProgressBar[state="fat"]::chunk { background: FAT; }
QProgressBar[state="water"]::chunk { background: WATER; }
QProgressBar[state="calories"]::chunk { background: CALORIES; }
)QSS");

    qss += QStringLiteral(R"QSS(
QAbstractScrollArea { background: transparent; border: none; }
QScrollArea { background: transparent; border: none; }
QScrollArea > QWidget > QWidget { background: transparent; }
QScrollBar:vertical { background: transparent; width: 12px; margin: 2px 2px 2px 2px; }
QScrollBar::handle:vertical { background: @border@; border-radius: 4px; min-height: 36px; margin: 0 2px; }
QScrollBar::handle:vertical:hover { background: @faint@; }
QScrollBar:horizontal { background: transparent; height: 12px; margin: 2px; }
QScrollBar::handle:horizontal { background: @border@; border-radius: 4px; min-width: 36px; margin: 2px 0; }
QScrollBar::handle:horizontal:hover { background: @faint@; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; background: none; border: none; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }

QTableWidget, QTableView { background: @surface@; border: 1px solid @border@; gridline-color: @border@; alternate-background-color: @alt@;
    selection-background-color: @accentSoft@; selection-color: @text@; }
QTableWidget::item { padding: 4px 8px; }
QTableWidget::item:selected { background: @accentSoft@; color: @text@; }
QHeaderView { background: @alt@; border: none; }
QHeaderView::section { background: @alt@; color: @text@; border: none; border-right: 1px solid @border@; border-bottom: 1px solid @border@;
    padding: 6px 8px; font-weight: 600; font-size: 12px; }
QTableCornerButton::section { background: @alt@; border: none; }

QDialogButtonBox QPushButton { min-width: 84px; }
QMessageBox QLabel { color: @text@; }
)QSS");

    qss.replace(QStringLiteral("PROTEIN"), css(p.protein));
    qss.replace(QStringLiteral("CARBS"), css(p.carbs));
    qss.replace(QStringLiteral("FAT"), css(p.fat));
    qss.replace(QStringLiteral("WATER"), css(p.water));
    qss.replace(QStringLiteral("CALORIES"), css(p.calories));
    for (const auto &t : tokens)
        qss.replace(t.first, t.second);
    return qss;
}
