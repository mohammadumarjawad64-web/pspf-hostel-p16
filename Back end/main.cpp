#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdlib>
#include <iomanip>

using namespace std;

// Fixed limits (no vector allowed in PSPF!)
const int MAX_STUDENTS = 200;
const int MAX_ROOMS = 50;
const int MAX_BEDS = 4;
const int EMPTY_SLOT = -1;
const int MIN_ELIGIBLE_MARKS = 81;

// Blueprint for ONE student (A3 + A2 fields!)
struct Student {
    int studentID;          // Unique ID number (e.g. 1001)
    char name[50];          // Full name (up to 49 letters)
    char gender;            // 'M' or 'F' (boys/girls stay separate)
    int marks;              // Entry marks (0-100); needs > 80
    float cgpa;             // Merit score (0.0 - 4.0) from A2
    int academicYear;       // Semester/Year (1 to 4)
    char department[20];    // e.g. "CS", "SE", "AI", "QS"
    char homeCity[30];      // Where the student is from (A2)
    int distanceKm;         // Distance from home in km (A2)
    bool financialNeed;     // true = needs support, false = no (A2)
    char phone[20];         // Contact number
    int preferredRoomType;  // 1, 2, 3, or 4-bed room
    int preferredPartnerID; // Friend's ID for Twist T2 (-1 = none)
    int assignedRoomNo;     // Room number (-1 = waiting list)
};

// Blueprint for ONE room
struct Room {
    int roomNo;                 // e.g. 101
    int floor;                  // 1, 2, ...
    char gender;                // 'M' or 'F'
    int capacity;               // 1 to 4 beds
    int currentOccupancy;       // Beds filled right now
    int occupantIDs[MAX_BEDS];  // Student IDs (-1 = empty bed)
};

// Global storage arrays (your database in memory)
Student students[MAX_STUDENTS];
Room rooms[MAX_ROOMS];
int studentCount = 0;
int roomCount = 0;

// Removes hidden \r, \n, or trailing spaces at the end of a line
void trimEnd(char str[]) {
    int len = (int)strlen(str);
    while (len > 0 && (str[len - 1] == '\r' || str[len - 1] == '\n' || str[len - 1] == ' ')) {
        str[len - 1] = '\0';
        len--;
    }
}

// Reads one piece of text up to the next '|' symbol
void readField(const char line[], int &pos, char out[], int maxLen) {
    int j = 0;
    while (line[pos] != '\0' && line[pos] != '|' && line[pos] != '\r' && line[pos] != '\n') {
        if (j < maxLen - 1) {
            out[j++] = line[pos];
        }
        pos++;
    }
    out[j] = '\0';
    if (line[pos] == '|') pos++;
}

// Reads rooms.txt and students.txt into our arrays
void loadData() {
    studentCount = 0;
    roomCount = 0;

    // 1. Read rooms.txt (separated by spaces)
    ifstream rFile("rooms.txt");
    if (!rFile.is_open()) {
        cout << "[Warning] Could not open rooms.txt\n";
    } else {
        char line[256];
        while (rFile.getline(line, sizeof(line)) && roomCount < MAX_ROOMS) {
            trimEnd(line);
            if (line[0] == '\0' || line[0] == '#') continue;

            Room r;
            char *tok = strtok(line, " \t");
            if (!tok) continue;
            r.roomNo = atoi(tok);

            tok = strtok(NULL, " \t"); if (!tok) continue; r.floor = atoi(tok);
            tok = strtok(NULL, " \t"); if (!tok) continue; r.gender = tok[0];
            tok = strtok(NULL, " \t"); if (!tok) continue; r.capacity = atoi(tok);
            tok = strtok(NULL, " \t"); if (!tok) continue; r.currentOccupancy = atoi(tok);

            for (int b = 0; b < MAX_BEDS; b++) {
                tok = strtok(NULL, " \t");
                r.occupantIDs[b] = tok ? atoi(tok) : EMPTY_SLOT;
            }
            rooms[roomCount++] = r;
        }
        rFile.close();
    }

    // 2. Read students.txt (separated by '|')
    ifstream sFile("students.txt");
    if (!sFile.is_open()) {
        cout << "[Warning] Could not open students.txt\n";
    } else {
        char line[256];
        while (sFile.getline(line, sizeof(line)) && studentCount < MAX_STUDENTS) {
            trimEnd(line);
            if (line[0] == '\0' || line[0] == '#') continue;

            int pos = 0;
            char buf[64];
            Student s;

            readField(line, pos, buf, sizeof(buf)); s.studentID = atoi(buf);
            readField(line, pos, s.name, sizeof(s.name));
            readField(line, pos, buf, sizeof(buf)); s.gender = buf[0];
            readField(line, pos, buf, sizeof(buf)); s.marks = atoi(buf);
            readField(line, pos, buf, sizeof(buf)); s.academicYear = atoi(buf);
            readField(line, pos, s.department, sizeof(s.department));
            readField(line, pos, buf, sizeof(buf)); s.preferredRoomType = atoi(buf);
            readField(line, pos, buf, sizeof(buf)); s.preferredPartnerID = atoi(buf);
            readField(line, pos, buf, sizeof(buf)); s.assignedRoomNo = atoi(buf);

            // Defaults for extra A2 fields
            s.cgpa = 3.0f;
            strcpy(s.homeCity, "Unknown");
            s.distanceKm = 0;
            s.financialNeed = false;
            strcpy(s.phone, "N/A");

            students[studentCount++] = s;
        }
        sFile.close();
    }

    cout << "[Loaded] " << roomCount << " rooms and " << studentCount << " students.\n";
}
// -------------------- Helper & Search Functions --------------------

