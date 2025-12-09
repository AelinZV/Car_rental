#include "Fine.h"
#include "AppState.h"

#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QFrame>
#include <QHBoxLayout>
#include <QtMath>

FinePage::FinePage(AppState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    rebuildCards();
    connect(state, &AppState::rentalsUpdated, this, &FinePage::rebuildCards);
    connect(state, &AppState::carsUpdated, this, &FinePage::rebuildCards);
    connect(state, &AppState::currentDateChanged, this, &FinePage::rebuildCards);
}

void FinePage::setupUi()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    QHBoxLayout *topRow = new QHBoxLayout();
    QLabel *roleLabel = new QLabel("Role: admin");
    roleLabel->setStyleSheet("color:white;font-size:22px;");
    QLabel *idLabel = new QLabel("Id: 1");
    idLabel->setStyleSheet("color:white;font-size:22px;");
    QPushButton *logoutBtn = new QPushButton("LOG OUT");
    logoutBtn->setStyleSheet("background:black;color:white;font-size:20px;border-radius:10px;padding:4px 32px;");
    connect(logoutBtn, &QPushButton::clicked, this, [this]() { emit logoutPressed(); });
    topRow->addWidget(roleLabel);
    topRow->addStretch();
    topRow->addWidget(idLabel);
    topRow->addStretch();
    topRow->addWidget(logoutBtn);
    mainLayout->addLayout(topRow);

    QFrame *line = new QFrame();
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet("background:white;max-height:2px;");
    mainLayout->addWidget(line);

    QHBoxLayout *menuRow = new QHBoxLayout();
    QPushButton *fineBtn = new QPushButton("Fine");
    fineBtn->setEnabled(false);
    fineBtn->setStyleSheet("background:black;color:white;font-size:26px;border-radius:10px;padding:8px 32px;");
    menuRow->addWidget(fineBtn);
    menuRow->addStretch();
    QPushButton *backBtn = new QPushButton("Back");
    backBtn->setStyleSheet("background:#cf2220;color:white;font-size:22px;border-radius:8px;padding:6px 40px;");
    connect(backBtn, &QPushButton::clicked, this, [this]() { emit backPressed(); });
    menuRow->addWidget(backBtn);
    mainLayout->addLayout(menuRow);

    cardsLayout = new QVBoxLayout();
    cardsLayout->setSpacing(18);
    mainLayout->addLayout(cardsLayout);
    mainLayout->addStretch();

    setStyleSheet("background-color:#414141;");
}

void FinePage::clearLayout(QLayout *layout)
{
    QLayoutItem *child;
    while ((child = layout->takeAt(0)) != nullptr) {
        if (child->widget())
            child->widget()->deleteLater();
        delete child;
    }
}

void FinePage::rebuildCards()
{
    clearLayout(cardsLayout);
    if (state->fines.isEmpty()) {
        QLabel *empty = new QLabel("Нет задолженностей по штрафам.");
        empty->setStyleSheet("color:#d0d0d0;font-size:20px;");
        cardsLayout->addWidget(empty);
        return;
    }
    for (const FineRecord &record : state->fines) {
        cardsLayout->addWidget(buildFineCard(record));
    }
}

QWidget *FinePage::buildFineCard(const FineRecord &record)
{
    const CarInfo car = state->cars.value(record.carIndex);
    bool ok = false;
    double basePrice = car.price.toDouble(&ok);
    if (!ok) basePrice = car.price.toInt(&ok);
    if (!ok) basePrice = 0.0;
    // За каждый просроченный день: стоимость аренды + 25% штрафа
    const double costPerOverdueDay = basePrice + (basePrice * 0.25); // basePrice * 1.25
    const double nextPayment = costPerOverdueDay;
    const double totalPenalty = costPerOverdueDay * record.overdueDays;

    auto formatMoney = [](double value) {
        return QString::number(qRound(value));
    };

    QFrame *card = new QFrame();
    card->setStyleSheet("background:#434343;border:2px solid #1e1e1e;border-radius:14px;color:white;font-size:18px;padding:20px;");
    QVBoxLayout *layout = new QVBoxLayout(card);
    auto addLine = [layout](const QString &text) {
        QLabel *lbl = new QLabel(text);
        lbl->setStyleSheet("color:white;font-size:18px;");
        layout->addWidget(lbl);
    };

    addLine(QString("Автомобиль: %1 %2").arg(car.mark, car.model));
    addLine(QString("Клиент: %1").arg(record.clientName));
    addLine(QString("Двигатель: %1").arg(car.engine));
    addLine(QString("Дата начала:  %1").arg(record.startDate.toString("dd.MM.yy")));
    addLine(QString("Дата окончания:  %1").arg(record.endDate.toString("dd.MM.yy")));
    layout->addSpacing(4);
    addLine(QString("Период(день): %1").arg(record.rentalDays));
    addLine(QString("Стоимость(руб): %1").arg(car.price));
    addLine(QString("Просрочено(день): %1").arg(record.overdueDays));
    addLine(QString("Далее оплата(руб): %1").arg(formatMoney(nextPayment)));

    QLabel *total = new QLabel(QString("К оплате: %1").arg(formatMoney(totalPenalty)));
    total->setStyleSheet("color:#cf2220;font-size:22px;font-weight:bold;");
    layout->addWidget(total);
    return card;
}

// -------- Client Fine ----------

