// P16 Hostel Room Allocation System — Frontend Logic (Tier 2)
// Mirrors the exact rules of Back end/main.cpp (Twist T2 + A2/A3 rules).

const MIN_ELIGIBLE_MARKS = 81; // Student needs MORE than 80 marks (A2 rule)
const EMPTY_SLOT = -1;

// Built-in fallback matching YOUR Back end/rooms.txt & students.txt
const FALLBACK_DATA = {
  twist: "T2 - Mutual Roommate Requests Get Priority",
  minEligibleMarks: 81,
  rooms: [
    { roomNo: 101, floor: 1, gender: "M", capacity: 3, currentOccupancy: 2, occupantIDs: [1001, 1002, -1, -1] },
    { roomNo: 102, floor: 1, gender: "M", capacity: 2, currentOccupancy: 1, occupantIDs: [1009, -1, -1, -1] },
    { roomNo: 103, floor: 1, gender: "M", capacity: 4, currentOccupancy: 3, occupantIDs: [1003, 1004, 1005, -1] },
    { roomNo: 104, floor: 1, gender: "M", capacity: 2, currentOccupancy: 0, occupantIDs: [-1, -1, -1, -1] },
    { roomNo: 201, floor: 2, gender: "F", capacity: 4, currentOccupancy: 2, occupantIDs: [2001, 2002, -1, -1] },
    { roomNo: 202, floor: 2, gender: "F", capacity: 3, currentOccupancy: 0, occupantIDs: [-1, -1, -1, -1] },
    { roomNo: 203, floor: 2, gender: "F", capacity: 2, currentOccupancy: 0, occupantIDs: [-1, -1, -1, -1] },
    { roomNo: 204, floor: 2, gender: "F", capacity: 4, currentOccupancy: 0, occupantIDs: [-1, -1, -1, -1] }
  ],
  students: [
    { studentID: 1001, name: "Bilal Ahmed", gender: "M", marks: 88, academicYear: 1, department: "CS", preferredRoomType: 2, preferredPartnerID: 1006, assignedRoomNo: 101 },
    { studentID: 1002, name: "Umair Ali", gender: "M", marks: 88, academicYear: 2, department: "AI", preferredRoomType: 3, preferredPartnerID: -1, assignedRoomNo: 101 },
    { studentID: 1003, name: "Usman Tariq", gender: "M", marks: 82, academicYear: 1, department: "CS", preferredRoomType: 4, preferredPartnerID: -1, assignedRoomNo: 103 },
    { studentID: 1004, name: "Zain Malik", gender: "M", marks: 85, academicYear: 1, department: "AI", preferredRoomType: 4, preferredPartnerID: 1005, assignedRoomNo: 103 },
    { studentID: 1005, name: "Tariq Masood", gender: "M", marks: 84, academicYear: 3, department: "QS", preferredRoomType: 4, preferredPartnerID: 1004, assignedRoomNo: 103 },
    { studentID: 1006, name: "Tariq Jameel", gender: "M", marks: 83, academicYear: 2, department: "QS", preferredRoomType: 3, preferredPartnerID: -1, assignedRoomNo: -1 },
    { studentID: 1008, name: "Umar Balooch", gender: "M", marks: 84, academicYear: 2, department: "SE", preferredRoomType: 3, preferredPartnerID: -1, assignedRoomNo: -1 },
    { studentID: 1009, name: "Taqi Usmani", gender: "M", marks: 95, academicYear: 4, department: "QS", preferredRoomType: 2, preferredPartnerID: -1, assignedRoomNo: 102 },
    { studentID: 2001, name: "Humna Sohail", gender: "F", marks: 90, academicYear: 1, department: "CS", preferredRoomType: 4, preferredPartnerID: 2005, assignedRoomNo: 201 },
    { studentID: 2002, name: "Rumsha Junaid", gender: "F", marks: 81, academicYear: 1, department: "SE", preferredRoomType: 4, preferredPartnerID: 2001, assignedRoomNo: 201 },
    { studentID: 2003, name: "Marium Nawas", gender: "F", marks: 100, academicYear: 3, department: "CS", preferredRoomType: 2, preferredPartnerID: -1, assignedRoomNo: -1 },
    { studentID: 2004, name: "Zainab Ubaid", gender: "F", marks: 85, academicYear: 1, department: "SE", preferredRoomType: 3, preferredPartnerID: 2001, assignedRoomNo: -1 },
    { studentID: 2005, name: "Zoya Zahid", gender: "F", marks: 89, academicYear: 1, department: "AI", preferredRoomType: 4, preferredPartnerID: 2004, assignedRoomNo: -1 }
  ]
};

