#include "Rental.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QLayout>
#include <QDateEdit>
#include "AppState.h"

namespace {

QString cardCss(const QString &bg = "#434343", const QString &border = "#2c92d7")
{
    return QStringLiteral("background:%1;border:2px solid %2;border-radius:12px;"
                          "color:white;font-size:18px;padding:15px;")
        .arg(bg, border);
}

QLabel *placeholder(const QString &text)
{
    QLabel *lbl = new QLabel(text);
    lbl->setStyleSheet("color:#cfcfcf;font-size:16px;");
    return lbl;
}

QWidget *styledHeader(const QString &text, QWidget *parent = nullptr)
{
    QLabel *lbl = new QLabel(text, parent);
    lbl->setStyleSheet("color:white;font-size:20px;margin-top:12px;");
    return lbl;
}

} // namespace

// -------------------- RentalPage (admin) --------------------

RentalPage::RentalPage(AppState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    rebuildLists();
    connect(state, &AppState::rentalsUpdated, this, &RentalPage::rebuildLists);
    connect(state, &AppState::carsUpdated, this, &RentalPage::rebuildLists);
}

void RentalPage::setupUi()
{
    QVBoxLayout *main = new QVBoxLayout(this);

    QHBoxLayout *roleRow = new QHBoxLayout();
    QLabel *roleLabel = new QLabel("Role: admin");
    roleLabel->setStyleSheet("color:white;font-size:22px;");
    QLabel *idLabel = new QLabel("Id: 1");
    idLabel->setStyleSheet("color:white;font-size:22px;");
    QPushButton *logoutBtn = new QPushButton("LOG OUT");
    logoutBtn->setStyleSheet("background:black;color:white;font-size:20px;border-radius:10px;padding:4px 32px;");
    connect(logoutBtn, &QPushButton::clicked, this, [this]() { emit logoutPressed(); });
    roleRow->addWidget(roleLabel);
    roleRow->addStretch();
    roleRow->addWidget(idLabel);
    roleRow->addStretch();
    roleRow->addWidget(logoutBtn);
    main->addLayout(roleRow);

    QFrame *separator = new QFrame();
    separator->setFrameShape(QFrame::HLine);
    separator->setStyleSheet("border:1px solid #5a5a5a;");
    main->addWidget(separator);

    QHBoxLayout *menuRow = new QHBoxLayout();
    QPushButton *title = new QPushButton("Rental");
    title->setEnabled(false);
    title->setStyleSheet("background:black;color:white;font-size:26px;border-radius:10px;padding:8px 32px;");
    menuRow->addWidget(title);
    menuRow->addStretch();
    QPushButton *backBtn = new QPushButton("Back");
    backBtn->setStyleSheet("background:#cf2220;color:white;font-size:22px;border-radius:8px;padding:6px 40px;");
    connect(backBtn, &QPushButton::clicked, this, [this]() { emit backPressed(); });
    menuRow->addWidget(backBtn);
    main->addLayout(menuRow);

    main->addWidget(styledHeader("Заявки в рассмотрении"));
    pendingLayout = new QVBoxLayout();
    main->addLayout(pendingLayout);

    main->addWidget(styledHeader("Активные сделки"));
    activeLayout = new QVBoxLayout();
    main->addLayout(activeLayout);
    main->addStretch();

    setStyleSheet("background-color:#414141;");
}

void RentalPage::clearLayout(QLayout *layout)
{
    QLayoutItem *child;
    while ((child = layout->takeAt(0)) != nullptr) {
        if (child->widget())
            child->widget()->deleteLater();
        delete child;
    }
}