ClientFinePage::ClientFinePage(AppState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    refreshInfo();
    connect(state, &AppState::rentalsUpdated, this, &ClientFinePage::refreshInfo);
    connect(state, &AppState::carsUpdated, this, &ClientFinePage::refreshInfo);
    // Подключаемся к сигналу обновления текущей даты для пересчета штрафов
    connect(state, &AppState::currentDateChanged, this, &ClientFinePage::refreshInfo);
}

void ClientFinePage::setupUi()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    QHBoxLayout *topRow = new QHBoxLayout();
    QLabel *roleLabel = new QLabel("Role: client");
    roleLabel->setStyleSheet("color:white;font-size:22px;");
    QLabel *idLabel = new QLabel("Id: 2");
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
    QPushButton *fineBtn = new QPushButton("Fine");
    fineBtn->setStyleSheet("background:black;color:white;font-size:26px;border-radius:10px;padding:8px 32px;");
    menuRow->addWidget(fineBtn);
    menuRow->addStretch();
    QPushButton *backBtn = new QPushButton("Back");
    backBtn->setStyleSheet("background:#cf2220;color:white;font-size:22px;border-radius:8px;padding:6px 40px;");
    connect(backBtn, &QPushButton::clicked, this, [this]{ emit backPressed(); });
    menuRow->addWidget(backBtn);
    mainLayout->addLayout(menuRow);

    QLabel *warning = new QLabel("За несоблюдение сроков аренды автомобиля, дополнительные дни начисляются под 25% !");
    warning->setStyleSheet("color:#cf2220;font-size:22px;font-weight:bold;");
    warning->setWordWrap(true);
    mainLayout->addWidget(warning);

    cardsLayout = new QVBoxLayout();
    cardsLayout->setSpacing(18);
    mainLayout->addLayout(cardsLayout);
    mainLayout->addStretch();
    setStyleSheet("background-color: #414141;");
}

void ClientFinePage::clearLayout(QLayout *layout)
{
    QLayoutItem *child;
    while ((child = layout->takeAt(0)) != nullptr) {
        if (child->widget())
            child->widget()->deleteLater();
        delete child;
    }
}

QWidget *ClientFinePage::buildFineCard(const FineRecord &record)
{
    const CarInfo car = state->cars.value(record.carIndex);
    bool ok = false;
    double basePrice = car.price.toDouble(&ok);
    if (!ok) basePrice = car.price.toInt(&ok);
    if (!ok) basePrice = 0.0;
    // За каждый просроченный день: стоимость аренды + 25% штрафа
    const double costPerOverdueDay = basePrice + (basePrice * 0.25); // basePrice * 1.25
    const double totalPenalty = costPerOverdueDay * record.overdueDays;

    auto formatMoney = [](double value) {
        return QString::number(qRound(value));
    };

    QFrame *card = new QFrame();
    card->setStyleSheet("background:#434343;border:2px solid black;border-radius:12px;color:white;font-size:18px;padding:20px;");
    QVBoxLayout *layout = new QVBoxLayout(card);
    auto addLine = [layout](const QString &text) {
        QLabel *lbl = new QLabel(text);
        lbl->setStyleSheet("color:white;font-size:18px;");
        layout->addWidget(lbl);
    };

    addLine(QString("Автомобиль: %1 %2").arg(car.mark, car.model));
    addLine(QString("Клиент: %1").arg(record.clientName));
    addLine(QString("Дата начала: %1").arg(record.startDate.toString("dd.MM.yy")));
    addLine(QString("Дата окончания: %1").arg(record.endDate.toString("dd.MM.yy")));
    layout->addSpacing(4);
    addLine(QString("Период(день): %1").arg(record.rentalDays));
    addLine(QString("Стоимость(руб): %1").arg(car.price));
    addLine(QString("Просрочено(день): %1").arg(record.overdueDays));

    QLabel *total = new QLabel(QString("К оплате(руб): %1").arg(formatMoney(totalPenalty)));
    total->setStyleSheet("color:#cf2220;font-size:22px;font-weight:bold;");
    layout->addWidget(total);

    // Добавляем кнопку погашения штрафа
    QPushButton *payBtn = new QPushButton("Погасить штраф");
    payBtn->setStyleSheet("background:#25b032;color:white;font-size:18px;border-radius:10px;padding:8px 24px;");
    connect(payBtn, &QPushButton::clicked, this, [this, idx=record.carIndex, name=record.clientName]() {
        state->payFine(idx, name);
    });
    layout->addWidget(payBtn);

    return card;
}

void ClientFinePage::refreshInfo()
{
    clearLayout(cardsLayout);
    const QString clientName = state->currentClientName; // Имя текущего клиента
    
    // Ищем штрафы для этого клиента
    QList<FineRecord> clientFines;
    for (const FineRecord &fine : state->fines) {
        if (fine.clientName == clientName) {
            clientFines.append(fine);
        }
    }
    
    if (clientFines.isEmpty()) {
        QLabel *empty = new QLabel("Штрафы отсутствуют. Соблюдайте сроки аренды, чтобы избежать начислений.");
        empty->setStyleSheet("color:#d0d0d0;font-size:20px;");
        cardsLayout->addWidget(empty);
    } else {
        for (const FineRecord &fine : clientFines) {
            cardsLayout->addWidget(buildFineCard(fine));
        }
    }
}