void clearInput() {
    cin.clear();
    cin.ignore(10000, '\n');
}

int findStudentIndex(int id) {
    if (id == EMPTY_SLOT) return EMPTY_SLOT;
    for (int i = 0; i < studentCount; i++) {
        if (students[i].studentID == id) return i;
    }
    return EMPTY_SLOT;
}

int findRoomIndex(int roomNo) {
    if (roomNo == EMPTY_SLOT) return EMPTY_SLOT;
    for (int i = 0; i < roomCount; i++) {
        if (rooms[i].roomNo == roomNo) return i;
    }
    return EMPTY_SLOT;
}

bool isEligible(int sIdx) {
    return students[sIdx].marks >= MIN_ELIGIBLE_MARKS; // > 80 marks (A2 rule)
}

// TWIST T2: True ONLY if A asked for B AND B asked for A (and both eligible & same gender)
bool isMutualPair(int sIdx) {
    int partnerID = students[sIdx].preferredPartnerID;
    if (partnerID == EMPTY_SLOT) return false;
    int pIdx = findStudentIndex(partnerID);
    if (pIdx == EMPTY_SLOT) return false;
    if (students[pIdx].preferredPartnerID != students[sIdx].studentID) return false;
    if (students[sIdx].gender != students[pIdx].gender) return false;
    return isEligible(sIdx) && isEligible(pIdx);
}

bool addOccupantToRoom(int roomIdx, int studentID) {
    for (int b = 0; b < rooms[roomIdx].capacity; b++) {
        if (rooms[roomIdx].occupantIDs[b] == EMPTY_SLOT) {
            rooms[roomIdx].occupantIDs[b] = studentID;
            rooms[roomIdx].currentOccupancy++;
            return true;
        }
    }
    return false;
}

void removeOccupantFromRoom(int roomIdx, int studentID) {
    for (int b = 0; b < MAX_BEDS; b++) {
        if (rooms[roomIdx].occupantIDs[b] == studentID) {
            rooms[roomIdx].occupantIDs[b] = EMPTY_SLOT;
            rooms[roomIdx].currentOccupancy--;
            return;
        }
    }
}

// -------------------- Save & Export JSON (Tier 2 Website) --------------------