let state = { rooms: [], students: [] };
let currentFloorFilter = "all";
let highlightMutual = false;
let logs = [];

// ---------- Helpers ----------
function findStudent(id) {
  if (id === EMPTY_SLOT) return null;
  return state.students.find((s) => s.studentID === id) || null;
}

function findRoom(roomNo) {
  if (roomNo === EMPTY_SLOT) return null;
  return state.rooms.find((r) => r.roomNo === roomNo) || null;
}

function isEligible(s) {
  return s.marks >= MIN_ELIGIBLE_MARKS;
}

function isMutualPair(s) {
  if (s.preferredPartnerID === EMPTY_SLOT) return false;
  const p = findStudent(s.preferredPartnerID);
  if (!p) return false;
  if (p.preferredPartnerID !== s.studentID) return false;
  if (p.gender !== s.gender) return false;
  return isEligible(s) && isEligible(p);
}

function addOccupant(room, studentID) {
  for (let b = 0; b < room.capacity; b++) {
    if (room.occupantIDs[b] === EMPTY_SLOT) {
      room.occupantIDs[b] = studentID;
      room.currentOccupancy++;
      return true;
    }
  }
  return false;
}

function removeOccupant(room, studentID) {
  for (let b = 0; b < room.occupantIDs.length; b++) {
    if (room.occupantIDs[b] === studentID) {
      room.occupantIDs[b] = EMPTY_SLOT;
      room.currentOccupancy--;
      return;
    }
  }
}

function addLog(msg, level = "ok") {
  const time = new Date().toLocaleTimeString([], { hour: "2-digit", minute: "2-digit" });
  logs.unshift({ msg: `[${time}] ${msg}`, level });
  if (logs.length > 25) logs.pop();
  renderLogs();
}

function showToast(msg) {
  const toast = document.getElementById("toast");
  toast.textContent = msg;
  toast.classList.remove("hidden");
  clearTimeout(window._toastTimer);
  window._toastTimer = setTimeout(() => toast.classList.add("hidden"), 2800);
}

// ---------- Data Loading ----------
async function loadData() {
  const badge = document.getElementById("dataSourceBadge");
  try {
    const res = await fetch("data.json?t=" + Date.now());
    if (!res.ok) throw new Error("data.json not found");
    const json = await res.json();
    state.rooms = json.rooms.map((r) => ({ ...r, occupantIDs: [...r.occupantIDs] }));
    state.students = json.students.map((s) => ({ ...s }));
    badge.textContent = "Synced with C++ data.json";
    addLog("Loaded live data exported by Back end/main.cpp (data.json).");
  } catch (err) {
    state.rooms = FALLBACK_DATA.rooms.map((r) => ({ ...r, occupantIDs: [...r.occupantIDs] }));
    state.students = FALLBACK_DATA.students.map((s) => ({ ...s }));
    badge.textContent = "Preview Mode (sample data)";
    addLog("Loaded sample data matching rooms.txt & students.txt.", "warn");
  }
  renderAll();
}

// ---------- Core Algorithms ----------
function checkConstraints(student, room) {
  if (!isEligible(student)) return false;
  if (room.currentOccupancy >= room.capacity) return false;
  if (student.gender !== room.gender) return false;
  return true;
}

