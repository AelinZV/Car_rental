#include "Cars.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QMenu>
#include <QInputDialog>
#include <QMessageBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QSet>
#include <QFrame>
#include <QScrollArea>
#include <QEvent>
#include <QFont>
#include <QVariant>
#include <QComboBox>
#include <QStringList>
#include <QTableWidget>
#include <QHeaderView>
#include <algorithm>
#include "AppState.h"


CarsPage::CarsPage(AppState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    activeRowIdx = -1;
    setupUi();
    populateTable();
    connect(state, &AppState::carsUpdated, this, [this]{ populateTable(); });
}

void CarsPage::setupUi() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    QHBoxLayout *topRow = new QHBoxLayout();
    QLabel *roleLabel = new QLabel("Role: admin");
    roleLabel->setStyleSheet("color:white;font-size:22px;");
    QLabel *idLabel = new QLabel("Id: 1");
    idLabel->setStyleSheet("color:white;font-size:22px;");
    QPushButton *logoutBtn = new QPushButton("LOG OUT");
    logoutBtn->setStyleSheet("background:black;color:white;font-size:20px;border-radius:10px;padding:4px 32px;");
    connect(logoutBtn, &QPushButton::clicked, this, [this]{ emit logoutPressed(); });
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
    QPushButton *carsBtn = new QPushButton("Cars");
    carsBtn->setStyleSheet("background:black;color:white;font-size:26px;border-radius:10px;padding:8px 32px;");
    menuRow->addWidget(carsBtn);
    menuRow->addStretch();
    QPushButton *backBtn = new QPushButton("Back");
    backBtn->setStyleSheet("background:#cf2220;color:white;font-size:22px;border-radius:8px;padding:6px 40px;");
    connect(backBtn, &QPushButton::clicked, this, [this]{ emit backPressed(); });
    menuRow->addWidget(backBtn);
    mainLayout->addLayout(menuRow);
    // ----- Крупные фильтр-плашки сверху -----
    QHBoxLayout *filtersLayout = new QHBoxLayout();
    QString buttonStyle = "background:black;color:white;font-size:22px;font-weight:bold;border-radius:12px;padding:16px 25px;min-width:190px;min-height:40px;";
    QPushButton *filterMark = new QPushButton("Марка");
    filterMark->setStyleSheet(buttonStyle);
    QPushButton *filterEngine = new QPushButton("Двигатель"); filterEngine->setStyleSheet(buttonStyle);
    QString modelBigStyle = "background:black;color:white;font-size:28px;font-weight:bold;border-radius:18px;padding:20px 48px;min-width:270px;min-height:56px;";
    QPushButton *filterModel = new QPushButton("Модель"); filterModel->setStyleSheet(modelBigStyle);
    QPushButton *filterPrice = new QPushButton("Цена(день)"); filterPrice->setStyleSheet(buttonStyle);
    QPushButton *filterStatus = new QPushButton("Статус"); filterStatus->setStyleSheet(buttonStyle);
    filtersLayout->addWidget(filterMark); filtersLayout->addWidget(filterEngine); filtersLayout->addWidget(filterModel); filtersLayout->addWidget(filterPrice); filtersLayout->addWidget(filterStatus);
    mainLayout->addLayout(filtersLayout);
    // ---- Секция "таблицы" (ленточные плашки всей ширины) ----
    scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    QWidget *container = new QWidget(scrollArea);
    itemsLayout = new QVBoxLayout(container);
    itemsLayout->setSpacing(7);
    container->setLayout(itemsLayout);
    scrollArea->setWidget(container);
    scrollArea->setStyleSheet("background: transparent;border:none;margin:0;padding:0;");
    mainLayout->addWidget(scrollArea,1);
    // Кнопки действия снизу
    QHBoxLayout *btnRow = new QHBoxLayout();
    addBtn = new QPushButton("Добавить");
    addBtn->setStyleSheet("background:#25b032;color:white;font-size:18px;border-radius:12px;padding:8px 26px;");
    connect(addBtn, &QPushButton::clicked, this, &CarsPage::onAddCar);
    delBtn = new QPushButton("Удалить");
    delBtn->setStyleSheet("background:#cf2220;color:white;font-size:18px;border-radius:12px;padding:8px 26px;");
    connect(delBtn, &QPushButton::clicked, this, &CarsPage::onDeleteCar);
    editBtn = new QPushButton("Редактировать");
    editBtn->setStyleSheet("background:#ffe066;color:black;font-size:18px;border-radius:12px;padding:8px 26px;");
    connect(editBtn, &QPushButton::clicked, this, &CarsPage::onEditCar);
    btnRow->addWidget(addBtn);
    btnRow->addWidget(delBtn);
    btnRow->addWidget(editBtn);
    mainLayout->addLayout(btnRow);
    setStyleSheet("background-color: #414141;");
    // --- фильтрация ---
    connect(filterMark, &QPushButton::clicked, [this,filterMark](){
        QMenu menu;
        menu.addAction("Все", [this](){ filterCarsByCol(-1,""); });
        QSet<QString> marks;
        for (const CarInfo &cr : state->cars) marks.insert(cr.mark);
        for (const QString &mark : marks) menu.addAction(mark, [this, mark](){ filterCarsByCol(0, mark); });
        menu.exec(filterMark->mapToGlobal(QPoint(0,filterMark->height())));
    });
    connect(filterEngine, &QPushButton::clicked, [this,filterEngine](){
        QMenu menu;
        menu.addAction("Все", [this](){ filterCarsByCol(-1,""); });
        QSet<QString> engines;
        for (const CarInfo &cr : state->cars) engines.insert(cr.engine);
        for (const QString &eng : engines) menu.addAction(eng, [this, eng](){ filterCarsByCol(1, eng); });
        menu.exec(filterEngine->mapToGlobal(QPoint(0,filterEngine->height())));
    });
    connect(filterModel, &QPushButton::clicked, [this,filterModel](){
        QMenu menu;
        menu.addAction("Все", [this](){ filterCarsByCol(-1,""); });
        QSet<QString> models;
        for (const CarInfo &cr : state->cars) models.insert(cr.model);
        for (const QString &m : models) menu.addAction(m, [this, m](){ filterCarsByCol(2, m); });
        menu.exec(filterModel->mapToGlobal(QPoint(0,filterModel->height())));
    });
    connect(filterPrice, &QPushButton::clicked, [this](){ sortCarsByPrice(); });
    connect(filterStatus, &QPushButton::clicked, [this,filterStatus](){
        QMenu menu;
        menu.addAction("Все", [this](){ filterCarsByCol(-1,""); });
        QSet<QString> sts;
        for (const CarInfo &cr : state->cars) sts.insert(cr.status);
        for (const QString &st : sts) menu.addAction(st, [this, st](){ filterCarsByCol(4, st); });
        menu.exec(filterStatus->mapToGlobal(QPoint(0,filterStatus->height())));
    });
}