QWidget *RentalPage::createPendingCard(const RentalRequest &req)
{
    const CarInfo &car = state->cars[req.carIndex];
    QFrame *card = new QFrame();
    card->setStyleSheet(cardCss());
    QVBoxLayout *box = new QVBoxLayout(card);

    box->addWidget(new QLabel(QString("Автомобиль: %1 %2").arg(car.mark, car.model)));
    box->addWidget(new QLabel(QString("Клиент: %1").arg(req.clientName)));
    box->addWidget(new QLabel(QString("Двигатель: %1").arg(car.engine)));
    box->addWidget(new QLabel(QString("Период: %1 — %2")
                              .arg(req.startDate.toString("dd.MM.yyyy"),
                                   req.endDate.toString("dd.MM.yyyy"))));
    box->addWidget(new QLabel(QString("Стоимость(руб): %1").arg(car.price)));

    QHBoxLayout *btns = new QHBoxLayout();
    QPushButton *decline = new QPushButton("Отклонить");
    decline->setStyleSheet("background:#cf2220;color:white;font-size:16px;border-radius:10px;padding:6px 28px;");
    QPushButton *approve = new QPushButton("Одобрить");
    approve->setStyleSheet("background:#25b032;color:white;font-size:16px;border-radius:10px;padding:6px 28px;");
    connect(decline, &QPushButton::clicked, this, [this, idx=req.carIndex]() { state->declinePendingRental(idx); });
    connect(approve, &QPushButton::clicked, this, [this, idx=req.carIndex, name=req.clientName]() {
        state->confirmRental(idx, name);
    });
    btns->addWidget(decline);
    btns->addWidget(approve);
    box->addLayout(btns);
    return card;
}

QWidget *RentalPage::createActiveCard(const RentalRequest &req)
{
    const CarInfo &car = state->cars[req.carIndex];
    QFrame *card = new QFrame();
    card->setStyleSheet(cardCss("#434343", "black"));
    QVBoxLayout *box = new QVBoxLayout(card);
    box->addWidget(new QLabel(QString("Автомобиль: %1 %2").arg(car.mark, car.model)));
    box->addWidget(new QLabel(QString("Клиент: %1").arg(req.clientName)));
    box->addWidget(new QLabel(QString("Двигатель: %1").arg(car.engine)));
    box->addWidget(new QLabel(QString("Срок: %1 — %2")
                              .arg(req.startDate.toString("dd.MM.yyyy"),
                                   req.endDate.toString("dd.MM.yyyy"))));
    box->addWidget(new QLabel(QString("Стоимость(руб): %1").arg(car.price)));
    
    // Админ может закрыть аренду в любой день, включая день начала
    QDate today = state->currentDate;
    bool canClose = today >= req.startDate && today <= req.endDate;
    
    if (canClose) {
        QHBoxLayout *closeLayout = new QHBoxLayout();
        QLabel *closeLabel = new QLabel("Закрыть аренду:");
        closeLabel->setStyleSheet("color:white;");
        QDateEdit *closeDateEdit = new QDateEdit(today);
        closeDateEdit->setMinimumDate(req.startDate); // Админ может закрыть в день начала
        closeDateEdit->setMaximumDate(req.endDate);
        closeDateEdit->setCalendarPopup(true);
        closeDateEdit->setDisplayFormat("dd.MM.yyyy");
        closeDateEdit->setStyleSheet("background:#2f2f2f;color:white;border:1px solid #5a5a5a;padding:4px;border-radius:6px;");
        QPushButton *closeBtn = new QPushButton("Закрыть");
        closeBtn->setStyleSheet("background:#cf2220;color:white;font-size:16px;border-radius:10px;padding:6px 20px;");
        // Админ может закрыть любую аренду, не передаем имя клиента
        connect(closeBtn, &QPushButton::clicked, this, [this, idx=req.carIndex, closeDateEdit]() {
            state->closeRentalEarly(idx, closeDateEdit->date(), QString());
        });
        closeLayout->addWidget(closeLabel);
        closeLayout->addWidget(closeDateEdit);
        closeLayout->addWidget(closeBtn);
        box->addLayout(closeLayout);
    }
    
    return card;
}

