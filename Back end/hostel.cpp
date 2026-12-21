// P16 - Hostel Room Allocation System (procedural C++: structs, arrays, files)
// Greedy allocation: Pass 1 places mutual-request pairs (T2), Pass 2 places the rest by score.
#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <iomanip>
using namespace std;

const int MAX_STUDENTS = 200;
const int MAX_ROOMS = 50;
const int DEFAULT_ROOMS = 9;   // used only when rooms.txt does not exist yet
const int NONE = -1;

// Ranking weights live here so the warden can change them in one place.
const float W_CGPA = 0.50f;
const float W_DIST = 0.25f;
const float W_NEED = 0.25f;

struct Student {
    int id;
    string name;
    char gender;        // 'M' or 'F'
    float cgpa;         // 0.0 - 4.0
    float distanceKm;
    int needLevel;      // 1 - 5
    int prefId;         // requested roommate, 0 = none
    int year;           // 1 - 4 (T1: same-year roommates)
    string dept;        // department (T3: reserved floors)
    float score;
    int roomNo;         // NONE = not placed
    bool left;
};

struct Room {
    int roomNo;
    int capacity;       // 1, 2 or 3
    int occupants[3];   // indexes into students[]
    int count;
    char gender;        // 'M', 'F' or ' ' when empty
};

Student students[MAX_STUDENTS];
int studentCount = 0;
Room rooms[MAX_ROOMS];
int roomCount = 0;

// Waiting list: circular queue of student indexes
int waitQ[MAX_STUDENTS];
int qFront = 0;
int qSize = 0;

// T3: floorOwner[f] is the department that owns floor f ("" = not reserved)
string floorOwner[10];

// T4: pairs of student IDs who must never share a room
int conflictA[200];
int conflictB[200];
int conflictCount = 0;

bool allocated = false;

void exportReportJson();   // forward declaration for Tier 2 JSON report export

// ---------- small helpers ----------

string nextField(string &line) {            // cuts one '|' separated field off the line
    size_t pos = line.find('|');
    string f;
    if (pos == string::npos) { f = line; line = ""; }
    else { f = line.substr(0, pos); line = line.substr(pos + 1); }
    return f;
}

void stripCR(string &line) {                // files made on Windows end lines with \r
    if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
}

int readInt(const string &prompt, int lo, int hi) {   // input validation loop
    int v;
    while (true) {
        cout << prompt;
        if (cin >> v && v >= lo && v <= hi) { cin.ignore(1000, '\n'); return v; }
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "Please enter a whole number from " << lo << " to " << hi << ".\n";
    }
}

int findStudentById(int id) {
    for (int i = 0; i < studentCount; i++)
        if (students[i].id == id) return i;
    return NONE;
}

int findRoomIndexByNo(int roomNo) {
    for (int r = 0; r < roomCount; r++)
        if (rooms[r].roomNo == roomNo) return r;
    return NONE;
}

void enqueue(int studentIdx) {
    waitQ[(qFront + qSize) % MAX_STUDENTS] = studentIdx;
    qSize++;
}

// ---------- loading ----------

void generateRooms(int n) {                 // random 1, 2 or 3 beds per room
    ofstream out("rooms.txt");
    for (int i = 0; i < n; i++)
        out << ((i / 3 + 1) * 100 + i % 3 + 1) << "|" << (rand() % 3 + 1) << "\n";
}

bool loadRooms() {
    ifstream in("rooms.txt");
    if (!in) {
        generateRooms(DEFAULT_ROOMS);
        in.clear();
        in.open("rooms.txt");
        if (!in) return false;
    }
    string line;
    roomCount = 0;
    while (getline(in, line) && roomCount < MAX_ROOMS) {
        if (line.empty()) continue;
        int no = atoi(nextField(line).c_str());
        int cap = atoi(nextField(line).c_str());
        if (cap < 1 || cap > 3) {
            cout << "Skipped room " << no << ": capacity must be 1, 2 or 3.\n";
            continue;
        }
        Room &r = rooms[roomCount++];
        r.roomNo = no;
        r.capacity = cap;
        r.count = 0;
        r.gender = ' ';
        for (int k = 0; k < 3; k++) r.occupants[k] = NONE;
    }
    return roomCount > 0;
}

