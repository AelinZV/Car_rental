#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include "AppState.h"
#include "Cars.h"
#include "Rental.h"
#include "Fine.h"
#include "ReportManager.h"
#include "Import.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onLoginButtonClicked();
    void onLogoutClicked();
    void showCarsPage();
    void showRentalPage();
    void showFinePage();
    void showReportManagerPage();
    void showImportPage();

private:
    Ui::MainWindow *ui;
    QStackedWidget *pages;
    QWidget *loginPage;
    QWidget *adminPage;
    QWidget *clientPage;
    AppState *state;
    enum class ActiveRole { None, Admin, Client };
    ActiveRole currentRole = ActiveRole::None;
    // страницы
    CarsPage* adminCarsPage;
    ClientCarsPage* clientCarsPage;
    RentalPage* adminRentalPage;
    ClientRentalPage* clientRentalPage;
    FinePage* adminFinePage;
    ClientFinePage* clientFinePage;
    ReportManagerPage* reportManagerPage;
    ImportPage* importPage;

    void showLoginPage();
    void showAdminPage();
    void showClientPage();
    void clearLoginInputs();
};

#endif // MAINWINDOW_H