function allocateOneStudent(studentID) {
  const s = findStudent(studentID);
  if (!s) {
    addLog(`Student ID ${studentID} not found.`, "err");
    return { ok: false, msg: `Student ID ${studentID} not found.` };
  }
  if (s.assignedRoomNo !== EMPTY_SLOT) {
    return { ok: false, msg: `${s.name} is already in Room ${s.assignedRoomNo}.` };
  }
  if (!isEligible(s)) {
    addLog(`${s.name} ineligible (${s.marks} marks, needs > 80).`, "warn");
    return { ok: false, msg: `${s.name} has ${s.marks} marks — needs more than 80.` };
  }

  let bestRoom = null;
  let maxScore = -1;
  const mutual = isMutualPair(s);

  for (const room of state.rooms) {
    if (!checkConstraints(s, room)) continue;
    let score = 0;
    if (room.capacity === s.preferredRoomType) score += 10;
    if (mutual && room.occupantIDs.includes(s.preferredPartnerID)) score += 20;
    if (score > maxScore) {
      maxScore = score;
      bestRoom = room;
    }
  }

  if (bestRoom) {
    addOccupant(bestRoom, s.studentID);
    s.assignedRoomNo = bestRoom.roomNo;
    const msg = `Assigned ${s.name} (${s.studentID}) → Room ${bestRoom.roomNo} (score: ${maxScore})`;
    addLog(msg);
    return { ok: true, msg };
  }
  addLog(`No suitable room left for ${s.name}. Added to Waiting List.`, "warn");
  return { ok: false, msg: `No free room fits ${s.name}. Remains unassigned (-1).` };
}

function autoAllocateAll() {
  let count = 0;

  // Pass 1: Mutual pairs where BOTH are unassigned
  for (const s of state.students) {
    if (s.assignedRoomNo !== EMPTY_SLOT || !isMutualPair(s)) continue;
    const p = findStudent(s.preferredPartnerID);
    if (!p || p.assignedRoomNo !== EMPTY_SLOT) continue;

    let bestRoom = null;
    let bestScore = -1;
    for (const room of state.rooms) {
      const freeBeds = room.capacity - room.currentOccupancy;
      if (freeBeds < 2 || room.gender !== s.gender) continue;
      const score = 20 + (room.capacity === s.preferredRoomType ? 10 : 0);
      if (score > bestScore) {
        bestScore = score;
        bestRoom = room;
      }
    }
    if (bestRoom) {
      addOccupant(bestRoom, s.studentID);
      addOccupant(bestRoom, p.studentID);
      s.assignedRoomNo = bestRoom.roomNo;
      p.assignedRoomNo = bestRoom.roomNo;
      count += 2;
      addLog(`Twist T2 Pair: ${s.name} & ${p.name} → Room ${bestRoom.roomNo}`);
    }
  }

  // Pass 2: Remaining eligible unassigned students
  for (const s of state.students) {
    if (s.assignedRoomNo === EMPTY_SLOT && isEligible(s)) {
      if (allocateOneStudent(s.studentID).ok) count++;
    }
  }

  renderAll();
  return count;
}

function swapRooms(id1, id2) {
  const s1 = findStudent(id1);
  const s2 = findStudent(id2);
  if (!s1 || !s2) return { ok: false, msg: "One or both Student IDs not found." };
  if (id1 === id2) return { ok: false, msg: "Cannot swap a student with themselves." };
  if (s1.assignedRoomNo === EMPTY_SLOT || s2.assignedRoomNo === EMPTY_SLOT) {
    return { ok: false, msg: "Both students must already have a room to swap." };
  }
  if (s1.assignedRoomNo === s2.assignedRoomNo) {
    return { ok: false, msg: "Both students are already in the same room." };
  }
  if (s1.gender !== s2.gender) {
    return { ok: false, msg: "Swap cancelled — breaks rule: boys and girls have separate rooms." };
  }

  const r1 = findRoom(s1.assignedRoomNo);
  const r2 = findRoom(s2.assignedRoomNo);
  removeOccupant(r1, id1);
  removeOccupant(r2, id2);
  addOccupant(r1, id2);
  addOccupant(r2, id1);

  const tmp = s1.assignedRoomNo;
  s1.assignedRoomNo = s2.assignedRoomNo;
  s2.assignedRoomNo = tmp;

  const msg = `Swapped ${s1.name} ↔ ${s2.name} (Rooms ${s2.assignedRoomNo} & ${s1.assignedRoomNo}).`;
  addLog(msg);
  renderAll();
  return { ok: true, msg };
}

// ---------- Rendering ----------
function renderAll() {
  renderKPIs();
  renderDashboard();
  renderFloorPlan();
  renderStudentsTable();
  renderLogs();
}

