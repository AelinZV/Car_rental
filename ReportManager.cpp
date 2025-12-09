#include "ReportManager.h"
#include "AppState.h"

#include <QVBoxLayout>
#include <QPushButton>
#include <QHBoxLayout>
#include <QDateEdit>
#include <QLabel>
#include <QtMath>

ReportManagerPage::ReportManagerPage(AppState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    updateMetrics();
    connect(state, &AppState::rentalsUpdated, this, &ReportManagerPage::updateMetrics);
    connect(state, &AppState::carsUpdated, this, &ReportManagerPage::updateMetrics);
}

void ReportManagerPage::setupUi() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    QHBoxLayout *topRow = new QHBoxLayout();
    QLabel *roleLabel = new QLabel("Role: admin");
    roleLabel->setStyleSheet("color:white;font-size:22px;");
    QLabel *idLabel = new QLabel("Id: 1");
    idLabel->setStyleSheet("color:white;font-size:22px;");
    QPushButton *logoutBtn = new QPushButton("LOG OUT");
    logoutBtn->setStyleSheet("background:black;color:white;font-size:20px;border-radius:10px;padding:4px 32px;");
    connect(logoutBtn, &QPushButton::clicked, this, [this]{ emit logoutPressed(); });
    topRow->addWidget(roleLabel); topRow->addStretch(); topRow->addWidget(idLabel); topRow->addStretch(); topRow->addWidget(logoutBtn);
    mainLayout->addLayout(topRow);
    QFrame *line = new QFrame();
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet("background:white;max-height:2px;");
    mainLayout->addWidget(line);
    QHBoxLayout *menuRow = new QHBoxLayout();
    QPushButton *rmBtn = new QPushButton("ReportManager");
    rmBtn->setEnabled(false);
    rmBtn->setStyleSheet("background:black;color:white;font-size:26px;border-radius:10px;padding:8px 32px;");
    menuRow->addWidget(rmBtn);
    menuRow->addStretch();
    QPushButton *backBtn = new QPushButton("Back");
    backBtn->setStyleSheet("background:#cf2220;color:white;font-size:22px;border-radius:8px;padding:6px 40px;");
    connect(backBtn, &QPushButton::clicked, this, [this]{ emit backPressed(); });
    menuRow->addWidget(backBtn);
    mainLayout->addLayout(menuRow);
    QHBoxLayout *filters = new QHBoxLayout();
    auto createDateEdit = []() {
        QDateEdit *edit = new QDateEdit();
        edit->setCalendarPopup(true);
        edit->setDisplayFormat("dd.MM.yyyy");
        edit->setStyleSheet("background:black;color:white;font-size:18px;border-radius:8px;padding:6px 18px;");
        return edit;
    };
    startEdit = createDateEdit();
    endEdit = createDateEdit();
    // Инициализируем с текущей датой из state
    startEdit->setDate(state->currentDate.addDays(-7));
    endEdit->setDate(state->currentDate);
    filters->addWidget(startEdit);
    filters->addWidget(endEdit);
    filters->addStretch();
    mainLayout->addLayout(filters);

    connect(startEdit, &QDateEdit::dateChanged, this, &ReportManagerPage::updateMetrics);
    connect(endEdit, &QDateEdit::dateChanged, this, &ReportManagerPage::updateMetrics);
    
    // При изменении текущей даты обновляем конечную дату периода
    connect(state, &AppState::currentDateChanged, this, [this]() {
        endEdit->setDate(state->currentDate);
        updateMetrics();
    });

    mainLayout->addSpacing(12);
    incomeLabel = new QLabel("Общий доход(руб): ...");
    countLabel = new QLabel("Количество аренд: ...");
    loadLabel = new QLabel("Загруженность(%): ...");
    finesLabel = new QLabel("Штрафы(руб): ...");
    auto styleStats = [](QLabel *lbl) {
        lbl->setStyleSheet("color:white;font-size:22px;");
    };
    styleStats(incomeLabel);
    styleStats(countLabel);
    styleStats(loadLabel);
    styleStats(finesLabel);
    mainLayout->addWidget(incomeLabel);
    mainLayout->addWidget(countLabel);
    mainLayout->addWidget(loadLabel);
    mainLayout->addWidget(finesLabel);
    mainLayout->addStretch();
    setStyleSheet("background-color: #414141;");
}

double ReportManagerPage::parsePrice(const QString &price) const
{
    bool ok = false;
    double value = price.toDouble(&ok);
    if (!ok)
        value = price.toInt(&ok);
    if (!ok)
        value = 0.0;
    return value;
}

void ReportManagerPage::updateMetrics()
{
    if (!state)
        return;

    QDate start = startEdit->date();
    QDate end = endEdit->date();
    if (start > end)
        std::swap(start, end);

    const int periodDays = qMax(1, start.daysTo(end));
    const int totalFleetDays = qMax(1, state->cars.size() * periodDays);

    double totalIncome = 0.0;
    int rentalsCount = 0;
    int rentalDaysAccum = 0;

    auto considerList = [&](const QList<RentalRequest> &list) {
        for (const RentalRequest &req : list) {
            if (req.startDate.isNull() || req.endDate.isNull())
                continue;
            if (req.endDate < start || req.startDate > end)
                continue;
            int rentalDays = qMax(1, req.startDate.daysTo(req.endDate));
            rentalDaysAccum += rentalDays;
            rentalsCount++;
            if (req.carIndex >= 0 && req.carIndex < state->cars.size()) {
                const CarInfo &car = state->cars[req.carIndex];
                totalIncome += parsePrice(car.price) * rentalDays;
            }
        }
    };

    considerList(state->pendingRentals);
    considerList(state->activeRentals);
    considerList(state->completedRentals); // Учитываем завершенные аренды (включая закрытые раньше срока)

    // Подсчитываем оплаченные штрафы в выбранном периоде
    // За каждый просроченный день: стоимость аренды + 25% штрафа
    double totalFinesIncome = 0.0;
    for (const FineRecord &fine : state->paidFines) {
        // Проверяем, попадает ли дата окончания аренды в выбранный период
        if (fine.endDate.isValid() && fine.endDate >= start && fine.endDate <= end) {
            if (fine.carIndex >= 0 && fine.carIndex < state->cars.size()) {
                const CarInfo &car = state->cars[fine.carIndex];
                bool ok = false;
                double basePrice = car.price.toDouble(&ok);
                if (!ok) basePrice = car.price.toInt(&ok);
                if (!ok) basePrice = 0.0;
                // За каждый просроченный день: стоимость аренды + 25% штрафа
                const double costPerOverdueDay = basePrice + (basePrice * 0.25); // basePrice * 1.25
                const double fineAmount = costPerOverdueDay * fine.overdueDays;
                totalFinesIncome += fineAmount;
            }
        }
    }

    // Общий доход включает доход от аренд и оплаченные штрафы
    double totalRevenue = totalIncome + totalFinesIncome;

    double utilization = (totalFleetDays > 0)
            ? (static_cast<double>(rentalDaysAccum) / totalFleetDays) * 100.0
            : 0.0;

    incomeLabel->setText(QString("Общий доход(руб): %1").arg(static_cast<long long>(qRound(totalRevenue))));
    countLabel->setText(QString("Количество аренд: %1").arg(rentalsCount));
    loadLabel->setText(QString("Загруженность(%): %1").arg(QString::number(utilization, 'f', 1)));
    finesLabel->setText(QString("Штрафы(руб): %1").arg(static_cast<long long>(qRound(totalFinesIncome))));
}
