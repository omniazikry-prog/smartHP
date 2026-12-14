#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "HospitalDataStructure.h"
#include <QTableWidget>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    PatientList patients;
    DoctorList doctors;
    EmergencyPriorityQueue emergencyQueue;
    AppointmentsQueue appointmentsQueue;

    void refreshDoctorsTable();
    void refreshAppointmentsTable();
    void refreshEmergencyTable();
    void refreshQueueTable();

    void refreshDashboard();
    void refreshPatientsTable();
    void refreshAllViews();
    void filterTable(QTableWidget* table, const QString& text);
    Ui::MainWindow *ui;
};
#endif // MAINWINDOW_H
