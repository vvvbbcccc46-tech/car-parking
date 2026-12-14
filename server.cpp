// ==========================================================
//  CAR PARKING MANAGEMENT SYSTEM  (Computer Programming Lab)
//  Language : C++
//
//  - Billing: first 4 hours = Rs 50 per hour
//             after 4 hours = Rs 100 per hour (extra charge)
//  - FILE HANDLING (<fstream>):
//      parking_records.txt : every park and exit is saved here
//      parked_now.txt      : vehicles currently parked; loaded
//                            again when the program starts
// ==========================================================
#include <iostream>
#include <fstream>     // file handling: ofstream / ifstream
#include <sstream>
#include <cstdlib>
#include <ctime>
#include <cctype>
#include <string>
#include <limits>
using namespace std;

// ---------- Constants ----------
const int    TOTAL_SLOTS    = 100;   // parking capacity
const int    RATE_PER_HOUR  = 50;    // Rs per hour (normal charge)
const int    FREE_LIMIT     = 4;     // hours covered by the normal rate
const int    EXTRA_PER_HOUR = 100;   // Rs per hour after FREE_LIMIT hours (extra charge)
const string RECORD_FILE    = "parking_records.txt";
const string STATE_FILE     = "parked_now.txt";

// ---------- Structure for time ----------
struct Time {
    int hour;     // 0 - 23
    int minute;   // 0 - 59
};

// ---------- Structure for customer ----------
struct Customer {
    string name;
    string vehicleNo;
    Time   timeIn;
    Time   timeOut;
    int    amount;
    bool   occupied;     // true = slot is taken, false = slot is free
};

// ---------- Array of parking slots ----------
Customer slots[TOTAL_SLOTS];

// ---------- Function prototypes ----------
void   initSlots();
void   showMenu();
void   parkVehicle();
void   removeVehicle();
void   displaySlots();
void   searchVehicle();
void   viewRecords();
int    findFreeSlot();
int    findByVehicle(string vno);
int    toMinutes(Time t);
int    calculateBill(Time in, Time out);
bool   readTime(Time &t);
string timeText(Time t);
string trim(string s);
string normalize(string s);
string today();
void   logRecord(const string &line);
void   saveState();
void   loadState();
void   clearInput();

// ==========================================================
int main() {
    int choice;
    initSlots();
    loadState();               // bring back vehicles saved earlier

    do {
        showMenu();
        cin >> choice;

        if (cin.fail()) {          // handles letters typed by mistake
            clearInput();
            choice = 0;
        }

        switch (choice) {
            case 1: parkVehicle();   break;
            case 2: removeVehicle(); break;
            case 3: displaySlots();  break;
            case 4: searchVehicle(); break;
            case 5: viewRecords();   break;
            case 6: cout << "\nThank you for using the Parking System!\n"; break;
            default: cout << "\nInvalid choice, try again.\n";
        }
    } while (choice != 6);

    return 0;
}

// ---------- Mark all slots empty at the start ----------
void initSlots() {
    for (int i = 0; i < TOTAL_SLOTS; i++) {
        slots[i].name       = "";
        slots[i].vehicleNo  = "";
        slots[i].timeIn     = {0, 0};
        slots[i].timeOut    = {0, 0};
        slots[i].amount     = 0;
        slots[i].occupied   = false;
    }
}

void showMenu() {
    cout << "\n=====================================\n";
    cout << "    CAR PARKING MANAGEMENT SYSTEM\n";
    cout << "=====================================\n";
    cout << "1. Park a vehicle (Time In)\n";
    cout << "2. Remove a vehicle (Time Out + Bill)\n";
    cout << "3. Display all parking slots\n";
    cout << "4. Search a vehicle\n";
    cout << "5. View saved records\n";
    cout << "6. Exit\n";
    cout << "Enter your choice: ";
}

