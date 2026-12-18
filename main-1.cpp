// ============================================================================
// Barangay Complaint Tracking System - command line version
// Plain C++17, no external libraries.
// ============================================================================

#include <algorithm>
#include <cctype>
#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

const char* DATA_FILE = "complaints.dat";

struct Complaint {
    string id;
    string complainant;
    string category;
    string location;
    string description;
    string status;
    string remarks;
    string date;
};

const vector<string> CATEGORIES = {
    "Noise Disturbance",
    "Waste Disposal",
    "Neighborhood Conflict",
    "Infrastructure / Public Works",
    "Other Community Concern",
};

const vector<string> STATUSES = {"Pending", "In Progress", "Resolved"};

vector<Complaint> records;

// ---------------------------------------------------------------------------
// Small string helpers
// ---------------------------------------------------------------------------

string trim(const string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

string toLower(string s) {
    for (char& c : s) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    return s;
}

string toUpper(string s) {
    for (char& c : s) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
    return s;
}

bool containsNoCase(const string& haystack, const string& needle) {
    if (needle.empty()) return true;
    return toLower(haystack).find(toLower(needle)) != string::npos;
}

string truncate(const string& s, size_t width) {
    if (s.size() <= width) return s;
    if (width <= 3) return s.substr(0, width);
    return s.substr(0, width - 3) + "...";
}

string padRight(const string& s, size_t width) {
    string fitted = truncate(s, width);
    if (fitted.size() >= width) return fitted;
    return fitted + string(width - fitted.size(), ' ');
}

void printDivider(char c = '=', int width = 70) {
    cout << string(static_cast<size_t>(width), c) << "\n";
}

void printTitle(const string& title) {
    printDivider();
    cout << "  " << title << "\n";
    printDivider();
}

// ---------------------------------------------------------------------------
// Input helpers (always line based, so leftover newlines never break menus)
// ---------------------------------------------------------------------------

string readLine(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) {
        cout << "\nEnd of input reached. Exiting.\n";
        exit(0);
    }
    return trim(line);
}

string readRequired(const string& prompt) {
    while (true) {
        string value = readLine(prompt);
        if (!value.empty()) return value;
        cout << "  This field is required.\n";
    }
}

int readInt(const string& prompt) {
    while (true) {
        string value = readLine(prompt);
        try {
            size_t used = 0;
            int number = stoi(value, &used);
            if (used == value.size()) return number;
        } catch (...) {
        }
        cout << "  Please enter a number.\n";
    }
}

int readIntInRange(const string& prompt, int low, int high) {
    while (true) {
        int value = readInt(prompt);
        if (value >= low && value <= high) return value;
        cout << "  Please choose between " << low << " and " << high << ".\n";
    }
}

bool readYesNo(const string& prompt) {
    while (true) {
        string value = toLower(readLine(prompt));
        if (value == "y" || value == "yes") return true;
        if (value == "n" || value == "no") return false;
        cout << "  Please answer y or n.\n";
    }
}

// ---------------------------------------------------------------------------
// Dates and record display
// ---------------------------------------------------------------------------

string today() {
    time_t now = time(nullptr);
    tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    static const char* months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                   "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    ostringstream out;
    out << months[local.tm_mon] << " " << local.tm_mday << ", " << (local.tm_year + 1900);
    return out.str();
}

string statusLabel(const string& status) {
    if (status == "Resolved") return "[ Resolved ]";
    if (status == "In Progress") return "[ In Progress ]";
    return "[ Pending ]";
}

void printRecord(const Complaint& item, bool detailed) {
    cout << "\n  " << padRight(item.id, 12) << statusLabel(item.status) << "\n";
    cout << "  Category : " << item.category << "\n";
    cout << "  Reported : " << item.complainant << " at " << item.location
         << " on " << item.date << "\n";
    cout << "  Details  : " << item.description << "\n";
    if (detailed) {
        cout << "  Remarks  : " << (item.remarks.empty() ? "No remarks yet." : item.remarks) << "\n";
    }
    printDivider('-', 70);
}

void printRecordTable(const vector<Complaint>& list) {
    if (list.empty()) {
        cout << "\n  No complaint records found.\n";
        return;
    }
    printDivider('-', 70);
    cout << "  " << padRight("ID", 11) << padRight("STATUS", 13) << padRight("CATEGORY", 30)
         << "DATE\n";
    printDivider('-', 70);
    for (const Complaint& item : list) {
        cout << "  " << padRight(item.id, 11) << padRight(item.status, 13)
             << padRight(item.category, 30) << item.date << "\n";
    }
    printDivider('-', 70);
    cout << "  Total: " << list.size() << " record(s)\n";
}

// ---------------------------------------------------------------------------
// Storage
// ---------------------------------------------------------------------------

string cleanField(string s) {
    for (char& c : s) {
        if (c == '|' || c == '\n' || c == '\r') c = ' ';
    }
    return s;
}

int idNumber(const string& id) {
    size_t dash = id.find_last_of('-');
    if (dash == string::npos) return 0;
    try {
        return stoi(id.substr(dash + 1));
    } catch (...) {
        return 0;
    }
}