void RentalPage::rebuildLists()
{
    clearLayout(pendingLayout);
    clearLayout(activeLayout);

    if (state->pendingRentals.isEmpty()) {
        pendingLayout->addWidget(placeholder("Нет заявок на рассмотрении."));
    } else {
        for (const RentalRequest &req : state->pendingRentals)
            pendingLayout->addWidget(createPendingCard(req));
    }

    if (state->activeRentals.isEmpty()) {
        activeLayout->addWidget(placeholder("Активные сделки отсутствуют."));
    } else {
        for (const RentalRequest &req : state->activeRentals)
            activeLayout->addWidget(createActiveCard(req));
    }
}

// -------------------- ClientRentalPage --------------------

ClientRentalPage::ClientRentalPage(AppState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    rebuildLists();
    connect(state, &AppState::rentalsUpdated, this, &ClientRentalPage::rebuildLists);
    connect(state, &AppState::carsUpdated, this, &ClientRentalPage::rebuildLists);
    connect(state, &AppState::currentDateChanged, this, &ClientRentalPage::rebuildLists);
}

void ClientRentalPage::setupUi()
{
    QVBoxLayout *main = new QVBoxLayout(this);

    QHBoxLayout *roleRow = new QHBoxLayout();
    QLabel *roleLabel = new QLabel("Role: client");
    roleLabel->setStyleSheet("color:white;font-size:22px;");
    QLabel *idLabel = new QLabel("Id: 2");
    idLabel->setStyleSheet("color:white;font-size:22px;");
    QPushButton *logoutBtn = new QPushButton("LOG OUT");
    logoutBtn->setStyleSheet("background:black;color:white;font-size:20px;border-radius:10px;padding:4px 32px;");
    connect(logoutBtn, &QPushButton::clicked, this, [this]() { emit logoutPressed(); });
    roleRow->addWidget(roleLabel);
    roleRow->addStretch();
    roleRow->addWidget(idLabel);
    roleRow->addStretch();
    roleRow->addWidget(logoutBtn);
    main->addLayout(roleRow);

    QFrame *separator = new QFrame();
    separator->setFrameShape(QFrame::HLine);
    separator->setStyleSheet("border:1px solid #5a5a5a;");
    main->addWidget(separator);

    QHBoxLayout *menuRow = new QHBoxLayout();
    QPushButton *title = new QPushButton("Rental");
    title->setEnabled(false);
    title->setStyleSheet("background:black;color:white;font-size:26px;border-radius:10px;padding:8px 32px;");
    menuRow->addWidget(title);
    menuRow->addStretch();
    QPushButton *backBtn = new QPushButton("Back");
    backBtn->setStyleSheet("background:#cf2220;color:white;font-size:22px;border-radius:8px;padding:6px 40px;");
    connect(backBtn, &QPushButton::clicked, this, [this]() { emit backPressed(); });
    menuRow->addWidget(backBtn);
    main->addLayout(menuRow);

    main->addWidget(styledHeader("Черновики (выберите даты)"));
    draftLayout = new QVBoxLayout();
    main->addLayout(draftLayout);

    main->addWidget(styledHeader("Заявки на рассмотрении"));
    pendingLayout = new QVBoxLayout();
    main->addLayout(pendingLayout);

    main->addWidget(styledHeader("Ваши активные аренды"));
    activeLayout = new QVBoxLayout();
    main->addLayout(activeLayout);
    main->addStretch();

    setStyleSheet("background-color:#414141;");
}

void ClientRentalPage::clearLayout(QLayout *layout)
{
    QLayoutItem *child;
    while ((child = layout->takeAt(0)) != nullptr) {
        if (child->widget())
            child->widget()->deleteLater();
        delete child;
    }
}