bool validStudent(const Student &s, string &why) {
    if (s.id <= 0) { why = "ID must be positive"; return false; }
    if (findStudentById(s.id) != NONE) { why = "duplicate ID"; return false; }
    if (s.gender != 'M' && s.gender != 'F') { why = "gender must be M or F"; return false; }
    if (s.cgpa < 0.0f || s.cgpa > 4.0f) { why = "CGPA must be between 0 and 4"; return false; }
    if (s.distanceKm < 0.0f) { why = "distance cannot be negative"; return false; }
    if (s.needLevel < 1 || s.needLevel > 5) { why = "need level must be 1 to 5"; return false; }
    if (s.year < 1 || s.year > 4) { why = "year must be 1 to 4"; return false; }
    if (s.dept.empty()) { why = "department is missing"; return false; }
    return true;
}

bool loadStudents() {
    ifstream in("students.txt");
    if (!in) return false;
    string line;
    int lineNo = 0;
    studentCount = 0;
    while (getline(in, line) && studentCount < MAX_STUDENTS) {
        lineNo++;
        stripCR(line);
        if (line.empty()) continue;
        Student s;
        s.id = atoi(nextField(line).c_str());
        s.name = nextField(line);
        string g = nextField(line);
        s.gender = g.empty() ? '?' : g[0];
        s.cgpa = (float)atof(nextField(line).c_str());
        s.distanceKm = (float)atof(nextField(line).c_str());
        s.needLevel = atoi(nextField(line).c_str());
        s.prefId = atoi(nextField(line).c_str());
        s.year = atoi(nextField(line).c_str());
        s.dept = nextField(line);
        s.score = 0;
        s.roomNo = NONE;
        s.left = false;
        string why;
        if (!validStudent(s, why)) {
            cout << "Rejected line " << lineNo << ": " << why << ".\n";
            continue;
        }
        students[studentCount++] = s;
    }
    return studentCount > 0;
}

// T3: floors.txt lines look like  floor|department
void loadFloors() {
    for (int f = 0; f < 10; f++) floorOwner[f] = "";
    ifstream in("floors.txt");
    if (!in) return;
    string line;
    while (getline(in, line)) {
        stripCR(line);
        if (line.empty()) continue;
        int f = atoi(nextField(line).c_str());
        if (f >= 0 && f <= 9) floorOwner[f] = nextField(line);
    }
}

// T4: conflicts.txt lines look like  idA|idB
void loadConflicts() {
    ifstream in("conflicts.txt");
    if (!in) return;
    string line;
    while (getline(in, line) && conflictCount < 200) {
        stripCR(line);
        if (line.empty()) continue;
        conflictA[conflictCount] = atoi(nextField(line).c_str());
        conflictB[conflictCount] = atoi(nextField(line).c_str());
        conflictCount++;
    }
}

bool inConflict(int idX, int idY) {
    for (int k = 0; k < conflictCount; k++)
        if ((conflictA[k] == idX && conflictB[k] == idY) || (conflictA[k] == idY && conflictB[k] == idX))
            return true;
    return false;
}

// ---------- scoring and ranking ----------

void calcAllScores() {
    float maxDist = 0;
    for (int i = 0; i < studentCount; i++)
        if (students[i].distanceKm > maxDist) maxDist = students[i].distanceKm;
    for (int i = 0; i < studentCount; i++) {
        Student &s = students[i];
        float distPart = (maxDist > 0) ? s.distanceKm / maxDist : 0;
        s.score = 100.0f * (W_CGPA * s.cgpa / 4.0f + W_DIST * distPart + W_NEED * s.needLevel / 5.0f);
    }
}

