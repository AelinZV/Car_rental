#ifndef APPSTATE_H
#define APPSTATE_H

#include <QObject>
#include <QString>
#include <QList>
#include <QDate>

struct CarInfo {
    QString mark;
    QString engine;
    QString model;
    QString price;
    QString status;
};

struct RentalRequest {
    int carIndex = -1;
    QString clientName;
    QDate startDate;
    QDate endDate;
};

struct FineRecord {
    int carIndex = -1;
    QString clientName;
    QDate startDate;
    QDate endDate;
    int rentalDays = 0;
    int overdueDays = 0;
};

class AppState : public QObject
{
    Q_OBJECT
public:
    explicit AppState(QObject *parent = nullptr);

    QList<CarInfo> cars;
    QList<RentalRequest> draftRentals;
    QList<RentalRequest> pendingRentals;
    QList<RentalRequest> activeRentals;
    QList<RentalRequest> completedRentals; // Завершенные аренды (для отчетов)
    QList<FineRecord> fines;
    QList<FineRecord> paidFines; // Оплаченные штрафы (для отчетов)
    QDate currentDate; // Текущая дата (может быть изменена админом)
    QString currentClientName; // Имя текущего клиента

    bool isCarFree(int index) const;
    bool isCarDraft(int index) const;
    bool isCarPending(int index) const;
    bool isCarActive(int index) const;

    void addDraftRental(int carIndex, const QString &clientName);
    void removeDraftRental(int carIndex, const QString &clientName = QString()); // Удалить черновик (с проверкой клиента)
    void updateDraftRentalDates(int carIndex, const QDate &start, const QDate &end);
    void submitDraftRental(int carIndex);
    void cancelPendingRental(int carIndex, const QString &clientName = QString()); // Отменить заявку (с проверкой клиента)
    void declinePendingRental(int carIndex);
    void confirmRental(int carIndex, const QString &clientName = QString());
    void closeRentalEarly(int carIndex, const QDate &closeDate, const QString &clientName = QString()); // Закрыть аренду раньше срока (с проверкой клиента)
    void setCurrentDate(const QDate &date); // Установить текущую дату (только для админа)
    void updateFines(); // Обновить список штрафов на основе текущей даты
    void payFine(int carIndex, const QString &clientName); // Погасить штраф
    void emitCarsUpdated();
    void emitRentalsUpdated();

signals:
    void carsUpdated();
    void rentalsUpdated();
    void currentDateChanged(); // Сигнал об изменении текущей даты
};

#endif // APPSTATE_H