string nextId() {
    int highest = 100;
    for (const Complaint& item : records) {
        highest = max(highest, idNumber(item.id));
    }
    return "BRGY-" + to_string(highest + 1);
}

void saveRecords() {
    ofstream out(DATA_FILE);
    if (!out) {
        cout << "  Warning: could not write " << DATA_FILE << ".\n";
        return;
    }
    for (const Complaint& item : records) {
        out << cleanField(item.id) << '|' << cleanField(item.complainant) << '|'
            << cleanField(item.category) << '|' << cleanField(item.location) << '|'
            << cleanField(item.description) << '|' << cleanField(item.status) << '|'
            << cleanField(item.remarks.empty() ? "None" : item.remarks) << '|'
            << cleanField(item.date) << '\n';
    }
}

vector<string> split(const string& line, char delimiter) {
    vector<string> parts;
    string current;
    istringstream stream(line);
    while (getline(stream, current, delimiter)) parts.push_back(current);
    if (!line.empty() && line.back() == delimiter) parts.push_back("");
    return parts;
}

bool loadRecords() {
    ifstream in(DATA_FILE);
    if (!in) return false;

    records.clear();
    string line;
    while (getline(in, line)) {
        if (trim(line).empty()) continue;
        vector<string> f = split(line, '|');
        if (f.size() < 8) continue;
        Complaint item;
        item.id = f[0];
        item.complainant = f[1];
        item.category = f[2];
        item.location = f[3];
        item.description = f[4];
        item.status = f[5];
        item.remarks = f[6];
        item.date = f[7];
        if (item.remarks == "None") item.remarks.clear();
        records.push_back(item);
    }
    return !records.empty();
}

void seedRecords() {
    records.clear();
    
    saveRecords();
}

void resetSampleData() {
    seedRecords();
    cout << "  Sample data restored (" << records.size() << " records).\n";
}

// ---------------------------------------------------------------------------
// Lookup helpers
// ---------------------------------------------------------------------------

int findIndexById(const string& id) {
    string wanted = toUpper(id);
    for (size_t i = 0; i < records.size(); ++i) {
        if (toUpper(records[i].id) == wanted) return static_cast<int>(i);
    }
    return -1;
}

void printStats() {
    int pending = 0, progress = 0, resolved = 0;
    for (const Complaint& item : records) {
        if (item.status == "Pending") ++pending;
        else if (item.status == "In Progress") ++progress;
        else if (item.status == "Resolved") ++resolved;
    }
    printDivider('-', 70);
    cout << "  Total reports : " << records.size() << "\n";
    cout << "  Pending       : " << pending << "\n";
    cout << "  In Progress   : " << progress << "\n";
    cout << "  Resolved      : " << resolved << "\n";
    printDivider('-', 70);
}

// ---------------------------------------------------------------------------
// Resident portal
// ---------------------------------------------------------------------------

void submitComplaint() {
    printTitle("Submit a Community Concern");

    Complaint item;
    item.id = nextId();
    item.status = "Pending";
    item.remarks = "";
    item.date = today();

    if (readYesNo("  Submit anonymously? (y/n): ")) {
        item.complainant = "Anonymous Resident";
        cout << "  Complainant: " << item.complainant << "\n";
    } else {
        item.complainant = readRequired("  Complainant name: ");
    }

    cout << "\n  Complaint categories:\n";
    for (size_t i = 0; i < CATEGORIES.size(); ++i) {
        cout << "   " << (i + 1) << ". " << CATEGORIES[i] << "\n";
    }
    int choice = readIntInRange("  Choose category (1-" + to_string(CATEGORIES.size()) + "): ", 1,
                                static_cast<int>(CATEGORIES.size()));
    item.category = CATEGORIES[static_cast<size_t>(choice - 1)];

    item.location = readRequired("  Purok / Street: ");
    item.description = readRequired("  Description of concern: ");

    records.push_back(item);
    saveRecords();

    cout << "\n";
    printDivider('*', 70);
    cout << "  Report submitted successfully.\n";
    cout << "  Save your Reference Tracking ID: " << item.id << "\n";
    printDivider('*', 70);
    cout << "  Use option 2 (Track Your Report Status) to check updates.\n\n";
}

void trackComplaint() {
    printTitle("Track Your Report Status");
    string id = readLine("  Enter your Reference ID (blank to cancel): ");
    if (id.empty()) return;

    int index = findIndexById(id);
    if (index < 0) {
        cout << "\n  No complaint record found for ID \"" << toUpper(id) << "\".\n\n";
        return;
    }
    printRecord(records[static_cast<size_t>(index)], true);
    cout << "\n";
}

void residentMenu() {
    while (true) {
        printTitle("Resident Portal");
        cout << "  1. Submit a community concern\n";
        cout << "  2. Track your report status\n";
        cout << "  0. Back to main menu\n";
        printDivider('-', 70);

        int choice = readIntInRange("  Choice: ", 0, 2);
        cout << "\n";
        if (choice == 0) return;
        if (choice == 1) submitComplaint();
        if (choice == 2) trackComplaint();
    }
}