// true if student a must be placed before student b
bool ranksBefore(int a, int b) {
    const Student &x = students[a];
    const Student &y = students[b];
    if (x.score != y.score) return x.score > y.score;
    if (x.needLevel != y.needLevel) return x.needLevel > y.needLevel;
    if (x.distanceKm != y.distanceKm) return x.distanceKm > y.distanceKm;
    return x.id < y.id;
}

void sortByScore(int order[]) {             // insertion sort on an index array
    for (int i = 0; i < studentCount; i++) order[i] = i;
    for (int i = 1; i < studentCount; i++) {
        int cur = order[i];
        int k = i - 1;
        while (k >= 0 && ranksBefore(cur, order[k])) {
            order[k + 1] = order[k];
            k--;
        }
        order[k + 1] = cur;
    }
}

// ---------- T2: mutual pairs ----------

// T2 + T1 + T4: A names B, B names A, same gender, same year, and not on the conflict list.
bool isValidPair(int i, int j) {
    if (students[i].prefId != students[j].id || students[j].prefId != students[i].id) return false;
    if (students[i].gender != students[j].gender) return false;
    if (students[i].year != students[j].year) return false;
    if (inConflict(students[i].id, students[j].id)) return false;
    return true;
}

// Each valid pair is reported once.
int findMutualPairs(int pairA[], int pairB[]) {
    int n = 0;
    for (int i = 0; i < studentCount; i++) {
        if (students[i].left || students[i].prefId == 0) continue;
        int j = findStudentById(students[i].prefId);
        if (j == NONE || j <= i) continue;
        if (students[j].left) continue;
        if (isValidPair(i, j)) {
            pairA[n] = i;
            pairB[n] = j;
            n++;
        }
    }
    return n;
}

float pairScore(int a, int b) {             // assumption: a pair is ranked by the average of both scores
    return (students[a].score + students[b].score) / 2.0f;
}

// ---------- room search and placing ----------

// T3: a department with reserved floors may only use those floors;
// a department with none may only use floors nobody has reserved.
bool floorAllowed(const Student &st, int floor) {
    if (floor < 0 || floor > 9) return false;
    bool deptHasFloor = false;
    for (int f = 0; f < 10; f++)
        if (floorOwner[f] == st.dept) deptHasFloor = true;
    if (deptHasFloor) return floorOwner[floor] == st.dept;
    return floorOwner[floor] == "";
}

// Can student i be placed in room r? Checks floor (T3), gender, year (T1) and conflicts (T4).
bool canShare(int i, int r) {
    if (!floorAllowed(students[i], rooms[r].roomNo / 100)) return false;
    for (int m = 0; m < rooms[r].count; m++) {
        const Student &o = students[rooms[r].occupants[m]];
        if (o.gender != students[i].gender) return false;
        if (o.year != students[i].year) return false;
        if (inConflict(o.id, students[i].id)) return false;
    }
    return true;
}

// Best fit: the room with the fewest free beds that still fits everyone and passes canShare.
// b == NONE means one student, otherwise the pair (a, b).
int findRoomFor(int a, int b) {
    int beds = (b == NONE) ? 1 : 2;
    int best = NONE;
    for (int r = 0; r < roomCount; r++) {
        int freeBeds = rooms[r].capacity - rooms[r].count;
        if (freeBeds < beds) continue;
        if (!canShare(a, r)) continue;
        if (b != NONE && !canShare(b, r)) continue;
        if (best == NONE) { best = r; continue; }
        int bestFree = rooms[best].capacity - rooms[best].count;
        if (freeBeds < bestFree || (freeBeds == bestFree && rooms[r].capacity < rooms[best].capacity))
            best = r;
    }
    return best;
}

void placeInRoom(int studentIdx, int r) {
    rooms[r].occupants[rooms[r].count] = studentIdx;
    rooms[r].count++;
    rooms[r].gender = students[studentIdx].gender;
    students[studentIdx].roomNo = rooms[r].roomNo;
}

