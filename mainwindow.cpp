#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "HospitalDataStructure.h"
#include "QTableWidget"
#include <QMessageBox>
#include <QInputDialog>
#include <QDate>
#include <QAbstractItemView>
#include <QLineEdit>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->tablePatients->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tablePatients->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tablePatients->setEditTriggers(QAbstractItemView::NoEditTriggers);

    ui->tableDoctors->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableDoctors->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableDoctors->setEditTriggers(QAbstractItemView::NoEditTriggers);

    // إعداد جدول المواعيد لتحديد الصف بالكامل ومنع التعديل المباشر
    ui->tableAppointments->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableAppointments->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableAppointments->setEditTriggers(QAbstractItemView::NoEditTriggers);



    // زر Refresh للمواعيد
    connect(ui->btnRefreshAppt, &QPushButton::clicked, this, [=]() {
        refreshAllViews();
    });

    // زر Cancel Selected لإلغاء الموعد المحدد
    connect(ui->btnCancelAppt, &QPushButton::clicked, this, [=]() {
        int row = ui->tableAppointments->currentRow();
        if (row < 0) {
            QMessageBox::warning(this, "Cancel Appointment", "اختاري صف موعد من الجدول الأول.");
            return;
        }

        QTableWidgetItem* idItem = ui->tableAppointments->item(row, 0);
        if (!idItem) return;

        QString apptId = idItem->text();
        if (appointmentsQueue.removeById(apptId)) {
            refreshAllViews();
        }
    });

    // زر + Book Appointment لإضافة موعد جديد
    connect(ui->btnAddAppt, &QPushButton::clicked, this, [=]() {
        QString id = QInputDialog::getText(this, "Book Appointment", "Appointment / Patient ID:");
        if (id.isEmpty()) return;

        QString name = QInputDialog::getText(this, "Book Appointment", "Patient Name:");
        if (name.isEmpty()) return;

        QString status = QInputDialog::getItem(
            this, "Book Appointment", "Status:",
            {"In Queue", "Normal"}, 0, false
            );

        int priority = (status == "In Queue") ? 2 : 1;
        QString date = QDate::currentDate().toString("yyyy-MM-dd");

        Patient p{id, name, date, status, priority};
        patients.append(p);
        appointmentsQueue.enqueue(p);
        refreshAllViews();
    });

    // إعداد جدول الطوارئ لتحديد الصف بالكامل ومنع التعديل المباشر
    ui->tableEmergency->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableEmergency->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableEmergency->setEditTriggers(QAbstractItemView::NoEditTriggers);

    // زر Refresh لصفحة الطوارئ
    connect(ui->btnRefreshEmerg, &QPushButton::clicked, this, [=]() {
        refreshAllViews();
    });

    // زر Treat Highest Priority لإخراج ومعالجة أعلى حالة أولوية من Max-Heap
    connect(ui->btnTreatNextEmerg, &QPushButton::clicked, this, [=]() {
        if (emergencyQueue.size() == 0) {
            QMessageBox::information(this, "Emergency", "لا توجد حالات طوارئ نشطة حالياً.");
            return;
        }

        Patient treated = emergencyQueue.pop(); // غيّريها إلى extractMax() لو اسمها كده في الكلاس
        QMessageBox::information(
            this,
            "Treat Highest Priority",
            "تم التعامل مع الحالة: " + treated.name + " (ID: " + treated.id + " | Priority: " + QString::number(treated.priority) + ")"
            );
        refreshAllViews();
    });

    // زر + Add Emergency Case لإضافة حالة طارئة جديدة إلى Max-Heap
    connect(ui->btnAddEmergency, &QPushButton::clicked, this, [=]() {
        QString id = QInputDialog::getText(this, "Add Emergency Case", "Case / Patient ID:");
        if (id.isEmpty()) return;

        QString name = QInputDialog::getText(this, "Add Emergency Case", "Patient Name:");
        if (name.isEmpty()) return;

        int priority = QInputDialog::getInt(this, "Add Emergency Case", "Priority (Higher = More Urgent):", 5, 1, 100, 1);
        QString date = QDate::currentDate().toString("yyyy-MM-dd");

        Patient p{id, name, date, "Emergency", priority};
        patients.append(p);
        emergencyQueue.push(p);
        refreshAllViews();
    });

    // إعداد جدول Waiting Queue لتحديد الصف بالكامل ومنع التعديل المباشر
    ui->tableQueue->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableQueue->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableQueue->setEditTriggers(QAbstractItemView::NoEditTriggers);

    // زر Refresh لصفحة Waiting Queue
    connect(ui->btnRefreshQueue, &QPushButton::clicked, this, [=]() {
        refreshAllViews();
    });

    // زر Call Next Patient لإخراج أول مريض في الطابور (FIFO)
    connect(ui->btnCallNextQueue, &QPushButton::clicked, this, [=]() {
        if (appointmentsQueue.size() == 0) {
            QMessageBox::information(this, "Waiting Queue", "No patients in queue.");
            return;
        }

        Patient nextPatient = appointmentsQueue.dequeue(); // لو اسمها pop() غيّريها إلى pop()
        refreshAllViews();
        QMessageBox::information(
            this,
            "Call Next Patient",
            "Calling: " + nextPatient.name + " (ID: " + nextPatient.id + ")"
            );
    });

    // زر + Enqueue Patient لإضافة مريض جديد في نهاية الطابور
    connect(ui->btnAddToQueue, &QPushButton::clicked, this, [=]() {
        QString id = QInputDialog::getText(this, "Enqueue Patient", "Patient ID:");
        if (id.isEmpty()) return;

        QString name = QInputDialog::getText(this, "Enqueue Patient", "Patient Name:");
        if (name.isEmpty()) return;

        QString date = QDate::currentDate().toString("yyyy-MM-dd");
        Patient p{id, name, date, "In Queue", 2};
        patients.append(p);
        appointmentsQueue.enqueue(p);
        refreshAllViews();
    });

    // تأكدي إن الأزرار checkable عشان يبان الزرار المختار
    ui->btnDashboard->setCheckable(true);
    ui->btnPatients->setCheckable(true);
    ui->btnDoctors->setCheckable(true);
    ui->btnAppointments->setCheckable(true);
    ui->btnEmergency->setCheckable(true);
    ui->btnQueue->setCheckable(true);
    seedHospitalData(patients, doctors, emergencyQueue, appointmentsQueue);
    refreshAllViews();


    // سيرش Waiting Queue
    connect(ui->txtSearchQueue, &QLineEdit::textChanged, this, [=](const QString& text) {
        filterTable(ui->tableQueue, text);
    });

    // سيرش Emergency
    connect(ui->txtSearchEmerg, &QLineEdit::textChanged, this, [=](const QString& text) {
        filterTable(ui->tableEmergency, text);
    });

    // سيرش Appointments
    connect(ui->txtSearchAppt, &QLineEdit::textChanged, this, [=](const QString& text) {
        filterTable(ui->tableAppointments, text);
    });

    // سيرش Doctors
    connect(ui->txtSearchDoctor, &QLineEdit::textChanged, this, [=](const QString& text) {
        filterTable(ui->tableDoctors, text);
    });

    // سيرش Patients (عدّلي الاسم لو مختلف في الـ .ui)
    connect(ui->txtSearchPatient, &QLineEdit::textChanged, this, [=](const QString& text) {
        filterTable(ui->tablePatients, text);
    });

    // زر Refresh للدكاترة
    connect(ui->btnRefreshDoctors, &QPushButton::clicked, this, [=]() {
        refreshAllViews();
    });

    // زر Remove للدكتور المحدد
    connect(ui->btnDeleteDoctor, &QPushButton::clicked, this, [=]() {
        int row = ui->tableDoctors->currentRow();
        if (row < 0) {
            QMessageBox::warning(this, "Remove", "اختاري صف دكتور من الجدول الأول.");
            return;
        }

        QTableWidgetItem* idItem = ui->tableDoctors->item(row, 0);
        if (!idItem) return;

        QString doctorId = idItem->text();
        if (doctors.removeById(doctorId)) {
            refreshAllViews();
        }
    });

    // زر + Add Doctor
    connect(ui->btnAddDoctor, &QPushButton::clicked, this, [=]() {
        QString id = QInputDialog::getText(this, "Add Doctor", "Doctor ID:");
        if (id.isEmpty()) return;

        QString name = QInputDialog::getText(this, "Add Doctor", "Doctor Name:");
        if (name.isEmpty()) return;

        QString specialty = QInputDialog::getText(this, "Add Doctor", "Specialty:");
        if (specialty.isEmpty()) return;

        QString shift = QInputDialog::getText(this, "Add Doctor", "Shift:");
        if (shift.isEmpty()) return;

        QString status = QInputDialog::getItem(
            this, "Add Doctor", "Status:",
            {"Available", "In Clinic", "On Call"}, 0, false
            );

        Doctor d{id, name, specialty, shift, status};
        doctors.append(d);
        refreshAllViews();
    });

    auto selectNav = [this](QPushButton* activeBtn, QWidget* targetPage) {
        ui->btnDashboard->setChecked(activeBtn == ui->btnDashboard);
        ui->btnPatients->setChecked(activeBtn == ui->btnPatients);
        ui->btnDoctors->setChecked(activeBtn == ui->btnDoctors);
        ui->btnAppointments->setChecked(activeBtn == ui->btnAppointments);
        ui->btnEmergency->setChecked(activeBtn == ui->btnEmergency);
        ui->btnQueue->setChecked(activeBtn == ui->btnQueue);

        if (targetPage) {
            ui->stackedWidget->setCurrentWidget(targetPage);
        }
    };

    // ابدأي على الداشبورد
    selectNav(ui->btnDashboard, ui->dashboardPage);

    connect(ui->btnDashboard, &QPushButton::clicked, this, [=]() {
        selectNav(ui->btnDashboard, ui->dashboardPage);
    });

    connect(ui->btnPatients, &QPushButton::clicked, this, [=]() {
        selectNav(ui->btnPatients, ui->patientsPage);
    });

    connect(ui->btnViewAll, &QPushButton::clicked, this, [=]() {
        selectNav(ui->btnPatients, ui->patientsPage);
    });
    connect(ui->btnDoctors, &QPushButton::clicked, this, [=]() {
        selectNav(ui->btnDoctors, ui->doctorsPage);
    });

    connect(ui->btnAppointments, &QPushButton::clicked, this, [=]() {
        selectNav(ui->btnAppointments, ui->appointmentsPage);
    });

    connect(ui->btnEmergency, &QPushButton::clicked, this, [=]() {
        selectNav(ui->btnEmergency, ui->emergencyPage);
    });

    connect(ui->btnQueue, &QPushButton::clicked, this, [=]() {
        selectNav(ui->btnQueue, ui->queuePage);
    });

    this->setLayoutDirection(Qt::LeftToRight);
    if (ui->centralwidget) {
        ui->centralwidget->setLayoutDirection(Qt::LeftToRight);
    }
    if (ui->tableRecent) {
        ui->tableRecent->setLayoutDirection(Qt::LeftToRight);
    }

    // زر Refresh
    connect(ui->btnRefreshPatients, &QPushButton::clicked, this, [=]() {
        refreshAllViews();
    });

    // زر Delete Selected
    connect(ui->btnDeletePatient, &QPushButton::clicked, this, [=]() {
        int row = ui->tablePatients->currentRow();
        if (row < 0) {
            QMessageBox::warning(this, "Delete", "اختاري صف مريض من الجدول الأول.");
            return;
        }

        QTableWidgetItem* idItem = ui->tablePatients->item(row, 0);
        if (!idItem) return;

        QString patientId = idItem->text();
        if (patients.removeById(patientId)) {
            refreshAllViews();
        }
    });

    // زر + Add Patient
    connect(ui->btnAddPatient, &QPushButton::clicked, this, [=]() {
        QString id = QInputDialog::getText(this, "Add Patient", "Patient ID:");
        if (id.isEmpty()) return;

        QString name = QInputDialog::getText(this, "Add Patient", "Patient Name:");
        if (name.isEmpty()) return;

        QString status = QInputDialog::getItem(
            this, "Add Patient", "Status:",
            {"Normal", "In Queue", "Emergency"}, 0, false
            );

        int priority = (status == "Emergency") ? 3 : (status == "In Queue" ? 2 : 1);
        QString date = QDate::currentDate().toString("yyyy-MM-dd");

        Patient p{id, name, date, status, priority};
        patients.append(p);

        if (status == "Emergency") {
            emergencyQueue.push(p);
        } else {
            appointmentsQueue.enqueue(p);
        }

        refreshAllViews();
    });


    resize(1100, 650);

    // زرار Logout
    connect(ui->btnLogout, &QPushButton::clicked, this, [=]() {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this,
            "Logout",
            "هل أنتِ متأكدة من تسجيل الخروج؟",
            QMessageBox::Yes | QMessageBox::No
            );
        if (reply == QMessageBox::Yes) {
            close(); // أو QApplication::quit(); لقفل البرنامج بالكامل
        }
    });
}