function renderKPIs() {
  const totalStudents = state.students.length;
  const assigned = state.students.filter((s) => s.assignedRoomNo !== EMPTY_SLOT).length;
  const ineligible = state.students.filter((s) => !isEligible(s)).length;
  const totalBeds = state.rooms.reduce((sum, r) => sum + r.capacity, 0);
  const usedBeds = state.rooms.reduce((sum, r) => sum + r.currentOccupancy, 0);
  const mutualStudents = state.students.filter((s) => isMutualPair(s)).length;

  document.getElementById("kpiStudents").textContent = totalStudents;
  document.getElementById("kpiIneligible").textContent = `${ineligible} ineligible (≤ 80 marks)`;
  document.getElementById("kpiAssigned").textContent = assigned;
  document.getElementById("kpiWaiting").textContent = `${totalStudents - assigned} waiting (-1)`;
  document.getElementById("kpiBeds").textContent = `${usedBeds} / ${totalBeds}`;
  document.getElementById("kpiRooms").textContent = `${state.rooms.length} rooms loaded`;
  document.getElementById("kpiMutual").textContent = `${Math.floor(mutualStudents / 2)} pairs`;
}

function renderDashboard() {
  const floorStats = document.getElementById("floorStats");
  floorStats.innerHTML = "";
  const floors = [...new Set(state.rooms.map((r) => r.floor))].sort();
  for (const floor of floors) {
    const fRooms = state.rooms.filter((r) => r.floor === floor);
    const cap = fRooms.reduce((s, r) => s + r.capacity, 0);
    const used = fRooms.reduce((s, r) => s + r.currentOccupancy, 0);
    const pct = cap ? Math.round((used / cap) * 100) : 0;
    const label = fRooms[0].gender === "M" ? "Boys Wing" : "Girls Wing";

    floorStats.innerHTML += `
      <div class="floor-bar-row">
        <div class="floor-bar-head">
          <span>Floor ${floor} — ${label}</span>
          <span>${used} / ${cap} beds (${pct}%)</span>
        </div>
        <div class="progress-track">
          <div class="progress-fill" style="width:${pct}%"></div>
        </div>
      </div>`;
  }

  const mutualList = document.getElementById("mutualList");
  mutualList.innerHTML = "";
  const seen = new Set();
  for (const s of state.students) {
    if (!isMutualPair(s)) continue;
    const p = findStudent(s.preferredPartnerID);
    const key = [s.studentID, p.studentID].sort((a, b) => a - b).join("-");
    if (seen.has(key)) continue;
    seen.add(key);

    const together = s.assignedRoomNo !== EMPTY_SLOT && s.assignedRoomNo === p.assignedRoomNo;
    const badge = together
      ? `<span class="pill pill-teal">Room ${s.assignedRoomNo}</span>`
      : `<span class="pill pill-amber">Pending</span>`;
    mutualList.innerHTML += `
      <div class="mutual-item">
        <span><strong>${s.name}</strong> (${s.studentID}) ↔ <strong>${p.name}</strong> (${p.studentID})</span>
        ${badge}
      </div>`;
  }
  if (seen.size === 0) {
    mutualList.innerHTML = `<p class="muted">No mutual pairs found yet.</p>`;
  }
}

function renderFloorPlan() {
  const grid = document.getElementById("floorPlanGrid");
  grid.innerHTML = "";
  const filtered = state.rooms.filter(
    (r) => currentFloorFilter === "all" || String(r.floor) === currentFloorFilter
  );

  for (const room of filtered) {
    const isFull = room.currentOccupancy >= room.capacity;
    let bedsHtml = "";
    for (let b = 0; b < room.capacity; b++) {
      const occId = room.occupantIDs[b];
      if (occId === EMPTY_SLOT) {
        bedsHtml += `<div class="bed-slot empty">Empty (-1)</div>`;
      } else {
        const stu = findStudent(occId);
        bedsHtml += `<div class="bed-slot occupied">${stu ? stu.name.split(" ")[0] : occId}</div>`;
      }
    }

    const card = document.createElement("div");
    card.className = `room-card ${isFull ? "full" : ""}`;
    card.innerHTML = `
      <div class="room-card-head">
        <span class="room-title">Room ${room.roomNo}</span>
        <span class="room-badge ${isFull ? "full" : "open"}">${isFull ? "FULL" : `${room.capacity - room.currentOccupancy} free`}</span>
      </div>
      <div class="muted" style="margin-bottom:4px">
        Floor ${room.floor} • ${room.gender === "M" ? "Boys" : "Girls"} • ${room.currentOccupancy}/${room.capacity} beds
      </div>
      <div class="beds-row">${bedsHtml}</div>`;
    card.addEventListener("click", () => openRoomModal(room));
    grid.appendChild(card);
  }
}