void allocatePairs() {                      // Pass 1
    int pa[MAX_STUDENTS], pb[MAX_STUDENTS];
    int n = findMutualPairs(pa, pb);
    for (int i = 1; i < n; i++) {           // best pair first
        int a = pa[i], b = pb[i];
        float sc = pairScore(a, b);
        int k = i - 1;
        while (k >= 0 && pairScore(pa[k], pb[k]) < sc) {
            pa[k + 1] = pa[k];
            pb[k + 1] = pb[k];
            k--;
        }
        pa[k + 1] = a;
        pb[k + 1] = b;
    }
    for (int i = 0; i < n; i++) {
        int r = findRoomFor(pa[i], pb[i]);
        if (r == NONE) continue;            // no room fits two: they fall through to Pass 2
        placeInRoom(pa[i], r);
        placeInRoom(pb[i], r);
        cout << "Pair placed together: " << students[pa[i]].name << " + " << students[pb[i]].name
             << " in room " << rooms[r].roomNo << "\n";
    }
}

void allocateRest() {                       // Pass 2
    int order[MAX_STUDENTS];
    sortByScore(order);
    for (int k = 0; k < studentCount; k++) {
        int i = order[k];
        if (students[i].roomNo != NONE || students[i].left) continue;
        int r = NONE;
        int p = (students[i].prefId == 0) ? NONE : findStudentById(students[i].prefId);
        if (p != NONE && students[p].roomNo != NONE && students[p].gender == students[i].gender) {
            int pr = findRoomIndexByNo(students[p].roomNo);
            if (rooms[pr].count < rooms[pr].capacity && canShare(i, pr)) r = pr;   // sit beside the requested roommate
        }
        if (r == NONE) r = findRoomFor(i, NONE);
        if (r != NONE) placeInRoom(i, r);
        else enqueue(i);                                          // no bed left: waiting list
    }
}

void runAllocation() {
    if (allocated) { cout << "Allocation has already been done.\n"; return; }
    calcAllScores();
    allocatePairs();
    allocateRest();
    allocated = true;
    cout << "Allocation complete.\n";
    exportReportJson();
}

// ---------- leaving and refilling ----------

void fillFromWaitQ() {
    int keep[MAX_STUDENTS];
    int kept = 0;
    for (int k = 0; k < qSize; k++) {
        int i = waitQ[(qFront + k) % MAX_STUDENTS];
        if (students[i].left) continue;
        int r = findRoomFor(i, NONE);
        if (r != NONE) {
            placeInRoom(i, r);
            cout << students[i].name << " moved from the waiting list to room " << rooms[r].roomNo << ".\n";
        } else {
            keep[kept++] = i;
        }
    }
    qFront = 0;
    qSize = 0;
    for (int k = 0; k < kept; k++) enqueue(keep[k]);
}

void vacate(int id) {
    int i = findStudentById(id);
    if (i == NONE) { cout << "No student with that ID.\n"; return; }
    if (students[i].left) { cout << "That student has already left.\n"; return; }
    students[i].left = true;
    if (students[i].roomNo == NONE) {
        cout << students[i].name << " was on the waiting list and has been removed.\n";
        exportReportJson();
        return;
    }
    int r = findRoomIndexByNo(students[i].roomNo);
    int tmp[3];
    int k = 0;
    for (int m = 0; m < rooms[r].count; m++)
        if (rooms[r].occupants[m] != i) tmp[k++] = rooms[r].occupants[m];
    for (int m = 0; m < 3; m++) rooms[r].occupants[m] = (m < k) ? tmp[m] : NONE;
    rooms[r].count = k;
    if (k == 0) rooms[r].gender = ' ';
    students[i].roomNo = NONE;
    cout << students[i].name << " left room " << rooms[r].roomNo << ".\n";
    fillFromWaitQ();
    exportReportJson();
}

// ---------- room swapping ----------

