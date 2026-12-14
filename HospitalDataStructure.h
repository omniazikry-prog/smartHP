#ifndef HOSPITALDATASTRUCTURES_H
#define HOSPITALDATASTRUCTURES_H

#include <QString>

struct Patient {
    QString id;
    QString name;
    QString date;
    QString status;   // "Normal", "In Queue", "Emergency"
    int priority;     // 1: Normal, 2: In Queue, 3: Emergency
};

struct Doctor {
    QString id;
    QString name;
    QString specialty;
    QString schedule;
    QString status;     // "Available", "In Clinic", "On Call"
};

// Doubly Linked List لحفظ المرضى وعرض أحدث الحالات من النهاية
struct PatientNode {
    Patient data;
    PatientNode* next;
    PatientNode* prev;

    PatientNode(const Patient& p) : data(p), next(nullptr), prev(nullptr) {}
};

class PatientList {
private:
    PatientNode* head;
    PatientNode* tail;
    int count;

public:
    PatientList() : head(nullptr), tail(nullptr), count(0) {}

    PatientNode* getHead() const { return head; }
    PatientNode* getTail() const { return tail; }
    int getCount() const { return count; }

    ~PatientList() {
        PatientNode* curr = head;
        while (curr) {
            PatientNode* nextNode = curr->next;
            delete curr;
            curr = nextNode;
        }
    }

    void append(const Patient& p) {
        PatientNode* node = new PatientNode(p);
        if (!head) {
            head = tail = node;
        } else {
            tail->next = node;
            node->prev = tail;
            tail = node;
        }
        count++;
    }

    int size() const { return count; }

    bool removeById(const QString& id) {
        PatientNode* curr = head;
        while (curr) {
            if (curr->data.id == id) {
                if (curr->prev) curr->prev->next = curr->next;
                else head = curr->next;

                if (curr->next) curr->next->prev = curr->prev;
                else tail = curr->prev;

                delete curr;
                count--;
                return true;
            }
            curr = curr->next;
        }
        return false;
    }
};

// Linked List لحفظ 20 دكتور
struct DoctorNode {
    Doctor data;
    DoctorNode* next;

    DoctorNode(const Doctor& d) : data(d), next(nullptr) {}
};

class DoctorList {
private:
    DoctorNode* head;
    DoctorNode* tail;
    int count;

public:
    DoctorList() : head(nullptr), tail(nullptr), count(0) {}

    DoctorNode* getHead() const { return head; }
    int getCount() const { return count; }

    ~DoctorList() {
        while (head) {
            DoctorNode* tmp = head;
            head = head->next;
            delete tmp;
        }
    }

    void append(const Doctor& d) {
        DoctorNode* node = new DoctorNode(d);
        if (!head) {
            head = tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
        count++;
    }

    int size() const { return count; }
    bool removeById(const QString& id) {
        DoctorNode* curr = head;
        DoctorNode* prev = nullptr;

        while (curr) {
            if (curr->data.id == id) {
                if (!prev) {
                    head = curr->next;
                    if (!head) {
                        tail = nullptr;
                    }
                } else {
                    prev->next = curr->next;
                    if (curr == tail) {
                        tail = prev;
                    }
                }
                delete curr;
                count--;
                return true;
            }
            prev = curr;
            curr = curr->next;
        }
        return false;
    }
};

// Priority Queue (Max-Heap) لحالات الطوارئ
class EmergencyPriorityQueue {
private:
    Patient* heap;
    int capacity;
    int currentSize;

    void heapifyUp(int idx) {
        while (idx > 0) {
            int parent = (idx - 1) / 2;
            if (heap[idx].priority > heap[parent].priority) {
                Patient tmp = heap[idx];
                heap[idx] = heap[parent];
                heap[parent] = tmp;
                idx = parent;
            } else {
                break;
            }
        }
    }