void MainWindow::refreshAllViews()
{
    refreshDashboard();
    refreshPatientsTable();
    refreshDoctorsTable();
    refreshAppointmentsTable();
        refreshDashboard();
        refreshPatientsTable();
        refreshDoctorsTable();
        refreshAppointmentsTable();

        int totalDoctors = doctors.getCount();
        int availableDoctors = 0;

        for (DoctorNode* curr = doctors.getHead(); curr != nullptr; curr = curr->next) {
            if (curr->data.status == "Available") {
                availableDoctors++;
            }
        }

        ui->lblTotalDoctorsCount->setText(QString::number(totalDoctors));
        ui->lblAvailableDoctorsCount->setText(QString::number(availableDoctors));

        int scheduledCount = appointmentsQueue.size();
        int pendingCount = 0;

        for (QueueNode* curr = appointmentsQueue.getFront(); curr != nullptr; curr = curr->next) {
            if (curr->data.status == "In Queue") {
                pendingCount++;
            }
        }

        ui->lblScheduledApptCount->setText(QString::number(scheduledCount));
        ui->lblPendingApptCount->setText(QString::number(pendingCount));

        refreshEmergencyTable();
        refreshQueueTable();


        // تحديث Next in Line من أول عنصر في الطابور
        if (appointmentsQueue.size() > 0 && appointmentsQueue.getFront() != nullptr) {
            Patient nextP = appointmentsQueue.getFront()->data;
            ui->lblNextInLineValue->setText(nextP.name + " (" + nextP.id + ")");
        } else {
            ui->lblNextInLineValue->setText("None");
        }

        // تحديث عداد Patients in Queue (بدّلي lblQueueCount بالاسم الحقيقي لو مختلف)
        ui->lblWaitingCount->setText(QString::number(appointmentsQueue.size()));

    }