// Explains why studentIdx cannot move into roomIdx after leavingStudentIdx leaves it.
// Returns "" (empty string) when the move is valid. Does not modify any data.
string checkMoveIntoRoom(int studentIdx, int roomIdx, int leavingStudentIdx) {
    const Student &s = students[studentIdx];
    int floorNo = rooms[roomIdx].roomNo / 100;
    if (!floorAllowed(s, floorNo))
        return "violates T3 reserved floor rule (floor " + to_string(floorNo) + " is not allowed for " + s.dept + ")";
    for (int m = 0; m < rooms[roomIdx].count; m++) {
        int occIdx = rooms[roomIdx].occupants[m];
        if (occIdx == leavingStudentIdx) continue;   // this student is swapping out
        const Student &o = students[occIdx];
        if (o.gender != s.gender)
            return "violates gender rule (conflicts with " + o.name + ")";
        if (o.year != s.year)
            return "violates T1 same-year rule (roommate " + o.name + " is year " + to_string(o.year) + ")";
        if (inConflict(o.id, s.id))
            return "violates T4 conflict rule (conflict with " + o.name + ")";
    }
    return "";
}

// Swaps the rooms of two allocated students only if both new assignments are valid.
// All checks run before any array is changed, so a failed swap leaves no partial state.
void swapRooms(int idA, int idB) {
    int idxA = findStudentById(idA);
    int idxB = findStudentById(idB);
    if (idxA == NONE || idxB == NONE) {
        cout << "Swap cancelled: one or both student IDs were not found.\n";
        return;
    }
    if (idxA == idxB) {
        cout << "Swap cancelled: cannot swap a student with themselves.\n";
        return;
    }
    if (students[idxA].left || students[idxB].left) {
        cout << "Swap cancelled: both students must still be in the hostel.\n";
        return;
    }
    if (students[idxA].roomNo == NONE || students[idxB].roomNo == NONE) {
        cout << "Swap cancelled: both students must currently have a room.\n";
        return;
    }

    int rA = findRoomIndexByNo(students[idxA].roomNo);
    int rB = findRoomIndexByNo(students[idxB].roomNo);
    if (rA == NONE || rB == NONE) {
        cout << "Swap cancelled: room record not found.\n";
        return;
    }
    if (rA == rB) {
        cout << "Swap cancelled: both students are already in room " << rooms[rA].roomNo << ".\n";
        return;
    }
    if (rooms[rA].count < 1 || rooms[rA].count > rooms[rA].capacity ||
        rooms[rB].count < 1 || rooms[rB].count > rooms[rB].capacity) {
        cout << "Swap cancelled: room capacity check failed.\n";
        return;
    }

    int posA = NONE, posB = NONE;
    for (int m = 0; m < rooms[rA].count; m++)
        if (rooms[rA].occupants[m] == idxA) posA = m;
    for (int m = 0; m < rooms[rB].count; m++)
        if (rooms[rB].occupants[m] == idxB) posB = m;
    if (posA == NONE || posB == NONE) {
        cout << "Swap cancelled: occupant slot mismatch.\n";
        return;
    }

    // Validate both directions BEFORE making any changes.
    string whyA = checkMoveIntoRoom(idxA, rB, idxB);
    if (!whyA.empty()) {
        cout << "Swap cancelled: " << students[idxA].name << " cannot move to room "
             << rooms[rB].roomNo << " - " << whyA << ".\n";
        return;
    }
    string whyB = checkMoveIntoRoom(idxB, rA, idxA);
    if (!whyB.empty()) {
        cout << "Swap cancelled: " << students[idxB].name << " cannot move to room "
             << rooms[rA].roomNo << " - " << whyB << ".\n";
        return;
    }

    // Both assignments are valid: perform the swap cleanly in one step.
    rooms[rA].occupants[posA] = idxB;
    rooms[rB].occupants[posB] = idxA;
    int oldRoomA = rooms[rA].roomNo;
    int oldRoomB = rooms[rB].roomNo;
    students[idxA].roomNo = oldRoomB;
    students[idxB].roomNo = oldRoomA;
    rooms[rA].gender = students[rooms[rA].occupants[0]].gender;
    rooms[rB].gender = students[rooms[rB].occupants[0]].gender;

    cout << "Swap complete: " << students[idxA].name << " moved to room " << oldRoomB
         << ", " << students[idxB].name << " moved to room " << oldRoomA << ".\n";
    exportReportJson();
}

