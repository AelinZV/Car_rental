#ifndef CARSPAGE_H
#define CARSPAGE_H

#include <QWidget>
#include "AppState.h"
#include <QVector>
#include <QFrame>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QEvent>
#include <QTableWidget>

class QPushButton;
class AppState;

class CarsPage : public QWidget
{
    Q_OBJECT
public:
    explicit CarsPage(AppState *state, QWidget *parent = nullptr);
    void filterCarsByCol(int col, const QString &value);
    void sortCarsByPrice();

private slots:
    void onAddCar();
    void onEditCar();
    void onDeleteCar();

private:
    AppState *state;
    QScrollArea *scrollArea;
    QVBoxLayout *itemsLayout;
    QVector<QFrame*> itemFrames;
    int activeRowIdx;
    QPushButton *addBtn;
    QPushButton *editBtn;
    QPushButton *delBtn;
    QPushButton *backBtn;
    void setupUi();
    void populateTable();
    void populateTable(const QList<CarInfo>& rows);
    void highlightRow(int idx);
    bool eventFilter(QObject *watched, QEvent *ev) override;
signals:
    void backPressed();
    void logoutPressed();
};

class ClientCarsPage : public QWidget
{
    Q_OBJECT
public:
    explicit ClientCarsPage(AppState *state, QWidget *parent = nullptr);
    void refresh();
signals:
    void backPressed();
    void logoutPressed();
private slots:
    void rentCar(int carIndex);
private:
    void setupUi();
    void refreshTable();
    AppState *state;
    QTableWidget *table;
};

#endif // CARSPAGE_H