void saveData() {
    ofstream rFile("rooms.txt");
    if (rFile.is_open()) {
        rFile << "# RoomNo Floor Gender Capacity CurrentOcc Occ1 Occ2 Occ3 Occ4\n";
        for (int i = 0; i < roomCount; i++) {
            Room &r = rooms[i];
            rFile << r.roomNo << " " << r.floor << " " << r.gender << " "
                  << r.capacity << " " << r.currentOccupancy;
            for (int b = 0; b < MAX_BEDS; b++) rFile << " " << r.occupantIDs[b];
            rFile << "\n";
        }
        rFile.close();
    }

    ofstream sFile("students.txt");
    if (sFile.is_open()) {
        sFile << "# ID|Name|Gender|Marks|Year|Dept|PrefType|PartnerID|AssignedRoom\n";
        for (int i = 0; i < studentCount; i++) {
            Student &s = students[i];
            sFile << s.studentID << "|" << s.name << "|" << s.gender << "|"
                  << s.marks << "|" << s.academicYear << "|" << s.department << "|"
                  << s.preferredRoomType << "|" << s.preferredPartnerID << "|"
                  << s.assignedRoomNo << "\n";
        }
        sFile.close();
    }
    cout << "[Saved] rooms.txt and students.txt updated.\n";
}

void exportJSON() {
    ofstream out("../Front end/data.json");
    if (!out.is_open()) {
        cout << "[Warning] Could not write ../Front end/data.json\n";
        return;
    }

    out << "{\n";
    out << "  \"twist\": \"T2 - Mutual Roommate Requests Get Priority\",\n";
    out << "  \"minEligibleMarks\": " << MIN_ELIGIBLE_MARKS << ",\n";

    out << "  \"rooms\": [\n";
    for (int i = 0; i < roomCount; i++) {
        Room &r = rooms[i];
        out << "    {\"roomNo\": " << r.roomNo
            << ", \"floor\": " << r.floor
            << ", \"gender\": \"" << r.gender << "\""
            << ", \"capacity\": " << r.capacity
            << ", \"currentOccupancy\": " << r.currentOccupancy
            << ", \"occupantIDs\": ["
            << r.occupantIDs[0] << ", " << r.occupantIDs[1] << ", "
            << r.occupantIDs[2] << ", " << r.occupantIDs[3] << "]}";
        if (i < roomCount - 1) out << ",";
        out << "\n";
    }
    out << "  ],\n";

    out << "  \"students\": [\n";
    for (int i = 0; i < studentCount; i++) {
        Student &s = students[i];
        out << "    {\"studentID\": " << s.studentID
            << ", \"name\": \"" << s.name << "\""
            << ", \"gender\": \"" << s.gender << "\""
            << ", \"marks\": " << s.marks
            << ", \"academicYear\": " << s.academicYear
            << ", \"department\": \"" << s.department << "\""
            << ", \"preferredRoomType\": " << s.preferredRoomType
            << ", \"preferredPartnerID\": " << s.preferredPartnerID
            << ", \"assignedRoomNo\": " << s.assignedRoomNo
            << ", \"isMutual\": " << (isMutualPair(i) ? "true" : "false")
            << ", \"isEligible\": " << (isEligible(i) ? "true" : "false")
            << "}";
        if (i < studentCount - 1) out << ",";
        out << "\n";
    }
    out << "  ]\n}\n";
    out.close();
    cout << "[Exported] ../Front end/data.json ready for website!\n";
}

// -------------------- Rules, Allocation, Swap & Report --------------------

bool checkConstraints(int sIdx, int rIdx) {
    if (sIdx < 0 || sIdx >= studentCount || rIdx < 0 || rIdx >= roomCount) return false;
    if (!isEligible(sIdx)) return false;
    if (rooms[rIdx].currentOccupancy >= rooms[rIdx].capacity) return false;
    if (students[sIdx].gender != rooms[rIdx].gender) return false;
    return true;
}