    // داخل private: (بعد heapifyUp)
    void heapifyDown(int idx) {
        while (true) {
            int left = 2 * idx + 1;
            int right = 2 * idx + 2;
            int largest = idx;

            if (left < currentSize && heap[left].priority > heap[largest].priority) {
                largest = left;
            }
            if (right < currentSize && heap[right].priority > heap[largest].priority) {
                largest = right;
            }

            if (largest != idx) {
                Patient tmp = heap[idx];
                heap[idx] = heap[largest];
                heap[largest] = tmp;
                idx = largest;
            } else {
                break;
            }
        }
    }

public:
    EmergencyPriorityQueue(int cap = 100) : capacity(cap), currentSize(0) {
        heap = new Patient[capacity];
    }

    ~EmergencyPriorityQueue() {
        delete[] heap;
    }

    const Patient* getHeap() const { return heap; }

    void push(const Patient& p) {
        if (currentSize >= capacity) return;
        heap[currentSize] = p;
        heapifyUp(currentSize);
        currentSize++;
    }

    // داخل public: (بعد size() وقبل };)
    Patient pop() {
        Patient top = heap[0];
        currentSize--;
        if (currentSize > 0) {
            heap[0] = heap[currentSize];
            heapifyDown(0);
        }
        return top;
    }

    int size() const { return currentSize; }


};

// Queue (FIFO) للمواعيد والانتظار
struct QueueNode {
    Patient data;
    QueueNode* next;
    QueueNode(const Patient& p) : data(p), next(nullptr) {}
};

class AppointmentsQueue {
private:
    QueueNode* front;
    QueueNode* rear;
    int count;

public:
    AppointmentsQueue() : front(nullptr), rear(nullptr), count(0) {}

    QueueNode* getFront() const { return front; }

    ~AppointmentsQueue() {
        while (front) {
            QueueNode* tmp = front;
            front = front->next;
            delete tmp;
        }
    }

    void enqueue(const Patient& p) {
        QueueNode* node = new QueueNode(p);
        if (!rear) {
            front = rear = node;
        } else {
            rear->next = node;
            rear = node;
        }
        count++;
    }

    int size() const { return count; }

    Patient dequeue() {
        Patient firstPatient = front->data;
        QueueNode* tmp = front;
        front = front->next;
        if (!front) {
            rear = nullptr;
        }
        delete tmp;
        count--;
        return firstPatient;
    }