function renderStudentsTable() {
  const tbody = document.getElementById("studentsTableBody");
  const q = document.getElementById("searchInput").value.trim().toLowerCase();
  tbody.innerHTML = "";

  const rows = state.students.filter((s) => {
    if (!q) return true;
    return (
      String(s.studentID).includes(q) ||
      s.name.toLowerCase().includes(q) ||
      s.department.toLowerCase().includes(q)
    );
  });

  for (const s of rows) {
    const mutual = isMutualPair(s);
    const eligible = isEligible(s);
    const statusHtml =
      s.assignedRoomNo !== EMPTY_SLOT
        ? `<span class="pill pill-teal">Room ${s.assignedRoomNo}</span>`
        : !eligible
          ? `<span class="pill pill-red">Ineligible (≤80)</span>`
          : `<span class="pill pill-gray">Waiting (-1)</span>`;

    const partnerHtml =
      s.preferredPartnerID === EMPTY_SLOT
        ? `<span class="muted">-1</span>`
        : mutual
          ? `${s.preferredPartnerID} <span class="pill pill-amber">Mutual T2</span>`
          : `${s.preferredPartnerID} <span class="pill pill-gray">1-way</span>`;

    const actionBtn =
      s.assignedRoomNo === EMPTY_SLOT && eligible
        ? `<button class="btn btn-teal btn-xs" data-alloc="${s.studentID}">Allocate</button>`
        : `<span class="muted">—</span>`;

    const tr = document.createElement("tr");
    if (highlightMutual && mutual) tr.classList.add("mutual-highlight");
    tr.innerHTML = `
      <td><strong>${s.studentID}</strong></td>
      <td>${s.name}</td>
      <td>${s.gender}</td>
      <td>${s.marks}</td>
      <td>Y${s.academicYear} / ${s.department}</td>
      <td>${s.preferredRoomType}-bed</td>
      <td>${partnerHtml}</td>
      <td>${statusHtml}</td>
      <td>${actionBtn}</td>`;
    tbody.appendChild(tr);
  }

  tbody.querySelectorAll("[data-alloc]").forEach((btn) => {
    btn.addEventListener("click", () => {
      const id = Number(btn.getAttribute("data-alloc"));
      const res = allocateOneStudent(id);
      renderAll();
      showToast(res.msg);
    });
  });
}

function renderLogs() {
  const ul = document.getElementById("activityLog");
  ul.innerHTML = logs
    .map((l) => `<li class="${l.level === "warn" ? "warn" : l.level === "err" ? "err" : ""}">${l.msg}</li>`)
    .join("");
}

function openRoomModal(room) {
  document.getElementById("roomModalTitle").textContent =
    `Room ${room.roomNo} — Floor ${room.floor} (${room.gender === "M" ? "Boys" : "Girls"})`;
  const lines = [];
  for (let b = 0; b < 4; b++) {
    const id = room.occupantIDs[b];
    if (b >= room.capacity) {
      lines.push(`<li><code>occupantIDs[${b}]</code> = <strong>-1</strong> (unused slot)</li>`);
    } else if (id === EMPTY_SLOT) {
      lines.push(`<li><code>occupantIDs[${b}]</code> = <strong>-1</strong> (Empty bed)</li>`);
    } else {
      const s = findStudent(id);
      lines.push(`<li><code>occupantIDs[${b}]</code> = <strong>${id}</strong> — ${s ? `${s.name} (${s.department}, ${s.marks} marks)` : "Unknown"}</li>`);
    }
  }
  document.getElementById("roomModalBody").innerHTML = `
    <p class="muted">Exact C++ <code>struct Room</code> memory layout:</p>
    <ul style="padding-left:18px; display:flex; flex-direction:column; gap:6px; font-size:0.9rem;">
      <li><strong>capacity:</strong> ${room.capacity}</li>
      <li><strong>currentOccupancy:</strong> ${room.currentOccupancy}</li>
      ${lines.join("")}
    </ul>`;
  document.getElementById("roomModal").classList.remove("hidden");
}