// ---------- Small text helpers ----------
string trim(string s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

// Vehicle numbers are stored in capital letters so "abc-123" and "ABC-123" match
string normalize(string s) {
    s = trim(s);
    for (char &c : s) c = toupper((unsigned char)c);
    return s;
}

string timeText(Time t) {
    return (t.hour < 10 ? "0" : "") + to_string(t.hour) + ":" +
           (t.minute < 10 ? "0" : "") + to_string(t.minute);
}

// Today's date from the computer clock, e.g. 2026-12-13
string today() {
    time_t now = time(0);
    tm *t = localtime(&now);
    char buf[16];
    strftime(buf, sizeof(buf), "%Y-%m-%d", t);
    return string(buf);
}

// ---------- File handling ----------
// Add one line at the end of parking_records.txt
void logRecord(const string &line) {
    ofstream out(RECORD_FILE, ios::app);      // ios::app = keep old records
    if (!out) {
        cout << "Warning: could not write to " << RECORD_FILE << endl;
        return;
    }
    out << line << "\n";
}

// Save every parked vehicle (rewrites parked_now.txt)
void saveState() {
    ofstream out(STATE_FILE);
    if (!out) {
        cout << "Warning: could not write to " << STATE_FILE << endl;
        return;
    }
    for (int i = 0; i < TOTAL_SLOTS; i++) {
        if (slots[i].occupied) {
            out << (i + 1) << "|" << slots[i].name << "|" << slots[i].vehicleNo << "|"
                << slots[i].timeIn.hour << "|" << slots[i].timeIn.minute << "\n";
        }
    }
}

// Read parked_now.txt when the program starts
void loadState() {
    ifstream in(STATE_FILE);
    if (!in) return;                          // first run: nothing saved yet

    string line;
    while (getline(in, line)) {
        stringstream ss(line);
        string slotS, name, vno, hourS, minS;
        getline(ss, slotS, '|');
        getline(ss, name, '|');
        getline(ss, vno, '|');
        getline(ss, hourS, '|');
        getline(ss, minS, '|');

        int slot = atoi(slotS.c_str()) - 1;
        if (slot < 0 || slot >= TOTAL_SLOTS || vno.empty())
            continue;                         // skip damaged lines

        slots[slot].name       = name;
        slots[slot].vehicleNo  = vno;
        slots[slot].timeIn     = {atoi(hourS.c_str()), atoi(minS.c_str())};
        slots[slot].occupied   = true;
    }
}

// ---------- Find first empty slot, -1 if full ----------
int findFreeSlot() {
    for (int i = 0; i < TOTAL_SLOTS; i++)
        if (!slots[i].occupied)
            return i;
    return -1;
}

// ---------- Find slot of a vehicle, -1 if not found ----------
int findByVehicle(string vno) {
    for (int i = 0; i < TOTAL_SLOTS; i++)
        if (slots[i].occupied && slots[i].vehicleNo == vno)
            return i;
    return -1;
}

// ---------- Convert time to minutes ----------
int toMinutes(Time t) {
    return t.hour * 60 + t.minute;
}

// ---------- Read time in 24-hour format with validation ----------
bool readTime(Time &t) {
    cin >> t.hour >> t.minute;
    if (cin.fail()) {
        clearInput();
        return false;
    }
    if (t.hour < 0 || t.hour > 23 || t.minute < 0 || t.minute > 59)
        return false;
    return true;
}

// ---------- Bill calculation ----------
// First 4 hours : Rs 50 per hour
// After 4 hours : Rs 100 per hour (extra charge)
// Partial hour is counted as a full hour, minimum 1 hour.
int calculateBill(Time in, Time out) {
    int totalMinutes = toMinutes(out) - toMinutes(in);
    int hours = totalMinutes / 60;
    if (totalMinutes % 60 != 0)
        hours++;                 // round up
    if (hours < 1)
        hours = 1;               // minimum charge

    if (hours <= FREE_LIMIT)
        return hours * RATE_PER_HOUR;

    int extraHours = hours - FREE_LIMIT;
    return (FREE_LIMIT * RATE_PER_HOUR) + (extraHours * EXTRA_PER_HOUR);
}

// ---------- 1. Park a vehicle ----------
void parkVehicle() {
    int slot = findFreeSlot();
    if (slot == -1) {
        cout << "\nSorry, parking is FULL!\n";
        return;
    }

    clearInput();
    string name, vno;

    cout << "\nEnter customer name: ";
    getline(cin, name);
    cout << "Enter vehicle number: ";
    getline(cin, vno);

    name = trim(name);
    vno  = normalize(vno);
    for (char &c : name) if (c == '|') c = ' ';   // '|' is used as separator in the files

    if (name.empty() || vno.empty()) {
        cout << "Name and vehicle number cannot be empty!\n";
        return;
    }
    if (findByVehicle(vno) != -1) {
        cout << "This vehicle is already parked!\n";
        return;
    }

    Time t;
    cout << "Enter Time In (24-hour format, hour minute e.g. 14 30): ";
    if (!readTime(t)) {
        cout << "Invalid time!\n";
        return;
    }

    slots[slot].name       = name;
    slots[slot].vehicleNo  = vno;
    slots[slot].timeIn     = t;
    slots[slot].amount     = 0;
    slots[slot].occupied   = true;

    // save to files
    logRecord("PARKED | " + today() + " | Slot " + to_string(slot + 1) + " | " + name +
              " | " + vno + " | In " + timeText(t));
    saveState();

    cout << "\nVehicle parked successfully at Slot No. " << slot + 1 << endl;
    cout << "Normal rate covers the first " << FREE_LIMIT << " hours. Extra charge applies after that.\n";
}

// ---------- 2. Remove a vehicle and generate bill ----------
void removeVehicle() {
    clearInput();
    string vno;
    cout << "\nEnter vehicle number to remove: ";
    getline(cin, vno);
    vno = normalize(vno);

    int slot = findByVehicle(vno);
    if (slot == -1) {
        cout << "Vehicle not found!\n";
        return;
    }

    Time out;
    cout << "Enter Time Out (24-hour format, hour minute e.g. 18 45): ";
    if (!readTime(out)) {
        cout << "Invalid time!\n";
        return;
    }

    if (toMinutes(out) <= toMinutes(slots[slot].timeIn)) {
        cout << "Time Out must be after Time In (" << timeText(slots[slot].timeIn) << ")!\n";
        return;
    }

    slots[slot].timeOut = out;
    slots[slot].amount  = calculateBill(slots[slot].timeIn, out);

    int mins  = toMinutes(out) - toMinutes(slots[slot].timeIn);
    bool over = mins > FREE_LIMIT * 60;

    cout << "\n----------- PARKING BILL -----------\n";
    cout << "Customer Name : " << slots[slot].name << endl;
    cout << "Vehicle No    : " << slots[slot].vehicleNo << endl;
    cout << "Slot No       : " << slot + 1 << endl;
    cout << "Time In       : " << timeText(slots[slot].timeIn) << endl;
    cout << "Time Out      : " << timeText(out) << endl;
    cout << "Duration      : " << mins / 60 << " hr " << mins % 60 << " min\n";
    if (over)
        cout << "Note          : Extra charge applied (over " << FREE_LIMIT << " hours)\n";
    cout << "Total Amount  : Rs " << slots[slot].amount << endl;
    cout << "------------------------------------\n";

    // save the exit record before the slot is cleared
    logRecord("LEFT   | " + today() + " | Slot " + to_string(slot + 1) + " | " + slots[slot].name +
              " | " + slots[slot].vehicleNo + " | In " + timeText(slots[slot].timeIn) +
              " | Out " + timeText(out) + " | Duration " + to_string(mins / 60) + " hr " +
              to_string(mins % 60) + " min | Extra charge: " + (over ? "Yes" : "No") +
              " | Bill Rs " + to_string(slots[slot].amount));

    // Free the slot
    slots[slot].occupied  = false;
    slots[slot].name      = "";
    slots[slot].vehicleNo = "";
    saveState();
}

// ---------- 3. Display slots ----------
void displaySlots() {
    int count = 0;
    cout << "\nSlot  Name                 Vehicle No      Time In\n";
    cout << "-------------------------------------------------------------\n";
    for (int i = 0; i < TOTAL_SLOTS; i++) {
        if (slots[i].occupied) {
            cout << (i + 1) << "\t" << slots[i].name << "\t\t" << slots[i].vehicleNo
                 << "\t\t" << timeText(slots[i].timeIn) << endl;
            count++;
        }
    }
    if (count == 0)
        cout << "No vehicles are parked right now.\n";
    cout << "-------------------------------------------------------------\n";
    cout << "Occupied: " << count << "   Free: " << TOTAL_SLOTS - count << endl;
}

// ---------- 4. Search a vehicle ----------
void searchVehicle() {
    clearInput();
    string vno;
    cout << "\nEnter vehicle number to search: ";
    getline(cin, vno);
    vno = normalize(vno);

    int slot = findByVehicle(vno);
    if (slot == -1) {
        cout << "Vehicle not found in parking.\n";
    } else {
        cout << "\nVehicle found!\n";
        cout << "Customer Name : " << slots[slot].name << endl;
        cout << "Slot No       : " << slot + 1 << endl;
        cout << "Time In       : " << timeText(slots[slot].timeIn) << endl;
    }
}

// ---------- 5. Show the saved records file ----------
void viewRecords() {
    ifstream in(RECORD_FILE);
    string line;
    int n = 0;
    cout << "\n------------------ SAVED RECORDS ------------------\n";
    while (in && getline(in, line)) {
        cout << line << endl;
        n++;
    }
    if (n == 0)
        cout << "No records saved yet.\n";
    cout << "---------------------------------------------------\n";
}

// ---------- Clear bad input ----------
void clearInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}