void MainWindow::filterTable(QTableWidget* table, const QString& text)
{
    QString query = text.trimmed();
    for (int row = 0; row < table->rowCount(); ++row) {
        bool match = false;
        for (int col = 0; col < table->columnCount(); ++col) {
            QTableWidgetItem* item = table->item(row, col);
            if (item && item->text().contains(query, Qt::CaseInsensitive)) {
                match = true;
                break;
            }
        }
        table->setRowHidden(row, !match);
    }
}


void MainWindow::refreshDashboard()
{
    ui->lblPatientsCount->setText(QString::number(patients.getCount()));
    ui->lblDoctorsCount->setText(QString::number(doctors.getCount()));
    ui->lblAppointmentsCount->setText(QString::number(appointmentsQueue.size()));
    ui->lblEmergencyCount->setText(QString::number(emergencyQueue.size()));

    ui->tableRecent->setRowCount(0);
    for (PatientNode* curr = patients.getTail(); curr != nullptr; curr = curr->prev) {
        int row = ui->tableRecent->rowCount();
        ui->tableRecent->insertRow(row);
        ui->tableRecent->setItem(row, 0, new QTableWidgetItem(curr->data.id));
        ui->tableRecent->setItem(row, 1, new QTableWidgetItem(curr->data.name));
        ui->tableRecent->setItem(row, 2, new QTableWidgetItem(curr->data.date));
        ui->tableRecent->setItem(row, 3, new QTableWidgetItem(curr->data.status));
    }
}