void CarsPage::highlightRow(int idx) {
    for (int i = 0; i < itemFrames.size(); ++i) {
        QString baseStyle = itemFrames[i]->property("rowBaseStyle").toString();
        if (i == idx)
            itemFrames[i]->setStyleSheet(baseStyle + ";border:4px solid #2c92d7;background:#222;");
        else
            itemFrames[i]->setStyleSheet(baseStyle);
    }
    activeRowIdx = idx;
}

void CarsPage::populateTable(const QList<CarInfo> &rows) {
    QLayoutItem *child;
    while ((child = itemsLayout->takeAt(0))) {
        if (child->widget()) child->widget()->deleteLater();
        delete child;
    }
    itemFrames.clear();
    QString style = "background:black;color:white;font-size:22px;font-weight:bold;border-radius:12px;padding:16px 25px;min-height:50px;margin-bottom:2px;font-family:'Segoe UI';";
    for (int i = 0; i < rows.size(); ++i) {
        QFrame *row = new QFrame;
        row->setStyleSheet(style);
        row->setProperty("rowBaseStyle", style);
        QHBoxLayout *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0,0,0,0);
        rowLayout->setSpacing(0);
        auto makeLab = [](const QString& txt, QColor col = {}){
            QLabel *l = new QLabel(txt);
            l->setAlignment(Qt::AlignCenter);
            l->setMinimumWidth(190);
            l->setFont(QFont("Segoe UI",22,QFont::Bold));
            if (!col.isValid()) {
                l->setStyleSheet("color:white;font-family:'Segoe UI';");
            } else {
                l->setStyleSheet(QString("color:%1;font-family:'Segoe UI';").arg(col.name()));
            }
            return l;
        };
        rowLayout->addWidget(makeLab(rows[i].mark));
        rowLayout->addWidget(makeLab(rows[i].engine));
        rowLayout->addWidget(makeLab(rows[i].model));
        rowLayout->addWidget(makeLab(rows[i].price));
        // Цвет статуса: \"занят\" – красный, \"свободен\"/\"доступен\" – зелёный
        QString statusLower = rows[i].status.toLower();
        QColor statC;
        if (statusLower == QStringLiteral("занят")) {
            statC = QColor("#cf2220");
        } else if (statusLower == QStringLiteral("свободен") ||
                   statusLower == QStringLiteral("доступен")) {
            statC = QColor("#25b032");
        } else {
            statC = QColor("white");
        }
        rowLayout->addWidget(makeLab(rows[i].status, statC));
        row->setLayout(rowLayout);
        itemFrames.append(row);
        itemsLayout->addWidget(row);
        row->installEventFilter(this);
        row->setProperty("rowIndex", QVariant(i));
    }
    itemsLayout->addStretch();
    activeRowIdx = -1;
}

