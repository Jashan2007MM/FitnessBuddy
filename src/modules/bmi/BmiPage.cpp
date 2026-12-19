#include "modules/bmi/BmiPage.h"

#include "core/FitnessMath.h"
#include "repo/ProfileRepository.h"
#include "repo/WeightRepository.h"
#include "ui/components/BmiScale.h"
#include "ui/components/Card.h"
#include "ui/components/LineChart.h"
#include "ui/components/ResponsiveGrid.h"
#include "ui/components/UiUtils.h"
#include "ui_BmiPage.h"

#include <QDoubleSpinBox>
#include <QLabel>
#include <QPushButton>

using namespace fb;

BmiPage::BmiPage(QWidget *parent) : BasePage(Domain::Profile | Domain::Weight, parent), ui(new Ui::BmiPage)
{
    ui->setupUi(this);
    ui->mainGrid->adoptChildren();
    ui->lowerGrid->adoptChildren();

    ui->trendChart->setUnit(QString(), 1);
    ui->trendChart->setRole(Role::Accent);
    ui->trendEmpty->setContent(Icon::TrendingUp, QStringLiteral("No BMI history yet"),
                               QStringLiteral("Log your weight on the Progress page or with the button above and your BMI trend will appear here."));

    auto edited = [this] {
        if (!m_loading) {
            m_touched = true;
            recalc();
        }
    };
    connect(ui->heightSpin, &QDoubleSpinBox::valueChanged, this, edited);
    connect(ui->weightSpin, &QDoubleSpinBox::valueChanged, this, edited);
    connect(ui->useProfileButton, &QPushButton::clicked, this, &BmiPage::useProfile);
    connect(ui->logWeightButton, &QPushButton::clicked, this, &BmiPage::logWeight);
    finishSetup();
}

BmiPage::~BmiPage()
{
    delete ui;
}

void BmiPage::refresh()
{
    if (userId() == 0)
        return;
    const Profile p = ProfileRepository::get(userId());
    m_profileHeight = p.heightCm;
    if (!m_touched)
        useProfile();
    updateTrend();
}

void BmiPage::useProfile()
{
    const Profile p = ProfileRepository::get(userId());
    m_profileHeight = p.heightCm;
    m_loading = true;
    if (p.heightCm > 0)
        ui->heightSpin->setValue(p.heightCm);
    if (p.weightKg > 0)
        ui->weightSpin->setValue(p.weightKg);
    m_loading = false;
    m_touched = false;
    ui->inputHint->setText(p.hasBodyData() ? QStringLiteral("Using the height and weight from your profile.")
                                           : QStringLiteral("Complete your profile to prefill these values automatically."));
    recalc();
}

void BmiPage::recalc()
{
    const double h = ui->heightSpin->value();
    const double w = ui->weightSpin->value();
    const double bmi = math::bmi(w, h);
    const math::BmiClass cls = math::bmiClass(bmi);

    ui->bmiValue->setText(ui::num(bmi, 1));
    ui->bmiCategory->setText(math::bmiLabel(cls));
    static const char *tones[] = { "info", "success", "warning", "danger" };
    ui::setTone(ui->bmiCategory, QString::fromLatin1(tones[static_cast<int>(cls)]));
    ui->scale->setBmi(bmi);
    ui->adviceLabel->setText(math::bmiAdvice(cls));

    const auto range = math::healthyWeightRange(h);
    ui->rangeLabel->setText(QStringLiteral("%1 - %2").arg(ui::kg(range.first), ui::kg(range.second)));
    if (w < range.first)
        ui->diffLabel->setText(QStringLiteral("%1 below the healthy range").arg(ui::kg(range.first - w)));
    else if (w > range.second)
        ui->diffLabel->setText(QStringLiteral("%1 above the healthy range").arg(ui::kg(w - range.second)));
    else
        ui->diffLabel->setText(QStringLiteral("Within the healthy range"));
}

void BmiPage::logWeight()
{
    const double w = ui->weightSpin->value();
    if (!WeightRepository::upsert(userId(), QDate::currentDate(), w)) {
        reportDbError(QStringLiteral("Could not log your weight"));
        return;
    }
    toast(QStringLiteral("Logged %1 for today").arg(ui::kg(w)));
}

void BmiPage::updateTrend()
{
    QList<ChartPoint> pts;
    const double h = m_profileHeight > 0 ? m_profileHeight : ui->heightSpin->value();
    for (const WeightEntry &e : WeightRepository::all(userId()))
        pts.append({ e.date, math::bmi(e.kg, h) });
    const bool enough = pts.size() >= 2;
    ui->trendChart->setVisible(enough);
    ui->trendEmpty->setVisible(!enough);
    if (enough)
        ui->trendChart->setPoints(pts);
}
