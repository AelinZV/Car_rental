#ifndef IMPORTPAGE_H
#define IMPORTPAGE_H

#include <QWidget>

class AppState;
class QJsonDocument;
class QJsonObject;

class ImportPage : public QWidget
{
    Q_OBJECT
public:
    explicit ImportPage(AppState *state, QWidget *parent = nullptr);
private slots:
    void onImportCars();
    void onExportCars();
    void onImportRental();
    void onExportRental();
    void onImportFine();
    void onExportFine();
    void onImportReport();
    void onExportReport();
private:
    void setupUi();
    QString askOpenFile(const QString &title) const;
    QString askSaveFile(const QString &title) const;
    bool writeJson(const QJsonDocument &doc, const QString &path);
    QJsonDocument readJson(const QString &path);
    QJsonObject buildReportMetrics() const;

signals:
    void backPressed();
    void logoutPressed();

private:
    AppState *state;
};

#endif // IMPORTPAGE_H