// ---------- files out / in ----------

void saveData() {
    ofstream out("allocation.txt");
    for (int i = 0; i < studentCount; i++) {
        out << students[i].id << "|" << students[i].roomNo << "|";
        if (students[i].left) out << "LEFT";
        else if (students[i].roomNo != NONE) out << "ALLOCATED";
        else out << "WAITING";
        out << "\n";
    }
    cout << "Saved to allocation.txt\n";
    exportReportJson();
}

bool loadAllocation() {                     // so the data survives a restart
    ifstream in("allocation.txt");
    if (!in) return false;
    string line;
    bool any = false;
    while (getline(in, line)) {
        if (line.empty()) continue;
        int id = atoi(nextField(line).c_str());
        int roomNo = atoi(nextField(line).c_str());
        string status = nextField(line);
        int i = findStudentById(id);
        if (i == NONE) continue;
        any = true;
        if (status == "LEFT") { students[i].left = true; continue; }
        int r = (status == "ALLOCATED") ? findRoomIndexByNo(roomNo) : NONE;
        if (r != NONE && rooms[r].count < rooms[r].capacity) placeInRoom(i, r);
        else enqueue(i);
    }
    return any;
}

// ---------- reports ----------

void printReport() {
    cout << "\n=== OCCUPANCY REPORT ===\n";
    int beds = 0, used = 0;
    for (int r = 0; r < roomCount; r++) {
        beds += rooms[r].capacity;
        used += rooms[r].count;
        cout << "Room " << rooms[r].roomNo << " (" << rooms[r].capacity << " bed, "
             << (rooms[r].gender == ' ' ? '-' : rooms[r].gender) << "): ";
        if (rooms[r].count == 0) cout << "empty";
        for (int m = 0; m < rooms[r].count; m++) {
            if (m > 0) cout << ", ";
            const Student &o = students[rooms[r].occupants[m]];
            cout << o.name << " [Y" << o.year << " " << o.dept << "]";
        }
        cout << "\n";
    }
    cout << "Beds used: " << used << " of " << beds << "\n";
    cout << "Waiting list: ";
    bool any = false;
    for (int k = 0; k < qSize; k++) {
        int i = waitQ[(qFront + k) % MAX_STUDENTS];
        if (students[i].left) continue;
        if (any) cout << ", ";
        cout << students[i].name;
        any = true;
    }
    if (!any) cout << "none";
    cout << "\n";
}

void showRequests() {
    int pa[MAX_STUDENTS], pb[MAX_STUDENTS];
    int n = findMutualPairs(pa, pb);
    cout << "\nMutual requests (placed first): " << n << "\n";
    for (int i = 0; i < n; i++)
        cout << "  " << students[pa[i]].name << " <-> " << students[pb[i]].name << "\n";
    cout << "Requests that do not count as mutual (one-sided, different gender or year, or on the conflict list):\n";
    for (int i = 0; i < studentCount; i++) {
        if (students[i].prefId == 0) continue;
        int j = findStudentById(students[i].prefId);
        bool mutual = (j != NONE && isValidPair(i, j));
        if (!mutual) cout << "  " << students[i].name << " -> student " << students[i].prefId << "\n";
    }
}

void lookupStudent(int id) {
    int i = findStudentById(id);
    if (i == NONE) { cout << "No student with that ID.\n"; return; }
    const Student &s = students[i];
    cout << s.name << " (" << s.gender << "), CGPA " << s.cgpa << ", " << s.distanceKm
         << " km, need " << s.needLevel << ", year " << s.year << " " << s.dept << ", score " << fixed << setprecision(1) << s.score << "\n";
    if (s.left) cout << "Status: left the hostel\n";
    else if (s.roomNo != NONE) cout << "Room: " << s.roomNo << "\n";
    else cout << "Status: waiting list / not yet allocated\n";
}