int allocateRoom(int studentID) {
    int sIdx = findStudentIndex(studentID);
    if (sIdx == EMPTY_SLOT) { cout << "[Error] Student not found.\n"; return EMPTY_SLOT; }
    if (students[sIdx].assignedRoomNo != EMPTY_SLOT) return students[sIdx].assignedRoomNo;
    if (!isEligible(sIdx)) {
        cout << "[Ineligible] " << students[sIdx].name << " needs > 80 marks.\n";
        return EMPTY_SLOT;
    }

    int bestRoomIdx = EMPTY_SLOT, maxScore = -1;
    bool mutual = isMutualPair(sIdx);
    int partnerID = students[sIdx].preferredPartnerID;

    for (int i = 0; i < roomCount; i++) {
        if (!checkConstraints(sIdx, i)) continue;
        int score = 0;
        if (rooms[i].capacity == students[sIdx].preferredRoomType) score += 10;
        if (mutual) {
            for (int b = 0; b < rooms[i].capacity; b++) {
                if (rooms[i].occupantIDs[b] == partnerID) { score += 20; break; }
            }
        }
        if (score > maxScore) { maxScore = score; bestRoomIdx = i; }
    }

    if (bestRoomIdx != EMPTY_SLOT) {
        addOccupantToRoom(bestRoomIdx, students[sIdx].studentID);
        students[sIdx].assignedRoomNo = rooms[bestRoomIdx].roomNo;
        cout << "[Assigned] " << students[sIdx].name << " -> Room " << rooms[bestRoomIdx].roomNo << "\n";
        return rooms[bestRoomIdx].roomNo;
    }
    cout << "[Waiting List] No suitable room left for " << students[sIdx].name << ".\n";
    return EMPTY_SLOT;
}

void autoAllocateAll() {
    cout << "\n--- Running Auto-Allocation (Twist T2: Mutual Pairs First) ---\n";
    for (int i = 0; i < studentCount; i++) {
        if (students[i].assignedRoomNo != EMPTY_SLOT || !isMutualPair(i)) continue;
        int pIdx = findStudentIndex(students[i].preferredPartnerID);
        if (pIdx == EMPTY_SLOT || students[pIdx].assignedRoomNo != EMPTY_SLOT) continue;

        int bestRoomIdx = EMPTY_SLOT, bestScore = -1;
        for (int r = 0; r < roomCount; r++) {
            if ((rooms[r].capacity - rooms[r].currentOccupancy) < 2) continue;
            if (rooms[r].gender != students[i].gender) continue;
            int score = 20 + (rooms[r].capacity == students[i].preferredRoomType ? 10 : 0);
            if (score > bestScore) { bestScore = score; bestRoomIdx = r; }
        }
        if (bestRoomIdx != EMPTY_SLOT) {
            addOccupantToRoom(bestRoomIdx, students[i].studentID);
            addOccupantToRoom(bestRoomIdx, students[pIdx].studentID);
            students[i].assignedRoomNo = rooms[bestRoomIdx].roomNo;
            students[pIdx].assignedRoomNo = rooms[bestRoomIdx].roomNo;
            cout << "[Twist T2 Pair] " << students[i].name << " & " << students[pIdx].name
                 << " -> Room " << rooms[bestRoomIdx].roomNo << "\n";
        }
    }
    for (int i = 0; i < studentCount; i++) {
        if (students[i].assignedRoomNo == EMPTY_SLOT && isEligible(i)) {
            allocateRoom(students[i].studentID);
        }
    }
}

bool swapRooms(int id1, int id2) {
    int idx1 = findStudentIndex(id1), idx2 = findStudentIndex(id2);
    if (idx1 == EMPTY_SLOT || idx2 == EMPTY_SLOT) { cout << "[Error] Student ID not found.\n"; return false; }
    if (id1 == id2) { cout << "[Error] Same student.\n"; return false; }
    if (students[idx1].assignedRoomNo == EMPTY_SLOT || students[idx2].assignedRoomNo == EMPTY_SLOT) {
        cout << "[Error] Both students must have rooms to swap.\n"; return false;
    }
    if (students[idx1].gender != students[idx2].gender) {
        cout << "[Swap Cancelled] Boys and girls have separate rooms.\n"; return false;
    }
    int r1 = findRoomIndex(students[idx1].assignedRoomNo);
    int r2 = findRoomIndex(students[idx2].assignedRoomNo);
    removeOccupantFromRoom(r1, id1);
    removeOccupantFromRoom(r2, id2);
    addOccupantToRoom(r1, id2);
    addOccupantToRoom(r2, id1);
    int tmp = students[idx1].assignedRoomNo;
    students[idx1].assignedRoomNo = students[idx2].assignedRoomNo;
    students[idx2].assignedRoomNo = tmp;
    cout << "[Swapped] " << students[idx1].name << " <-> " << students[idx2].name << "\n";
    return true;
}