// ---------- Event Listeners (Every Button Wired!) ----------
document.querySelectorAll(".tab").forEach((tab) => {
  tab.addEventListener("click", () => {
    document.querySelectorAll(".tab").forEach((t) => t.classList.remove("active"));
    document.querySelectorAll(".tab-panel").forEach((p) => p.classList.remove("active"));
    tab.classList.add("active");
    document.getElementById("tab-" + tab.dataset.tab).classList.add("active");
  });
});

document.querySelectorAll(".chip").forEach((chip) => {
  chip.addEventListener("click", () => {
    document.querySelectorAll(".chip").forEach((c) => c.classList.remove("active"));
    chip.classList.add("active");
    currentFloorFilter = chip.dataset.floor;
    renderFloorPlan();
  });
});

document.getElementById("searchInput").addEventListener("input", renderStudentsTable);
document.getElementById("btnRefresh").addEventListener("click", () => { loadData(); showToast("Data refreshed!"); });
document.getElementById("btnPrint").addEventListener("click", () => window.print());

document.getElementById("btnToggleMutual").addEventListener("click", (e) => {
  highlightMutual = !highlightMutual;
  e.currentTarget.classList.toggle("active", highlightMutual);
  renderStudentsTable();
  showToast(highlightMutual ? "Mutual pairs (Twist T2) highlighted!" : "Highlight turned off.");
});

const addModal = document.getElementById("addStudentModal");
document.getElementById("btnOpenAddStudent").addEventListener("click", () => addModal.classList.remove("hidden"));
document.getElementById("btnCloseAddModal").addEventListener("click", () => addModal.classList.add("hidden"));
document.getElementById("btnCancelAdd").addEventListener("click", () => addModal.classList.add("hidden"));

document.getElementById("addStudentForm").addEventListener("submit", (e) => {
  e.preventDefault();
  const id = Number(document.getElementById("fId").value);
  if (findStudent(id)) {
    showToast(`Duplicate ID ${id}! Please use a unique Student ID.`);
    addLog(`Rejected duplicate Student ID ${id}.`, "err");
    return;
  }
  const student = {
    studentID: id,
    name: document.getElementById("fName").value.trim(),
    gender: document.getElementById("fGender").value,
    marks: Number(document.getElementById("fMarks").value),
    academicYear: Number(document.getElementById("fYear").value),
    department: document.getElementById("fDept").value.trim().toUpperCase(),
    preferredRoomType: Number(document.getElementById("fPrefType").value),
    preferredPartnerID: Number(document.getElementById("fPartner").value) || EMPTY_SLOT,
    assignedRoomNo: EMPTY_SLOT
  };
  state.students.push(student);
  addLog(`Added new student: ${student.name} (${student.studentID}).`);
  addModal.classList.add("hidden");
  e.target.reset();
  renderAll();
  showToast(`${student.name} added!`);
});

document.getElementById("btnCloseRoomModal").addEventListener("click", () => {
  document.getElementById("roomModal").classList.add("hidden");
});

document.getElementById("btnAutoAllocate").addEventListener("click", () => {
  const placed = autoAllocateAll();
  const fb = document.getElementById("allocFeedback");
  fb.className = "feedback ok";
  fb.textContent = `Done! Assigned ${placed} student(s) using Twist T2 mutual priority.`;
  showToast(`Auto-allocated ${placed} student(s)!`);
});

document.getElementById("btnAllocateOne").addEventListener("click", () => {
  const id = Number(document.getElementById("allocSingleId").value);
  const res = allocateOneStudent(id);
  const fb = document.getElementById("allocFeedback");
  fb.className = `feedback ${res.ok ? "ok" : "err"}`;
  fb.textContent = res.msg;
  renderAll();
});

document.getElementById("btnSwapRooms").addEventListener("click", () => {
  const id1 = Number(document.getElementById("swapId1").value);
  const id2 = Number(document.getElementById("swapId2").value);
  const res = swapRooms(id1, id2);
  const fb = document.getElementById("swapFeedback");
  fb.className = `feedback ${res.ok ? "ok" : "err"}`;
  fb.textContent = res.msg;
});

document.getElementById("btnDownloadJson").addEventListener("click", () => {
  const blob = new Blob([JSON.stringify({ twist: "T2 - Mutual Roommate Requests Get Priority", minEligibleMarks: MIN_ELIGIBLE_MARKS, ...state }, null, 2)], { type: "application/json" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = "data.json";
  a.click();
  URL.revokeObjectURL(a.href);
  showToast("Downloaded updated data.json!");
});

loadData();