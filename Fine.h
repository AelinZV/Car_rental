#ifndef FINEPAGE_H
#define FINEPAGE_H

#include <QWidget>
class QPushButton;
class AppState;
class QLabel;
class QVBoxLayout;
struct FineRecord;

class FinePage : public QWidget
{
    Q_OBJECT
public:
    explicit FinePage(AppState *state, QWidget *parent = nullptr);
signals:
    void backPressed();
    void logoutPressed();
private:
    void setupUi();
    void rebuildCards();
    void clearLayout(QLayout *layout);
    QWidget *buildFineCard(const struct FineRecord &record);
    AppState *state;
    QVBoxLayout *cardsLayout;
};

class ClientFinePage : public QWidget
{
    Q_OBJECT
public:
    explicit ClientFinePage(AppState *state, QWidget *parent = nullptr);
signals:
    void backPressed();
    void logoutPressed();
private:
    void setupUi();
    void refreshInfo();
    void clearLayout(QLayout *layout);
    QWidget *buildFineCard(const struct FineRecord &record);
    AppState *state;
    QVBoxLayout *cardsLayout;
};

#endif // FINEPAGE_H