void addStudent() {
    if (studentCount >= MAX_STUDENTS) { cout << "[Error] Max limit reached.\n"; return; }
    Student s;
    cout << "Student ID: ";
    if (!(cin >> s.studentID) || s.studentID <= 0 || findStudentIndex(s.studentID) != EMPTY_SLOT) {
        clearInput(); cout << "[Error] Invalid or duplicate ID.\n"; return;
    }
    clearInput();
    cout << "Full Name: "; cin.getline(s.name, sizeof(s.name)); trimEnd(s.name);
    cout << "Gender (M/F): "; cin >> s.gender;
    if (s.gender == 'm') s.gender = 'M'; if (s.gender == 'f') s.gender = 'F';
    if (s.gender != 'M' && s.gender != 'F') { cout << "[Error] Use M or F.\n"; return; }
    cout << "Marks (0-100): "; cin >> s.marks;
    cout << "Year (1-4): "; cin >> s.academicYear;
    cout << "Department: "; cin >> s.department;
    cout << "Preferred Beds (1-4): "; cin >> s.preferredRoomType;
    cout << "Partner ID (-1 for none): "; cin >> s.preferredPartnerID;
    s.assignedRoomNo = EMPTY_SLOT;
    s.cgpa = 3.0f; strcpy(s.homeCity, "Unknown"); s.distanceKm = 0;
    s.financialNeed = false; strcpy(s.phone, "N/A");
    students[studentCount++] = s;
    cout << "[Added] " << s.name << " registered!\n";
}

void generateReport() {
    cout << "\n=== HOSTEL OCCUPANCY REPORT (P16 - TWIST T2) ===\n";
    for (int i = 0; i < roomCount; i++) {
        Room &r = rooms[i];
        cout << "Room " << setw(4) << r.roomNo << " | Floor " << r.floor
             << " | " << (r.gender == 'M' ? "Boys " : "Girls")
             << " | " << r.currentOccupancy << "/" << r.capacity << " | Beds: ";
        for (int b = 0; b < r.capacity; b++) cout << r.occupantIDs[b] << " ";
        cout << (r.currentOccupancy >= r.capacity ? "[FULL]" : "") << "\n";
    }
}
// -------------------- Helper & Search Functions --------------------

void clearInput() {
    cin.clear();
    cin.ignore(10000, '\n');
}

int findStudentIndex(int id) {
    if (id == EMPTY_SLOT) return EMPTY_SLOT;
    for (int i = 0; i < studentCount; i++) {
        if (students[i].studentID == id) return i;
    }
    return EMPTY_SLOT;
}

int findRoomIndex(int roomNo) {
    if (roomNo == EMPTY_SLOT) return EMPTY_SLOT;
    for (int i = 0; i < roomCount; i++) {
        if (rooms[i].roomNo == roomNo) return i;
    }
    return EMPTY_SLOT;
}

bool isEligible(int sIdx) {
    return students[sIdx].marks >= MIN_ELIGIBLE_MARKS; // > 80 marks (A2 rule)
}

// TWIST T2: True ONLY if A asked for B AND B asked for A (and both eligible & same gender)
bool isMutualPair(int sIdx) {
    int partnerID = students[sIdx].preferredPartnerID;
    if (partnerID == EMPTY_SLOT) return false;
    int pIdx = findStudentIndex(partnerID);
    if (pIdx == EMPTY_SLOT) return false;
    if (students[pIdx].preferredPartnerID != students[sIdx].studentID) return false;
    if (students[sIdx].gender != students[pIdx].gender) return false;
    return isEligible(sIdx) && isEligible(pIdx);
}

bool addOccupantToRoom(int roomIdx, int studentID) {
    for (int b = 0; b < rooms[roomIdx].capacity; b++) {
        if (rooms[roomIdx].occupantIDs[b] == EMPTY_SLOT) {
            rooms[roomIdx].occupantIDs[b] = studentID;
            rooms[roomIdx].currentOccupancy++;
            return true;
        }
    }
    return false;
}

void removeOccupantFromRoom(int roomIdx, int studentID) {
    for (int b = 0; b < MAX_BEDS; b++) {
        if (rooms[roomIdx].occupantIDs[b] == studentID) {
            rooms[roomIdx].occupantIDs[b] = EMPTY_SLOT;
            rooms[roomIdx].currentOccupancy--;
            return;
        }
    }
}