void MainWindow::refreshPatientsTable()
{
    ui->tablePatients->setRowCount(0);
    for (PatientNode* curr = patients.getHead(); curr != nullptr; curr = curr->next) {
        int row = ui->tablePatients->rowCount();
        ui->tablePatients->insertRow(row);
        ui->tablePatients->setItem(row, 0, new QTableWidgetItem(curr->data.id));
        ui->tablePatients->setItem(row, 1, new QTableWidgetItem(curr->data.name));
        ui->tablePatients->setItem(row, 2, new QTableWidgetItem(curr->data.date));
        ui->tablePatients->setItem(row, 3, new QTableWidgetItem(curr->data.status));
        if (ui->tablePatients->columnCount() > 4) {
            ui->tablePatients->setItem(row, 4, new QTableWidgetItem(QString::number(curr->data.priority)));
        }
    }
}

void MainWindow::refreshDoctorsTable()
{
    // عدّلي اسم الجدول لو مختلف في الـ .ui (مثلاً tableDoctors)
    ui->tableDoctors->setRowCount(0);
    int row = 0;
    for (DoctorNode* curr = doctors.getHead(); curr != nullptr; curr = curr->next) {
        ui->tableDoctors->insertRow(row);
        ui->tableDoctors->setItem(row, 0, new QTableWidgetItem(curr->data.id));
        ui->tableDoctors->setItem(row, 1, new QTableWidgetItem(curr->data.name));
        ui->tableDoctors->setItem(row, 2, new QTableWidgetItem(curr->data.specialty));
        if (ui->tableDoctors->columnCount() > 3) {
            ui->tableDoctors->setItem(row, 3, new QTableWidgetItem(curr->data.schedule));
        }
        if (ui->tableDoctors->columnCount() > 4) {
            ui->tableDoctors->setItem(row, 4, new QTableWidgetItem(curr->data.status));
        }
        row++;
    }
}