// ---------------------------------------------------------------------------
// Admin dashboard
// ---------------------------------------------------------------------------

vector<Complaint> newestFirst(const vector<Complaint>& source) {
    vector<Complaint> copy(source);
    reverse(copy.begin(), copy.end());
    return copy;
}

void viewAllRecords() {
    printTitle("Complaint Management Log");
    printRecordTable(newestFirst(records));
    cout << "\n";
}

void searchRecords() {
    printTitle("Search / Filter Complaints");
    string keyword = readLine("  Keyword (ID, name, location, details; blank = any): ");

    cout << "\n  Category filter:\n   0. All categories\n";
    for (size_t i = 0; i < CATEGORIES.size(); ++i) {
        cout << "   " << (i + 1) << ". " << CATEGORIES[i] << "\n";
    }
    int category = readIntInRange("  Choose (0-" + to_string(CATEGORIES.size()) + "): ", 0,
                                  static_cast<int>(CATEGORIES.size()));

    cout << "\n  Status filter:\n   0. All statuses\n   1. Pending\n   2. In Progress\n   3. Resolved\n";
    int status = readIntInRange("  Choose (0-3): ", 0, 3);

    vector<Complaint> matches;
    for (const Complaint& item : records) {
        bool okText = keyword.empty() || containsNoCase(item.id, keyword) ||
                      containsNoCase(item.complainant, keyword) ||
                      containsNoCase(item.location, keyword) ||
                      containsNoCase(item.description, keyword);
        bool okCategory = category == 0 || item.category == CATEGORIES[static_cast<size_t>(category - 1)];
        bool okStatus = status == 0 || item.status == STATUSES[static_cast<size_t>(status - 1)];
        if (okText && okCategory && okStatus) matches.push_back(item);
    }

    cout << "\n";
    printRecordTable(newestFirst(matches));
    cout << "\n";
}

void viewRecordDetails() {
    printTitle("Complaint Details");
    string id = readLine("  Reference ID (blank to cancel): ");
    if (id.empty()) return;

    int index = findIndexById(id);
    if (index < 0) {
        cout << "\n  No complaint record found for ID \"" << toUpper(id) << "\".\n\n";
        return;
    }
    printRecord(records[static_cast<size_t>(index)], true);
    cout << "\n";
}

void updateRecord() {
    printTitle("Update a Complaint");
    string id = readLine("  Reference ID (blank to cancel): ");
    if (id.empty()) return;

    int index = findIndexById(id);
    if (index < 0) {
        cout << "\n  No complaint record found for ID \"" << toUpper(id) << "\".\n\n";
        return;
    }

    Complaint& item = records[static_cast<size_t>(index)];
    printRecord(item, true);

    cout << "  New status:\n    0. Keep \"" << item.status << "\"\n"
         << "    1. Pending\n    2. In Progress\n    3. Resolved\n";
    int status = readIntInRange("  Choose (0-3): ", 0, 3);
    if (status > 0) item.status = STATUSES[static_cast<size_t>(status - 1)];

    string remarks = readLine("  Official remarks (blank keeps current): ");
    if (!remarks.empty()) item.remarks = remarks;

    saveRecords();
    cout << "\n  Record " << item.id << " updated.\n\n";
}

void adminMenu() {
    while (true) {
        printTitle("Barangay Admin Dashboard");
        cout << "  1. View all complaints\n";
        cout << "  2. Search / filter complaints\n";
        cout << "  3. View complaint details\n";
        cout << "  4. Update status and remarks\n";
        cout << "  5. Summary statistics\n";
        cout << "  6. Reset sample data\n";
        cout << "  0. Back to main menu\n";
        printDivider('-', 70);

        int choice = readIntInRange("  Choice: ", 0, 6);
        cout << "\n";
        switch (choice) {
            case 0:
                cout << "  Back to main menu.\n\n";
                return;
            case 1:
                viewAllRecords();
                break;
            case 2:
                searchRecords();
                break;
            case 3:
                viewRecordDetails();
                break;
            case 4:
                updateRecord();
                break;
            case 5:
                printStats();
                cout << "\n";
                break;
            case 6:
                if (readYesNo("  Reset all records back to the sample data? (y/n): ")) {
                    resetSampleData();
                } else {
                    cout << "  Reset cancelled.\n";
                }
                cout << "\n";
                break;
        }
    }
}

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------

int main() {
    if (loadRecords()) {
        cout << "Loaded " << records.size() << " complaint record(s) from " << DATA_FILE << ".\n";
    } else {
        seedRecords();
        cout << "No saved data found. Created sample records in " << DATA_FILE << ".\n";
    }

    while (true) {
        printTitle("Barangay Complaint Tracking System");
        cout << "  1. Resident Portal\n";
        cout << "  2. Barangay Admin\n";
        cout << "  0. Exit\n";
        printDivider('-', 70);

        int choice = readIntInRange("  Choice: ", 0, 2);
        cout << "\n";
        if (choice == 0) {
            cout << "  Thank you. Goodbye.\n";
            return 0;
        }
        if (choice == 1) residentMenu();
        if (choice == 2) adminMenu();
    }
}