    bool removeById(const QString& id) {
        QueueNode* curr = front;
        QueueNode* prev = nullptr;

        while (curr) {
            if (curr->data.id == id) {
                if (!prev) {
                    front = curr->next;
                    if (!front) {
                        rear = nullptr;
                    }
                } else {
                    prev->next = curr->next;
                    if (curr == rear) {
                        rear = prev;
                    }
                }
                delete curr;
                count--;
                return true;
            }
            prev = curr;
            curr = curr->next;
        }
        return false;
    }
};

// تعبئة 20 مريض و20 دكتور وتوزيع الطوارئ والمواعيد تلقائياً
inline void seedHospitalData(PatientList& patients,
                             DoctorList& doctors,
                             EmergencyPriorityQueue& emergencyQueue,
                             AppointmentsQueue& appointmentsQueue) {
    const Patient samplePatients[20] = {
        {"P001", "Aya Mohamed",      "2026-12-01", "Normal",    1},
        {"P002", "Omar Ali",         "2026-12-01", "In Queue",  2},
        {"P003", "Sara Ahmed",       "2026-12-01", "Emergency", 3},
        {"P004", "Youssef Hassan",   "2026-12-01", "Normal",    1},
        {"P005", "Nourhan Tarek",    "2026-12-02", "In Queue",  2},
        {"P006", "Mahmoud Samir",    "2026-12-02", "Emergency", 3},
        {"P007", "Salma Ibrahim",    "2026-12-02", "Normal",    1},
        {"P008", "Karim Ashraf",     "2026-12-02", "In Queue",  2},
        {"P009", "Mariam Adel",      "2026-12-03", "Emergency", 3},
        {"P010", "Mostafa Kamel",    "2026-12-03", "Normal",    1},
        {"P011", "Hana Magdy",       "2026-12-03", "In Queue",  2},
        {"P012", "Ziad Khaled",      "2026-12-03", "Emergency", 3},
        {"P013", "Farida Hossam",    "2026-12-03", "Normal",    1},
        {"P014", "Tamer Nabil",      "2026-12-04", "In Queue",  2},
        {"P015", "Rana Sherif",      "2026-12-04", "Emergency", 3},
        {"P016", "Adham Wael",       "2026-12-04", "Normal",    1},
        {"P017", "Jana Hany",        "2026-12-04", "In Queue",  2},
        {"P018", "Basel Reda",       "2026-12-04", "Emergency", 3},
        {"P019", "Laila Ehab",       "2026-12-04", "Normal",    1},
        {"P020", "Amr Gamal",        "2026-12-04", "In Queue",  2}

    };

    for (int i = 0; i < 20; ++i) {
        patients.append(samplePatients[i]);
        if (samplePatients[i].status == "Emergency") {
            emergencyQueue.push(samplePatients[i]);
        } else {
            appointmentsQueue.enqueue(samplePatients[i]);
        }
    }

    const Doctor sampleDoctors[20] = {
        {"D001", "Dr. Ahmed Mansour",    "Cardiology",          "Sun - Thu (09:00 - 15:00)", "Available"},
        {"D002", "Dr. Mona Abdelrahman", "Pediatrics",          "Sat - Wed (10:00 - 16:00)", "In Clinic"},
        {"D003", "Dr. Khaled Farouk",    "Emergency Medicine",  "Daily Shifts (08:00 - 20:00)","On Call"},
        {"D004", "Dr. Dina Mahmoud",     "Dermatology",         "Sun - Tue (11:00 - 17:00)", "Available"},
        {"D005", "Dr. Sherif Galal",     "Orthopedics",         "Mon - Thu (12:00 - 18:00)", "In Clinic"},
        {"D006", "Dr. Yasmin Soliman",   "Neurology",           "Sun - Wed (09:00 - 14:00)", "Available"},
        {"D007", "Dr. Tarek El-Sayed",   "General Surgery",     "Sat - Thu (08:00 - 14:00)", "On Call"},
        {"D008", "Dr. Nada Hegazy",      "Ophthalmology",       "Sun - Wed (10:00 - 15:00)", "Available"},
        {"D009", "Dr. Mohamed Rady",     "Internal Medicine",   "Sat - Tue (09:00 - 16:00)", "In Clinic"},
        {"D010", "Dr. Salwa Rashad",     "Gynecology",          "Sun - Thu (11:00 - 17:00)", "Available"},
        {"D011", "Dr. Hossam Zaki",      "Urology",             "Mon - Wed (13:00 - 19:00)", "Available"},
        {"D012", "Dr. Rania Fouad",      "ENT",                 "Sat - Tue (10:00 - 15:00)", "In Clinic"},
        {"D013", "Dr. Karim Nassar",     "Oncology",            "Sun - Thu (09:00 - 15:00)", "On Call"},
        {"D014", "Dr. Mai Abdallah",     "Psychiatry",          "Mon - Thu (12:00 - 18:00)", "Available"},
        {"D015", "Dr. Walid Metwally",   "Pulmonology",         "Sat - Wed (09:00 - 14:00)", "In Clinic"},
        {"D016", "Dr. Amina Korayem",    "Endocrinology",       "Sun - Wed (10:00 - 16:00)", "Available"},
        {"D017", "Dr. Hany Bahgat",      "Radiology",           "Daily Shifts (08:00 - 16:00)","Available"},
        {"D018", "Dr. Reham Shawky",     "Dentistry",           "Sat - Thu (11:00 - 19:00)", "In Clinic"},
        {"D019", "Dr. Omar El-Masry",    "Nephrology",          "Sun - Tue (09:00 - 15:00)", "On Call"},
        {"D020", "Dr. Nourhan Safwat",   "Physical Therapy",    "Sat - Thu (10:00 - 18:00)", "Available"}
    };

    for (int i = 0; i < 20; ++i) {
        doctors.append(sampleDoctors[i]);
    }
}

#endif // HOSPITALDATASTRUCTURES_H