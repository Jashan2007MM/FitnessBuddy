#pragma once

#include <QWidget>

// Horizontal BMI gauge (15 - 40) with the four WHO categories and a marker.
class BmiScale : public QWidget
{
    Q_OBJECT
public:
    explicit BmiScale(QWidget *parent = nullptr);
    void setBmi(double bmi);     // 0 hides the marker

    QSize sizeHint() const override { return { 360, 84 }; }
    QSize minimumSizeHint() const override { return { 220, 84 }; }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    double m_bmi = 0;
};