void CarsPage::populateTable() {
    populateTable(state->cars);
}

void CarsPage::filterCarsByCol(int col, const QString &value) {
    if (col == -1) {
        populateTable();
        return;
    }
    QList<CarInfo> filtered;
    for (const CarInfo &c : state->cars) {
        if ((col == 0 && c.mark == value) ||
            (col == 1 && c.engine == value) ||
            (col == 2 && c.model == value) ||
            (col == 4 && c.status == value))
            filtered.append(c);
    }
    populateTable(filtered);
}
void CarsPage::sortCarsByPrice() {
    QList<CarInfo> sorted = state->cars;
    std::sort(sorted.begin(), sorted.end(), [](const CarInfo &a, const CarInfo &b){ return a.price.toInt() < b.price.toInt(); });
    populateTable(sorted);
}

bool CarsPage::eventFilter(QObject *watched, QEvent *ev) {
    if(ev->type()==QEvent::MouseButtonPress) {
        for (int i = 0; i < itemFrames.size(); ++i) {
            if (watched == itemFrames[i])
                highlightRow(i);
        }
    }
    return QWidget::eventFilter(watched, ev);
}

void CarsPage::onAddCar() {
    QDialog dlg(this);
    dlg.setWindowTitle("Добавить автомобиль");
    QFormLayout form(&dlg);
    QLineEdit *eMark = new QLineEdit(&dlg);
    QLineEdit *eModel = new QLineEdit(&dlg);
    QLineEdit *ePrice = new QLineEdit(&dlg);
    QComboBox *eEngine = new QComboBox(&dlg);
    eEngine->addItems(QStringList() << "Двс" << "Электро");
    QComboBox *eStatus = new QComboBox(&dlg);
    eStatus->addItems(QStringList() << "Свободен" << "Занят");
    form.addRow("Марка:", eMark);
    form.addRow("Двигатель:", eEngine);
    form.addRow("Модель:", eModel);
    form.addRow("Цена:", ePrice);
    form.addRow("Статус:", eStatus);
    auto btnBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addWidget(btnBox);
    QObject::connect(btnBox, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(btnBox, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    if (dlg.exec() == QDialog::Accepted) {
        CarInfo newCar = {eMark->text(),
                          eEngine->currentText(),
                          eModel->text(),
                          ePrice->text(),
                          eStatus->currentText()};
        state->cars.append(newCar);
        populateTable();
        state->emitCarsUpdated();
    }
}

void CarsPage::onDeleteCar() {
    if (activeRowIdx < 0 || activeRowIdx >= state->cars.size()) { QMessageBox::warning(this, "Нет выбора", "Выберите строку для удаления"); return; }
    state->cars.removeAt(activeRowIdx);
    populateTable();
    state->emitCarsUpdated();
}

void CarsPage::onEditCar() {
    if (activeRowIdx < 0 || activeRowIdx >= state->cars.size()) { QMessageBox::warning(this, "Нет выбора", "Выберите строку для редактирования"); return; }
    CarInfo &car = state->cars[activeRowIdx];
    QDialog dlg(this); dlg.setWindowTitle("Редактировать автомобиль"); QFormLayout form(&dlg);
    QLineEdit *eMark = new QLineEdit(car.mark,&dlg);
    QLineEdit *eModel = new QLineEdit(car.model,&dlg);
    QLineEdit *ePrice = new QLineEdit(car.price,&dlg);
    QComboBox *eEngine = new QComboBox(&dlg);
    eEngine->addItems(QStringList() << "Двс" << "Электро");
    int engIdx = eEngine->findText(car.engine);
    if (engIdx >= 0) eEngine->setCurrentIndex(engIdx);
    QComboBox *eStatus = new QComboBox(&dlg);
    eStatus->addItems(QStringList() << "Свободен" << "Занят");
    int stIdx = eStatus->findText(car.status);
    if (stIdx >= 0) eStatus->setCurrentIndex(stIdx);
    form.addRow("Марка:", eMark);
    form.addRow("Двигатель:", eEngine);
    form.addRow("Модель:", eModel);
    form.addRow("Цена:", ePrice);
    form.addRow("Статус:", eStatus);
    auto btnBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addWidget(btnBox); QObject::connect(btnBox, &QDialogButtonBox::accepted, &dlg, &QDialog::accept); QObject::connect(btnBox, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    if (dlg.exec() == QDialog::Accepted) {
        car.mark = eMark->text();
        car.engine = eEngine->currentText();
        car.model = eModel->text();
        car.price = ePrice->text();
        car.status = eStatus->currentText();
        populateTable();
        state->emitCarsUpdated();
    }
}

// ---------------- ClientCarsPage ----------------

ClientCarsPage::ClientCarsPage(AppState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    refresh();
    connect(state, &AppState::carsUpdated, this, &ClientCarsPage::refresh);
    connect(state, &AppState::rentalsUpdated, this, &ClientCarsPage::refresh);
}

void ClientCarsPage::setupUi()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    QHBoxLayout *roleRow = new QHBoxLayout();
    QLabel *roleLabel = new QLabel("Role: client");
    roleLabel->setStyleSheet("color:white;font-size:22px;");
    QLabel *idLabel = new QLabel("Id: 2");
    idLabel->setStyleSheet("color:white;font-size:22px;");
    QPushButton *logoutBtn = new QPushButton("LOG OUT");
    logoutBtn->setStyleSheet("background:black;color:white;font-size:20px;border-radius:10px;padding:4px 32px;");
    connect(logoutBtn, &QPushButton::clicked, this, [this]{ emit logoutPressed(); });
    roleRow->addWidget(roleLabel);
    roleRow->addStretch();
    roleRow->addWidget(idLabel);
    roleRow->addStretch();
    roleRow->addWidget(logoutBtn);
    mainLayout->addLayout(roleRow);
    QFrame *line = new QFrame();
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet("background:white;max-height:2px;");
    mainLayout->addWidget(line);
    QHBoxLayout *menuRow = new QHBoxLayout();
    QPushButton *titleBtn = new QPushButton("Cars");
    titleBtn->setStyleSheet("background:black;color:white;font-size:26px;border-radius:10px;padding:8px 32px;");
    menuRow->addWidget(titleBtn);
    menuRow->addStretch();
    QPushButton *backBtn = new QPushButton("Back");
    backBtn->setStyleSheet("background:#cf2220;color:white;font-size:22px;border-radius:8px;padding:6px 40px;");
    connect(backBtn, &QPushButton::clicked, this, [this]{ emit backPressed(); });
    menuRow->addWidget(backBtn);
    mainLayout->addLayout(menuRow);

    table = new QTableWidget(this);
    table->setColumnCount(6);
    QStringList headers = {"Марка", "Двигатель", "Модель", "Цена(день)", "Статус", "Действие"};
    table->setHorizontalHeaderLabels(headers);
    table->horizontalHeader()->setStyleSheet("background:black;color:white;font-size:18px;");
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setStyleSheet("background:#2b2b2b;color:white;font-size:18px;");
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->verticalHeader()->setVisible(false);
    mainLayout->addWidget(table);
    setStyleSheet("background-color: #414141;");
}

void ClientCarsPage::refresh()
{
    table->setRowCount(state->cars.size());
    for (int i = 0; i < state->cars.size(); ++i) {
        const auto &car = state->cars[i];
        auto makeItem = [](const QString &text, const QColor &color = QColor()) {
            auto *item = new QTableWidgetItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            if (color.isValid())
                item->setForeground(color);
            return item;
        };
        table->setItem(i, 0, makeItem(car.mark));
        table->setItem(i, 1, makeItem(car.engine));
        table->setItem(i, 2, makeItem(car.model));
        table->setItem(i, 3, makeItem(car.price));
        QColor statusColor;
        QString statusLower = car.status.trimmed().toLower();
        if (statusLower == "занят")
            statusColor = QColor("#cf2220");
        else if (statusLower == "свободен" || statusLower == "доступен")
            statusColor = QColor("#25b032");
        else if (statusLower == "на рассмотрении")
            statusColor = QColor("#f2b632");
        table->setItem(i, 4, makeItem(car.status, statusColor));

        QPushButton *rentBtn = new QPushButton("Арендовать");
        bool canRent = state->isCarFree(i) && !state->isCarPending(i) && !state->isCarDraft(i);
        if (!canRent) {
            rentBtn->setEnabled(false);
            if (!state->isCarFree(i))
                rentBtn->setText("Занято");
            else if (statusLower == "на рассмотрении")
                rentBtn->setText("На рассмотрении");
            else if (state->isCarDraft(i))
                rentBtn->setText("Выбрано");
            else
                rentBtn->setText("В ожидании");
        }
        rentBtn->setStyleSheet("background:#d0d0d0;color:black;font-size:16px;border-radius:8px;padding:4px 16px;");
        connect(rentBtn, &QPushButton::clicked, this, [this, i]{ rentCar(i); });
        table->setCellWidget(i, 5, rentBtn);
    }
}

void ClientCarsPage::rentCar(int carIndex)
{
    state->addDraftRental(carIndex, state->currentClientName);
}
