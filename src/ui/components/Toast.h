#pragma once

#include <QWidget>

class QTimer;

// Transient notification anchored to the bottom centre of the window.
class Toast : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(qreal opacity READ opacity WRITE setOpacity)
public:
    enum class Kind { Info, Success, Error };

    // `anchor` is any widget inside the target window.
    static void show(QWidget *anchor, const QString &text, Kind kind = Kind::Info);
    static void success(QWidget *anchor, const QString &text) { show(anchor, text, Kind::Success); }
    static void error(QWidget *anchor, const QString &text) { show(anchor, text, Kind::Error); }

    qreal opacity() const { return m_opacity; }
    void setOpacity(qreal o) { m_opacity = o; update(); }

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override { dismiss(); }

private:
    Toast(QWidget *window, const QString &text, Kind kind);
    void dismiss();

    QString m_text;
    Kind m_kind;
    qreal m_opacity = 0.0;
    bool m_closing = false;
};