QWidget *ClientRentalPage::createDraftCard(const RentalRequest &req)
{
    const CarInfo &car = state->cars[req.carIndex];
    QFrame *card = new QFrame();
    card->setStyleSheet(cardCss());
    QVBoxLayout *box = new QVBoxLayout(card);

    box->addWidget(new QLabel(QString("Автомобиль: %1 %2").arg(car.mark, car.model)));
    box->addWidget(new QLabel(QString("Двигатель: %1").arg(car.engine)));
    box->addWidget(new QLabel(QString("Цена (день): %1").arg(car.price)));

    QHBoxLayout *dates = new QHBoxLayout();
    QLabel *startLbl = new QLabel("Дата начала:");
    startLbl->setStyleSheet("color:white;");
    QLabel *endLbl = new QLabel("Дата окончания:");
    endLbl->setStyleSheet("color:white;");
    QDateEdit *startEdit = new QDateEdit(req.startDate);
    QDateEdit *endEdit = new QDateEdit(req.endDate);
    auto editStyle = QStringLiteral("background:#2f2f2f;color:white;border:1px solid #5a5a5a;padding:4px;border-radius:6px;");
    startEdit->setDisplayFormat("dd.MM.yyyy");
    startEdit->setCalendarPopup(true);
    startEdit->setStyleSheet(editStyle);
    endEdit->setDisplayFormat("dd.MM.yyyy");
    endEdit->setCalendarPopup(true);
    endEdit->setStyleSheet(editStyle);

    dates->addWidget(startLbl);
    dates->addWidget(startEdit);
    dates->addSpacing(16);
    dates->addWidget(endLbl);
    dates->addWidget(endEdit);
    box->addLayout(dates);

    auto syncDates = [this, idx=req.carIndex, startEdit, endEdit]() {
        if (startEdit->date() <= endEdit->date())
            state->updateDraftRentalDates(idx, startEdit->date(), endEdit->date());
    };
    connect(startEdit, &QDateEdit::dateChanged, this, [syncDates](const QDate &) { syncDates(); });
    connect(endEdit, &QDateEdit::dateChanged, this, [syncDates](const QDate &) { syncDates(); });

    QHBoxLayout *btns = new QHBoxLayout();
    QPushButton *cancel = new QPushButton("Отмена");
    cancel->setStyleSheet("background:#cf2220;color:white;font-size:16px;border-radius:10px;padding:6px 28px;");
    QPushButton *confirm = new QPushButton("Согласен");
    confirm->setStyleSheet("background:#25b032;color:white;font-size:16px;border-radius:10px;padding:6px 28px;");
    connect(cancel, &QPushButton::clicked, this, [this, idx=req.carIndex, name=state->currentClientName]() { 
        state->removeDraftRental(idx, name); 
    });
    connect(confirm, &QPushButton::clicked, this, [this, idx=req.carIndex]() { state->submitDraftRental(idx); });
    btns->addWidget(cancel);
    btns->addWidget(confirm);
    box->addLayout(btns);
    return card;
}

QWidget *ClientRentalPage::createPendingCard(const RentalRequest &req)
{
    const CarInfo &car = state->cars[req.carIndex];
    QFrame *card = new QFrame();
    card->setStyleSheet(cardCss("#434343", "#2c92d7"));
    QVBoxLayout *box = new QVBoxLayout(card);
    box->addWidget(new QLabel(QString("Автомобиль: %1 %2").arg(car.mark, car.model)));
    box->addWidget(new QLabel(QString("Период: %1 — %2")
                              .arg(req.startDate.toString("dd.MM.yyyy"),
                                   req.endDate.toString("dd.MM.yyyy"))));
    QPushButton *cancel = new QPushButton("Отменить заявку");
    cancel->setStyleSheet("background:#cf2220;color:white;font-size:16px;border-radius:10px;padding:6px 32px;");
    connect(cancel, &QPushButton::clicked, this, [this, idx=req.carIndex, name=state->currentClientName]() { 
        state->cancelPendingRental(idx, name); 
    });
    box->addWidget(cancel);
    return card;
}