// -------------------- Save & Export JSON (Tier 2 Website) --------------------

void saveData() {
    ofstream rFile("rooms.txt");
    if (rFile.is_open()) {
        rFile << "# RoomNo Floor Gender Capacity CurrentOcc Occ1 Occ2 Occ3 Occ4\n";
        for (int i = 0; i < roomCount; i++) {
            Room &r = rooms[i];
            rFile << r.roomNo << " " << r.floor << " " << r.gender << " "
                  << r.capacity << " " << r.currentOccupancy;
            for (int b = 0; b < MAX_BEDS; b++) rFile << " " << r.occupantIDs[b];
            rFile << "\n";
        }
        rFile.close();
    }

    ofstream sFile("students.txt");
    if (sFile.is_open()) {
        sFile << "# ID|Name|Gender|Marks|Year|Dept|PrefType|PartnerID|AssignedRoom\n";
        for (int i = 0; i < studentCount; i++) {
            Student &s = students[i];
            sFile << s.studentID << "|" << s.name << "|" << s.gender << "|"
                  << s.marks << "|" << s.academicYear << "|" << s.department << "|"
                  << s.preferredRoomType << "|" << s.preferredPartnerID << "|"
                  << s.assignedRoomNo << "\n";
        }
        sFile.close();
    }
    cout << "[Saved] rooms.txt and students.txt updated.\n";
}

void exportJSON() {
    ofstream out("../Front end/data.json");
    if (!out.is_open()) {
        cout << "[Warning] Could not write ../Front end/data.json\n";
        return;
    }

    out << "{\n";
    out << "  \"twist\": \"T2 - Mutual Roommate Requests Get Priority\",\n";
    out << "  \"minEligibleMarks\": " << MIN_ELIGIBLE_MARKS << ",\n";

    out << "  \"rooms\": [\n";
    for (int i = 0; i < roomCount; i++) {
        Room &r = rooms[i];
        out << "    {\"roomNo\": " << r.roomNo
            << ", \"floor\": " << r.floor
            << ", \"gender\": \"" << r.gender << "\""
            << ", \"capacity\": " << r.capacity
            << ", \"currentOccupancy\": " << r.currentOccupancy
            << ", \"occupantIDs\": ["
            << r.occupantIDs[0] << ", " << r.occupantIDs[1] << ", "
            << r.occupantIDs[2] << ", " << r.occupantIDs[3] << "]}";
        if (i < roomCount - 1) out << ",";
        out << "\n";
    }
    out << "  ],\n";

    out << "  \"students\": [\n";
    for (int i = 0; i < studentCount; i++) {
        Student &s = students[i];
        out << "    {\"studentID\": " << s.studentID
            << ", \"name\": \"" << s.name << "\""
            << ", \"gender\": \"" << s.gender << "\""
            << ", \"marks\": " << s.marks
            << ", \"academicYear\": " << s.academicYear
            << ", \"department\": \"" << s.department << "\""
            << ", \"preferredRoomType\": " << s.preferredRoomType
            << ", \"preferredPartnerID\": " << s.preferredPartnerID
            << ", \"assignedRoomNo\": " << s.assignedRoomNo
            << ", \"isMutual\": " << (isMutualPair(i) ? "true" : "false")
            << ", \"isEligible\": " << (isEligible(i) ? "true" : "false")
            << "}";
        if (i < studentCount - 1) out << ",";
        out << "\n";
    }
    out << "  ]\n}\n";
    out.close();
    cout << "[Exported] ../Front end/data.json ready for website!\n";
}

// -------------------- Rules, Allocation, Swap & Report --------------------

bool checkConstraints(int sIdx, int rIdx) {
    if (sIdx < 0 || sIdx >= studentCount || rIdx < 0 || rIdx >= roomCount) return false;
    if (!isEligible(sIdx)) return false;
    if (rooms[rIdx].currentOccupancy >= rooms[rIdx].capacity) return false;
    if (students[sIdx].gender != rooms[rIdx].gender) return false;
    return true;
}