// ---------- Tier 2 JSON report export ----------

string jsonEscape(const string &s) {        // escapes quotes and backslashes for valid JSON
    string out;
    for (size_t i = 0; i < s.size(); i++) {
        char c = s[i];
        if (c == '"' || c == '\\') { out += '\\'; out += c; }
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "";
        else if (c == '\t') out += "\\t";
        else out += c;
    }
    return out;
}

void exportReportJson() {
    string path = "../Front end/data.json";
    ofstream out(path.c_str());
    if (!out) {
        path = "data.json";
        out.open(path.c_str());
    }
    if (!out) {
        cout << "Could not write JSON report.\n";
        return;
    }

    int allocatedCount = 0, waitingCount = 0, leftCount = 0;
    for (int i = 0; i < studentCount; i++) {
        if (students[i].left) leftCount++;
        else if (students[i].roomNo != NONE) allocatedCount++;
        else waitingCount++;
    }

    int totalBeds = 0, usedBeds = 0;
    for (int r = 0; r < roomCount; r++) {
        totalBeds += rooms[r].capacity;
        usedBeds += rooms[r].count;
    }

    int pa[MAX_STUDENTS], pb[MAX_STUDENTS];
    int pairCount = findMutualPairs(pa, pb);

    out << "{\n";
    out << "  \"title\": \"P16 - Hostel Room Allocation System\",\n";
    out << "  \"allocated\": " << (allocated ? "true" : "false") << ",\n";
    out << "  \"weights\": { \"cgpa\": " << W_CGPA << ", \"distance\": " << W_DIST << ", \"need\": " << W_NEED << " },\n";
    out << "  \"stats\": {\n";
    out << "    \"totalStudents\": " << studentCount << ",\n";
    out << "    \"allocatedCount\": " << allocatedCount << ",\n";
    out << "    \"waitingCount\": " << waitingCount << ",\n";
    out << "    \"leftCount\": " << leftCount << ",\n";
    out << "    \"totalRooms\": " << roomCount << ",\n";
    out << "    \"totalBeds\": " << totalBeds << ",\n";
    out << "    \"usedBeds\": " << usedBeds << ",\n";
    out << "    \"mutualPairs\": " << pairCount << ",\n";
    out << "    \"conflictCount\": " << conflictCount << "\n";
    out << "  },\n";

    // Floors (T3)
    out << "  \"floors\": [\n";
    bool firstFloor = true;
    for (int f = 0; f < 10; f++) {
        if (floorOwner[f].empty()) continue;
        if (!firstFloor) out << ",\n";
        firstFloor = false;
        out << "    { \"floor\": " << f << ", \"department\": \"" << jsonEscape(floorOwner[f]) << "\" }";
    }
    out << "\n  ],\n";

    // Conflicts (T4)
    out << "  \"conflicts\": [\n";
    for (int k = 0; k < conflictCount; k++) {
        if (k > 0) out << ",\n";
        out << "    { \"idA\": " << conflictA[k] << ", \"idB\": " << conflictB[k] << " }";
    }
    out << "\n  ],\n";

    // Valid mutual pairs (T2)
    out << "  \"mutualPairs\": [\n";
    for (int i = 0; i < pairCount; i++) {
        const Student &a = students[pa[i]];
        const Student &b = students[pb[i]];
        bool sameRoom = (a.roomNo != NONE && a.roomNo == b.roomNo);
        if (i > 0) out << ",\n";
        out << "    { \"idA\": " << a.id << ", \"nameA\": \"" << jsonEscape(a.name) << "\", "
            << "\"idB\": " << b.id << ", \"nameB\": \"" << jsonEscape(b.name) << "\", "
            << "\"sameRoom\": " << (sameRoom ? "true" : "false") << ", \"roomNo\": " << (sameRoom ? a.roomNo : NONE) << " }";
    }
    out << "\n  ],\n";

    // Rooms
    out << "  \"rooms\": [\n";
    for (int r = 0; r < roomCount; r++) {
        int floorNo = rooms[r].roomNo / 100;
        string dept = (floorNo >= 0 && floorNo <= 9) ? floorOwner[floorNo] : "";
        string g = (rooms[r].gender == ' ') ? "-" : string(1, rooms[r].gender);
        if (r > 0) out << ",\n";
        out << "    {\n";
        out << "      \"roomNo\": " << rooms[r].roomNo << ",\n";
        out << "      \"floor\": " << floorNo << ",\n";
        out << "      \"department\": \"" << jsonEscape(dept) << "\",\n";
        out << "      \"capacity\": " << rooms[r].capacity << ",\n";
        out << "      \"count\": " << rooms[r].count << ",\n";
        out << "      \"gender\": \"" << g << "\",\n";
        out << "      \"occupants\": [";
        for (int m = 0; m < rooms[r].count; m++) {
            const Student &o = students[rooms[r].occupants[m]];
            if (m > 0) out << ", ";
            out << "{ \"id\": " << o.id << ", \"name\": \"" << jsonEscape(o.name) << "\", "
                << "\"year\": " << o.year << ", \"dept\": \"" << jsonEscape(o.dept) << "\", "
                << "\"gender\": \"" << o.gender << "\", \"score\": " << fixed << setprecision(1) << o.score << " }";
        }
        out << "]\n    }";
    }
    out << "\n  ],\n";

    // Students
    out << "  \"students\": [\n";
    for (int i = 0; i < studentCount; i++) {
        const Student &s = students[i];
        string status = s.left ? "LEFT" : (s.roomNo != NONE ? "ALLOCATED" : "WAITING");
        if (i > 0) out << ",\n";
        out << "    { \"id\": " << s.id
            << ", \"name\": \"" << jsonEscape(s.name) << "\""
            << ", \"gender\": \"" << s.gender << "\""
            << ", \"cgpa\": " << fixed << setprecision(2) << s.cgpa
            << ", \"distanceKm\": " << fixed << setprecision(0) << s.distanceKm
            << ", \"needLevel\": " << s.needLevel
            << ", \"prefId\": " << s.prefId
            << ", \"year\": " << s.year
            << ", \"dept\": \"" << jsonEscape(s.dept) << "\""
            << ", \"score\": " << fixed << setprecision(1) << s.score
            << ", \"roomNo\": " << s.roomNo
            << ", \"status\": \"" << status << "\" }";
    }
    out << "\n  ]\n";
    out << "}\n";
    out.close();
    cout << "Exported JSON report to " << path << "\n";
}