QWidget *ClientRentalPage::createActiveCard(const RentalRequest &req)
{
    const CarInfo &car = state->cars[req.carIndex];
    QFrame *card = new QFrame();
    card->setStyleSheet(cardCss("#434343", "black"));
    QVBoxLayout *box = new QVBoxLayout(card);
    box->addWidget(new QLabel(QString("Автомобиль: %1 %2").arg(car.mark, car.model)));
    box->addWidget(new QLabel(QString("Срок: %1 — %2")
                              .arg(req.startDate.toString("dd.MM.yyyy"),
                                   req.endDate.toString("dd.MM.yyyy"))));
    box->addWidget(new QLabel(QString("Стоимость(руб): %1").arg(car.price)));
    box->addWidget(new QLabel("Статус: Занят"));
    
    // Добавляем возможность закрыть аренду раньше срока
    // Клиент может закрыть начиная со следующего дня после заключения сделки (startDate)
    QDate today = state->currentDate;
    // Можно закрыть начиная со следующего дня после startDate и до endDate включительно
    bool canCloseEarly = today >= req.startDate.addDays(1) && today <= req.endDate;
    
    if (canCloseEarly) {
        QHBoxLayout *closeLayout = new QHBoxLayout();
        QLabel *closeLabel = new QLabel("Закрыть аренду:");
        closeLabel->setStyleSheet("color:white;");
        QDateEdit *closeDateEdit = new QDateEdit(today);
        closeDateEdit->setMinimumDate(req.startDate.addDays(1)); // Нельзя закрыть в день начала
        closeDateEdit->setMaximumDate(req.endDate);
        closeDateEdit->setCalendarPopup(true);
        closeDateEdit->setDisplayFormat("dd.MM.yyyy");
        closeDateEdit->setStyleSheet("background:#2f2f2f;color:white;border:1px solid #5a5a5a;padding:4px;border-radius:6px;");
        QPushButton *closeBtn = new QPushButton("Закрыть");
        closeBtn->setStyleSheet("background:#25b032;color:white;font-size:16px;border-radius:10px;padding:6px 20px;");
        // Клиент может закрыть только свою аренду
        connect(closeBtn, &QPushButton::clicked, this, [this, idx=req.carIndex, closeDateEdit, name=state->currentClientName]() {
            state->closeRentalEarly(idx, closeDateEdit->date(), name);
        });
        closeLayout->addWidget(closeLabel);
        closeLayout->addWidget(closeDateEdit);
        closeLayout->addWidget(closeBtn);
        box->addLayout(closeLayout);
    }
    
    return card;
}

void ClientRentalPage::rebuildLists()
{
    clearLayout(draftLayout);
    clearLayout(pendingLayout);
    clearLayout(activeLayout);

    const QString clientName = state->currentClientName;
    
    // Фильтруем черновики по текущему клиенту
    QList<RentalRequest> clientDrafts;
    for (const RentalRequest &req : state->draftRentals) {
        QString rentalClientName = req.clientName.isEmpty() ? clientName : req.clientName;
        if (rentalClientName == clientName) {
            clientDrafts.append(req);
        }
    }
    
    if (clientDrafts.isEmpty())
        draftLayout->addWidget(placeholder("Черновиков нет. Выберите автомобиль на вкладке Cars."));
    else
        for (const RentalRequest &req : clientDrafts)
            draftLayout->addWidget(createDraftCard(req));

    // Фильтруем заявки на рассмотрении по текущему клиенту
    QList<RentalRequest> clientPending;
    for (const RentalRequest &req : state->pendingRentals) {
        QString rentalClientName = req.clientName.isEmpty() ? clientName : req.clientName;
        if (rentalClientName == clientName) {
            clientPending.append(req);
        }
    }
    
    if (clientPending.isEmpty())
        pendingLayout->addWidget(placeholder("Нет заявок на рассмотрении."));
    else
        for (const RentalRequest &req : clientPending)
            pendingLayout->addWidget(createPendingCard(req));

    // Фильтруем активные аренды по текущему клиенту
    QList<RentalRequest> clientActive;
    for (const RentalRequest &req : state->activeRentals) {
        QString rentalClientName = req.clientName.isEmpty() ? clientName : req.clientName;
        if (rentalClientName == clientName) {
            clientActive.append(req);
        }
    }
    
    if (clientActive.isEmpty())
        activeLayout->addWidget(placeholder("Активные аренды отсутствуют."));
    else
        for (const RentalRequest &req : clientActive)
            activeLayout->addWidget(createActiveCard(req));
}