int allocateRoom(int studentID) {
    int sIdx = findStudentIndex(studentID);
    if (sIdx == EMPTY_SLOT) { cout << "[Error] Student not found.\n"; return EMPTY_SLOT; }
    if (students[sIdx].assignedRoomNo != EMPTY_SLOT) return students[sIdx].assignedRoomNo;
    if (!isEligible(sIdx)) {
        cout << "[Ineligible] " << students[sIdx].name << " needs > 80 marks.\n";
        return EMPTY_SLOT;
    }

    int bestRoomIdx = EMPTY_SLOT, maxScore = -1;
    bool mutual = isMutualPair(sIdx);
    int partnerID = students[sIdx].preferredPartnerID;

    for (int i = 0; i < roomCount; i++) {
        if (!checkConstraints(sIdx, i)) continue;
        int score = 0;
        if (rooms[i].capacity == students[sIdx].preferredRoomType) score += 10;
        if (mutual) {
            for (int b = 0; b < rooms[i].capacity; b++) {
                if (rooms[i].occupantIDs[b] == partnerID) { score += 20; break; }
            }
        }
        if (score > maxScore) { maxScore = score; bestRoomIdx = i; }
    }

    if (bestRoomIdx != EMPTY_SLOT) {
        addOccupantToRoom(bestRoomIdx, students[sIdx].studentID);
        students[sIdx].assignedRoomNo = rooms[bestRoomIdx].roomNo;
        cout << "[Assigned] " << students[sIdx].name << " -> Room " << rooms[bestRoomIdx].roomNo << "\n";
        return rooms[bestRoomIdx].roomNo;
    }
    cout << "[Waiting List] No suitable room left for " << students[sIdx].name << ".\n";
    return EMPTY_SLOT;
}

void autoAllocateAll() {
    cout << "\n--- Running Auto-Allocation (Twist T2: Mutual Pairs First) ---\n";
    for (int i = 0; i < studentCount; i++) {
        if (students[i].assignedRoomNo != EMPTY_SLOT || !isMutualPair(i)) continue;
        int pIdx = findStudentIndex(students[i].preferredPartnerID);
        if (pIdx == EMPTY_SLOT || students[pIdx].assignedRoomNo != EMPTY_SLOT) continue;

        int bestRoomIdx = EMPTY_SLOT, bestScore = -1;
        for (int r = 0; r < roomCount; r++) {
            if ((rooms[r].capacity - rooms[r].currentOccupancy) < 2) continue;
            if (rooms[r].gender != students[i].gender) continue;
            int score = 20 + (rooms[r].capacity == students[i].preferredRoomType ? 10 : 0);
            if (score > bestScore) { bestScore = score; bestRoomIdx = r; }
        }
        if (bestRoomIdx != EMPTY_SLOT) {
            addOccupantToRoom(bestRoomIdx, students[i].studentID);
            addOccupantToRoom(bestRoomIdx, students[pIdx].studentID);
            students[i].assignedRoomNo = rooms[bestRoomIdx].roomNo;
            students[pIdx].assignedRoomNo = rooms[bestRoomIdx].roomNo;
            cout << "[Twist T2 Pair] " << students[i].name << " & " << students[pIdx].name
                 << " -> Room " << rooms[bestRoomIdx].roomNo << "\n";
        }
    }
    for (int i = 0; i < studentCount; i++) {
        if (students[i].assignedRoomNo == EMPTY_SLOT && isEligible(i)) {
            allocateRoom(students[i].studentID);
        }
    }
}

bool swapRooms(int id1, int id2) {
    int idx1 = findStudentIndex(id1), idx2 = findStudentIndex(id2);
    if (idx1 == EMPTY_SLOT || idx2 == EMPTY_SLOT) { cout << "[Error] Student ID not found.\n"; return false; }
    if (id1 == id2) { cout << "[Error] Same student.\n"; return false; }
    if (students[idx1].assignedRoomNo == EMPTY_SLOT || students[idx2].assignedRoomNo == EMPTY_SLOT) {
        cout << "[Error] Both students must have rooms to swap.\n"; return false;
    }
    if (students[idx1].gender != students[idx2].gender) {
        cout << "[Swap Cancelled] Boys and girls have separate rooms.\n"; return false;
    }
    int r1 = findRoomIndex(students[idx1].assignedRoomNo);
    int r2 = findRoomIndex(students[idx2].assignedRoomNo);
    removeOccupantFromRoom(r1, id1);
    removeOccupantFromRoom(r2, id2);
    addOccupantToRoom(r1, id2);
    addOccupantToRoom(r2, id1);
    int tmp = students[idx1].assignedRoomNo;
    students[idx1].assignedRoomNo = students[idx2].assignedRoomNo;
    students[idx2].assignedRoomNo = tmp;
    cout << "[Swapped] " << students[idx1].name << " <-> " << students[idx2].name << "\n";
    return true;
}

