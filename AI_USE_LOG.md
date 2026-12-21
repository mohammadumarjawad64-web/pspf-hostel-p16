# AI Use Log — P16: Hostel Room Allocation System

## Purpose
This log documents how AI tools were used in this project for academic integrity transparency.

## Entries

### 1. Original C++ Implementation (`Back end/hostel.cpp`)
- **Tool/Assistance:** AI-generated procedural C++ implementation.
- **Details:** The supplied `hostel.cpp` (using global arrays, `struct`, `ifstream`/`ofstream`, two-pass allocation, ranking weights `50% CGPA / 25% Distance / 25% Need`, tie-break order `score -> needLevel -> distanceKm -> id`, and twists T1–T4) was generated with AI assistance prior to integrating it into this repository.
- **Authorship Note:** Not authored by the integrating assistant; retained verbatim as the source of truth for the core allocation algorithm.

### 2. Repository Integration, Tier 2 JSON Export & Website Simplification
- **Tool/Assistance:** AI coding assistant (Antigravity).
- **Date:** 2026-12-21
- **What was done:**
  - Replaced the previous backend files (`main.cpp`, incompatible `rooms.txt`, old `students.txt`) with the supplied `hostel.cpp`, `students.txt`, `floors.txt`, and `conflicts.txt`.
  - Added `jsonEscape()` and `exportReportJson()` (procedural C++ using `ofstream` and global arrays) to `Back end/hostel.cpp` so the program exports `Front end/data.json` without changing the core allocation algorithm.
  - Simplified `Front end/index.html`, `Front end/style.css`, and `Front end/app.js` into a plain Tier 2 report viewer with beginner-friendly JavaScript comments explaining each part for viva preparation.
  - Compiled `Back end/hostel.cpp` with `g++`, ran tests against the supplied data files, verified the exported JSON report, and verified the webpage display including missing/invalid report error handling.

### 3. Room Swapping & HTML Floor Plan Update
- **Tool/Assistance:** AI coding assistant (Antigravity).
- **Date:** 2026-12-21
- **What was done:**
  - Compared the existing project against the original P16 assignment brief and confirmed that neither room swapping nor a visual HTML floor plan existed yet.
  - Added procedural `checkMoveIntoRoom()` and `swapRooms()` (plus menu option `6. Swap two students' rooms`) to `Back end/hostel.cpp` without modifying the core allocation algorithm. Validates existence, allocation status, capacity, reserved department floor (T3), gender, same year (T1), and conflicts (T4) in both directions before mutating any state, and re-exports `Front end/data.json` on success.
  - Added a plain visual floor plan section (`renderFloorPlan()`) grouped by floor in `Front end/index.html`, `Front end/style.css`, and `Front end/app.js` using the existing `data.json` report, with beginner-friendly JavaScript comments.

### 4. Dashboard Redesign (Navy & Emerald Theme)
- **Tool/Assistance:** AI coding assistant (Antigravity).
- **Date:** 2026-12-21
- **What was done:**
  - Redesigned `Front end/index.html`, `Front end/style.css`, and `Front end/app.js` with a clean deep-navy/charcoal theme and emerald green accents using plain HTML, CSS, and beginner-friendly JavaScript (no frameworks or new dependencies).
  - Added sidebar navigation separating **Dashboard**, **Floor Plan**, **Room Assignments**, **Student Records**, and **Waiting List** while preserving `data.json` loading, Reload, manual JSON file selection, print support, and error handling.
  - Kept `Back end/hostel.cpp` and `Front end/data.json` unchanged.

## Verification
All final code, rules, and test results are documented and kept strictly within **Tier 2** (C++ exports a JSON file, and the static webpage reads and displays it — no HTTP server or API endpoints in C++).