// ---------- main menu ----------

int main() {
    srand((unsigned)time(NULL));
    if (!loadRooms()) { cout << "Could not load rooms.\n"; return 1; }
    if (!loadStudents()) { cout << "Could not load students.txt\n"; return 1; }
    loadFloors();
    loadConflicts();
    calcAllScores();
    allocated = loadAllocation();
    cout << "Loaded " << studentCount << " students and " << roomCount << " rooms.\n";

    int choice = -1;
    while (choice != 0) {
        cout << "\n--- Hostel Room Allocation ---\n"
             << "1. Run allocation\n2. Show occupancy report\n3. Student leaves\n"
             << "4. Show roommate requests\n5. Look up a student\n6. Swap two students' rooms\n0. Save and exit\n";
        choice = readInt("Choice: ", 0, 6);
        if (choice == 1) runAllocation();
        else if (choice == 2) printReport();
        else if (choice == 3) vacate(readInt("Student ID: ", 1, 999999));
        else if (choice == 4) showRequests();
        else if (choice == 5) lookupStudent(readInt("Student ID: ", 1, 999999));
        else if (choice == 6) {
            int idA = readInt("First student ID: ", 1, 999999);
            int idB = readInt("Second student ID: ", 1, 999999);
            swapRooms(idA, idB);
        }
    }
    saveData();
    return 0;
}