void addStudent() {
    if (studentCount >= MAX_STUDENTS) { cout << "[Error] Max limit reached.\n"; return; }
    Student s;
    cout << "Student ID: ";
    if (!(cin >> s.studentID) || s.studentID <= 0 || findStudentIndex(s.studentID) != EMPTY_SLOT) {
        clearInput(); cout << "[Error] Invalid or duplicate ID.\n"; return;
    }
    clearInput();
    cout << "Full Name: "; cin.getline(s.name, sizeof(s.name)); trimEnd(s.name);
    cout << "Gender (M/F): "; cin >> s.gender;
    if (s.gender == 'm') s.gender = 'M'; if (s.gender == 'f') s.gender = 'F';
    if (s.gender != 'M' && s.gender != 'F') { cout << "[Error] Use M or F.\n"; return; }
    cout << "Marks (0-100): "; cin >> s.marks;
    cout << "Year (1-4): "; cin >> s.academicYear;
    cout << "Department: "; cin >> s.department;
    cout << "Preferred Beds (1-4): "; cin >> s.preferredRoomType;
    cout << "Partner ID (-1 for none): "; cin >> s.preferredPartnerID;
    s.assignedRoomNo = EMPTY_SLOT;
    s.cgpa = 3.0f; strcpy(s.homeCity, "Unknown"); s.distanceKm = 0;
    s.financialNeed = false; strcpy(s.phone, "N/A");
    students[studentCount++] = s;
    cout << "[Added] " << s.name << " registered!\n";
}

void generateReport() {
    cout << "\n=== HOSTEL OCCUPANCY REPORT (P16 - TWIST T2) ===\n";
    for (int i = 0; i < roomCount; i++) {
        Room &r = rooms[i];
        cout << "Room " << setw(4) << r.roomNo << " | Floor " << r.floor
             << " | " << (r.gender == 'M' ? "Boys " : "Girls")
             << " | " << r.currentOccupancy << "/" << r.capacity << " | Beds: ";
        for (int b = 0; b < r.capacity; b++) cout << r.occupantIDs[b] << " ";
        cout << (r.currentOccupancy >= r.capacity ? "[FULL]" : "") << "\n";
    }
}
int main() {
    loadData();
    exportJSON();

    int choice = -1;
    while (choice != 0) {
        cout << "\n=== P16 Hostel Room Allocation (Twist T2) ===\n";
        cout << "1. Show Occupancy Report\n";
        cout << "2. Add New Student\n";
        cout << "3. Auto-Allocate All (Mutual Pairs First)\n";
        cout << "4. Allocate One Student by ID\n";
        cout << "5. Swap Two Students' Rooms\n";
        cout << "6. Save & Export Website Data (data.json)\n";
        cout << "0. Save & Exit\n";
        cout << "Choose option: ";

        if (!(cin >> choice)) { clearInput(); continue; }
        switch (choice) {
            case 1: generateReport(); break;
            case 2: addStudent(); saveData(); exportJSON(); break;
            case 3: autoAllocateAll(); saveData(); exportJSON(); break;
            case 4: {
                int id; cout << "Student ID: ";
                if (cin >> id) { allocateRoom(id); saveData(); exportJSON(); }
                else clearInput();
                break;
            }
            case 5: {
                int id1, id2;
                cout << "First Student ID: "; cin >> id1;
                cout << "Second Student ID: "; cin >> id2;
                if (swapRooms(id1, id2)) { saveData(); exportJSON(); }
                break;
            }
            case 6: saveData(); exportJSON(); break;
            case 0: saveData(); exportJSON(); cout << "Goodbye!\n"; break;
            default: cout << "Invalid choice.\n";
        }
    }
    return 0;
}