void MainWindow::refreshAppointmentsTable()
{
    ui->tableAppointments->setRowCount(0);
    int row = 0;
    for (QueueNode* curr = appointmentsQueue.getFront(); curr != nullptr; curr = curr->next) {
        ui->tableAppointments->insertRow(row);
        ui->tableAppointments->setItem(row, 0, new QTableWidgetItem(curr->data.id));
        ui->tableAppointments->setItem(row, 1, new QTableWidgetItem(curr->data.name));
        if (ui->tableAppointments->columnCount() > 2) {
            ui->tableAppointments->setItem(row, 2, new QTableWidgetItem("--"));
        }
        if (ui->tableAppointments->columnCount() > 3) {
            ui->tableAppointments->setItem(row, 3, new QTableWidgetItem(curr->data.date));
        }
        if (ui->tableAppointments->columnCount() > 4) {
            ui->tableAppointments->setItem(row, 4, new QTableWidgetItem("--"));
        }
        if (ui->tableAppointments->columnCount() > 5) {
            ui->tableAppointments->setItem(row, 5, new QTableWidgetItem(curr->data.status));
        }
        row++;
    }
}

void MainWindow::refreshEmergencyTable()
{
    // عدّلي اسم الجدول لو مختلف في الـ .ui (مثلاً tableEmergency)
    ui->tableEmergency->setRowCount(0);
    const Patient* heapArr = emergencyQueue.getHeap();
    int n = emergencyQueue.size();

    ui->lblActiveEmergCount->setText(QString::number(emergencyQueue.size()));

    for (int i = 0; i < n; ++i) {
        ui->tableEmergency->insertRow(i);
        ui->tableEmergency->setItem(i, 0, new QTableWidgetItem(heapArr[i].id));
        ui->tableEmergency->setItem(i, 1, new QTableWidgetItem(heapArr[i].name));
        ui->tableEmergency->setItem(i, 2, new QTableWidgetItem(heapArr[i].date));
        if (ui->tableEmergency->columnCount() > 3) {
            ui->tableEmergency->setItem(i, 3, new QTableWidgetItem(QString::number(heapArr[i].priority)));
        }
    }
}

void MainWindow::refreshQueueTable()
{
    // عدّلي اسم الجدول لو مختلف في الـ .ui (مثلاً tableQueue)
    ui->tableQueue->setRowCount(0);
    int row = 0;
    for (QueueNode* curr = appointmentsQueue.getFront(); curr != nullptr; curr = curr->next) {
        if (curr->data.status == "In Queue") {
            ui->tableQueue->insertRow(row);
            ui->tableQueue->setItem(row, 0, new QTableWidgetItem(curr->data.id));
            ui->tableQueue->setItem(row, 1, new QTableWidgetItem(curr->data.name));
            ui->tableQueue->setItem(row, 2, new QTableWidgetItem(curr->data.date));
            if (ui->tableQueue->columnCount() > 3) {
                ui->tableQueue->setItem(row, 3, new QTableWidgetItem(curr->data.status));
            }
            row++;
        }
    }
}


MainWindow::~MainWindow()
{
    delete ui;
}
