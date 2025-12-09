#ifndef RENTALPAGE_H
#define RENTALPAGE_H

#include <QWidget>
#include <QDate>
#include "AppState.h"

class QPushButton;
class QComboBox;
class QHBoxLayout;
class QVBoxLayout;
struct RentalRequest;

class RentalPage : public QWidget
{
    Q_OBJECT
public:
    explicit RentalPage(AppState *state, QWidget *parent = nullptr);
signals:
    void backPressed();
    void logoutPressed();
private:
    void setupUi();
    void rebuildLists();
    QWidget *createPendingCard(const RentalRequest &req);
    QWidget *createActiveCard(const RentalRequest &req);
    void clearLayout(QLayout *layout);
    AppState *state;
    QVBoxLayout *pendingLayout;
    QVBoxLayout *activeLayout;
};

class ClientRentalPage : public QWidget
{
    Q_OBJECT
public:
    explicit ClientRentalPage(AppState *state, QWidget *parent = nullptr);
signals:
    void backPressed();
    void logoutPressed();
private:
    void setupUi();
    void rebuildLists();
    QWidget *createDraftCard(const RentalRequest &req);
    QWidget *createPendingCard(const RentalRequest &req);
    QWidget *createActiveCard(const RentalRequest &req);
    void clearLayout(QLayout *layout);
    AppState *state;
    QVBoxLayout *draftLayout;
    QVBoxLayout *pendingLayout;
    QVBoxLayout *activeLayout;
};

#endif // RENTALPAGE_H