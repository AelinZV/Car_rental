#ifndef REPORTMANAGERPAGE_H
#define REPORTMANAGERPAGE_H

#include <QWidget>

class QPushButton;
class QDateEdit;
class QLabel;
class AppState;

class ReportManagerPage : public QWidget
{
    Q_OBJECT
public:
    explicit ReportManagerPage(AppState *state, QWidget *parent = nullptr);
signals:
    void logoutPressed();
    void backPressed();
private:
    void setupUi();
    void updateMetrics();
    double parsePrice(const QString &price) const;

    AppState *state;
    QDateEdit *startEdit;
    QDateEdit *endEdit;
    QLabel *incomeLabel;
    QLabel *countLabel;
    QLabel *loadLabel;
    QLabel *finesLabel;
};

#endif // REPORTMANAGERPAGE_H