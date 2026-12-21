// P16: Hostel Room Allocation System - Report Viewer (Tier 2)
//
// How this file works:
// 1. Your C++ program (Back end/hostel.cpp) runs the allocation and exports data.json.
// 2. This JavaScript file reads data.json and fills in the HTML dashboard, floor plan, and tables.
// 3. It does NOT run any allocation or swapping logic (C++ stays the source of truth).

// Titles and short descriptions shown at the top when switching sections.
var SECTION_INFO = {
  dashboard: {
    title: "Dashboard",
    subtitle: "Summary statistics and overview from the C++ allocation report."
  },
  floorplan: {
    title: "Floor Plan",
    subtitle: "Rooms grouped by floor showing reserved departments, occupants, and available beds."
  },
  rooms: {
    title: "Room Assignments",
    subtitle: "Full table of rooms, occupancy counts, and assigned students."
  },
  students: {
    title: "Student Records",
    subtitle: "All valid students loaded by the C++ program with ranking scores and room status."
  },
  waiting: {
    title: "Waiting List",
    subtitle: "Students who could not receive a room during allocation."
  }
};

// Switches which section is visible when a user clicks a sidebar button.
function showSection(sectionId) {
  var sections = document.querySelectorAll(".view-section");
  var buttons = document.querySelectorAll(".nav-btn");

  // Hide every section first.
  for (var i = 0; i < sections.length; i++) {
    sections[i].classList.remove("active");
  }

  // Remove the active highlight from every sidebar button.
  for (var j = 0; j < buttons.length; j++) {
    buttons[j].classList.remove("active");
    if (buttons[j].getAttribute("data-section") === sectionId) {
      buttons[j].classList.add("active");
    }
  }

  // Show only the selected section.
  var target = document.getElementById("section-" + sectionId);
  if (target) {
    target.classList.add("active");
  }

  // Update the page heading and subtitle.
  var info = SECTION_INFO[sectionId];
  if (info) {
    document.getElementById("pageTitle").textContent = info.title;
    document.getElementById("pageSubtitle").textContent = info.subtitle;
  }
}

// Helper: creates a single <td> cell safely using textContent (plain text only).
function makeCell(text) {
  var td = document.createElement("td");
  td.textContent = text;
  return td;
}

// Helper: creates a colored status badge cell ("ALLOCATED", "WAITING LIST", or "LEFT").
function makeStatusCell(status) {
  var td = document.createElement("td");
  var span = document.createElement("span");

  if (status === "ALLOCATED") {
    span.className = "badge badge-allocated";
    span.textContent = "ALLOCATED";
  } else if (status === "WAITING") {
    span.className = "badge badge-waiting";
    span.textContent = "WAITING LIST";
  } else {
    span.className = "badge badge-left";
    span.textContent = "LEFT";
  }

  td.appendChild(span);
  return td;
}

// Helper: creates a single-row message when a table has no data.
function addEmptyRow(tbody, message, colSpan) {
  var tr = document.createElement("tr");
  var td = makeCell(message);
  td.colSpan = colSpan;
  tr.appendChild(td);
  tbody.appendChild(tr);
}

// Shows an error message box and hides the report area.
function showError(message) {
  document.getElementById("errorText").textContent = message;
  document.getElementById("errorBox").hidden = false;
  document.getElementById("reportContent").hidden = true;
  document.getElementById("statusMsg").textContent = "Report not loaded.";
  document.getElementById("navWaitingBadge").hidden = true;
}

// Checks that the loaded JSON has the fields this webpage needs.
function isValidReport(data) {
  if (!data || typeof data !== "object") return false;
  if (!data.stats || typeof data.stats !== "object") return false;
  if (!Array.isArray(data.rooms)) return false;
  if (!Array.isArray(data.students)) return false;
  return true;
}

// Builds the Floor Plan view grouped by floor using data.rooms.
function renderFloorPlan(rooms) {
  var container = document.getElementById("floorPlanContainer");
  container.innerHTML = "";

  if (rooms.length === 0) {
    var empty = document.createElement("p");
    empty.textContent = "No rooms found in report.";
    container.appendChild(empty);
    return;
  }

  // Group rooms by floor number using a plain JS object.
  // Example: groups[1] stores an array of all rooms on Floor 1.
  var groups = {};
  for (var i = 0; i < rooms.length; i++) {
    var room = rooms[i];
    var f = room.floor;
    if (!groups[f]) {
      groups[f] = [];
    }
    groups[f].push(room);
  }

  // Get the floor numbers and sort them from lowest to highest (1, 2, 3...).
  var floorNumbers = Object.keys(groups).sort(function (a, b) {
    return Number(a) - Number(b);
  });

  // Draw one floor block per floor.
  for (var fi = 0; fi < floorNumbers.length; fi++) {
    var floorKey = floorNumbers[fi];
    var floorRooms = groups[floorKey];

    // Count occupied and total beds for this floor.
    var floorUsed = 0;
    var floorTotal = 0;
    for (var j = 0; j < floorRooms.length; j++) {
      floorUsed += floorRooms[j].count;
      floorTotal += floorRooms[j].capacity;
    }

    var deptLabel = floorRooms[0].department ? floorRooms[0].department : "Unreserved";

    var floorBlock = document.createElement("div");
    floorBlock.className = "floor-block";

    // Floor header bar: floor number, reserved dept badge, and occupancy totals.
    var heading = document.createElement("div");
    heading.className = "floor-heading";

    var leftHead = document.createElement("div");
    var titleSpan = document.createElement("span");
    titleSpan.className = "floor-title";
    titleSpan.textContent = "Floor " + floorKey;
    var deptSpan = document.createElement("span");
    deptSpan.className = "floor-dept";
    deptSpan.textContent = deptLabel;
    leftHead.appendChild(titleSpan);
    leftHead.appendChild(deptSpan);

    var statsSpan = document.createElement("span");
    statsSpan.className = "floor-stats";
    statsSpan.textContent =
      floorUsed + " / " + floorTotal + " beds occupied · " +
      (floorTotal - floorUsed) + " available";

    heading.appendChild(leftHead);
    heading.appendChild(statsSpan);
    floorBlock.appendChild(heading);

    // Room grid for this floor.
    var roomsGrid = document.createElement("div");
    roomsGrid.className = "floor-rooms";

    for (var ri = 0; ri < floorRooms.length; ri++) {
      var rm = floorRooms[ri];
      var freeBeds = rm.capacity - rm.count;

      var roomBox = document.createElement("div");
      roomBox.className = freeBeds === 0 ? "room-box room-box-full" : "room-box";

      // Room number and FULL / free badge.
      var rmHeader = document.createElement("div");
      rmHeader.className = "room-header";
      var rmTitle = document.createElement("span");
      rmTitle.className = "room-number";
      rmTitle.textContent = "Room " + rm.roomNo;

      var rmPill = document.createElement("span");
      rmPill.className = freeBeds === 0 ? "room-pill room-pill-full" : "room-pill room-pill-open";
      rmPill.textContent = freeBeds === 0 ? "FULL" : freeBeds + " free";

      rmHeader.appendChild(rmTitle);
      rmHeader.appendChild(rmPill);
      roomBox.appendChild(rmHeader);

      var rmMeta = document.createElement("div");
      rmMeta.className = "room-meta";
      rmMeta.textContent = "Gender: " + rm.gender + " · Occupancy: " + rm.count + " / " + rm.capacity;
      roomBox.appendChild(rmMeta);

      // Draw one slot for each bed: occupied beds first, then available beds.
      var occupants = Array.isArray(rm.occupants) ? rm.occupants : [];
      for (var b = 0; b < rm.capacity; b++) {
        var bedDiv = document.createElement("div");
        if (b < occupants.length) {
          var o = occupants[b];
          bedDiv.className = "bed-slot bed-occupied";
          bedDiv.textContent = "Bed " + (b + 1) + ": " + o.name + " (ID " + o.id + ", Y" + o.year + " " + o.dept + ")";
        } else {
          bedDiv.className = "bed-slot bed-empty";
          bedDiv.textContent = "Bed " + (b + 1) + ": Available";
        }
        roomBox.appendChild(bedDiv);
      }

      roomsGrid.appendChild(roomBox);
    }

    floorBlock.appendChild(roomsGrid);
    container.appendChild(floorBlock);
  }
}

// Updates all dashboard cards, floor plan, and tables using the loaded JSON data.
function displayReport(data, sourceName) {
  if (!isValidReport(data)) {
    showError("The loaded JSON file does not match the expected hostel report format.");
    return;
  }

  document.getElementById("errorBox").hidden = true;
  document.getElementById("reportContent").hidden = false;
  document.getElementById("statusMsg").textContent = "Loaded: " + sourceName;

  // --- 1. Dashboard statistics ---
  var stats = data.stats;
  var availableBeds = stats.totalBeds - stats.usedBeds;
  var occupancyPct = stats.totalBeds > 0
    ? Math.round((stats.usedBeds / stats.totalBeds) * 100)
    : 0;

  document.getElementById("statTotalStudents").textContent = stats.totalStudents;
  document.getElementById("statAllocated").textContent = stats.allocatedCount;
  document.getElementById("statAvailableBeds").textContent = availableBeds;
  document.getElementById("statWaiting").textContent = stats.waitingCount;
  document.getElementById("statRooms").textContent = stats.totalRooms;
  document.getElementById("statBeds").textContent = stats.usedBeds + " / " + stats.totalBeds + " (" + occupancyPct + "%)";
  document.getElementById("occupancyBar").style.width = occupancyPct + "%";
  document.getElementById("statPairs").textContent = stats.mutualPairs;
  document.getElementById("statConflicts").textContent = stats.conflictCount;
  document.getElementById("statLeft").textContent = stats.leftCount;

  // Show a small count badge on the Waiting List button when anyone is waiting.
  var waitBadge = document.getElementById("navWaitingBadge");
  waitBadge.textContent = stats.waitingCount;
  waitBadge.hidden = (stats.waitingCount <= 0);

  document.getElementById("allocStateNote").textContent = data.allocated
    ? "Allocation complete"
    : "Not yet allocated";

  // Special rules summary (T2, T3, T4)
  var pairsText = "None";
  if (Array.isArray(data.mutualPairs) && data.mutualPairs.length > 0) {
    var pairList = [];
    for (var p = 0; p < data.mutualPairs.length; p++) {
      var pair = data.mutualPairs[p];
      var where = pair.sameRoom ? "Room " + pair.roomNo : "not paired";
      pairList.push(pair.nameA + " <-> " + pair.nameB + " (" + where + ")");
    }
    pairsText = pairList.join("; ");
  }
  document.getElementById("pairsSummary").textContent = pairsText;

  var floorsText = "None";
  if (Array.isArray(data.floors) && data.floors.length > 0) {
    var floorList = [];
    for (var f = 0; f < data.floors.length; f++) {
      floorList.push("Floor " + data.floors[f].floor + " = " + data.floors[f].department);
    }
    floorsText = floorList.join(", ");
  }
  document.getElementById("floorsSummary").textContent = floorsText;

  var conflictsText = "None";
  if (Array.isArray(data.conflicts) && data.conflicts.length > 0) {
    var conflictList = [];
    for (var k = 0; k < data.conflicts.length; k++) {
      conflictList.push("ID " + data.conflicts[k].idA + " & ID " + data.conflicts[k].idB);
    }
    conflictsText = conflictList.join(", ");
  }
  document.getElementById("conflictsSummary").textContent = conflictsText;

  // --- 2. Floor Plan ---
  renderFloorPlan(data.rooms);

  // --- 3. Room Assignments table ---
  var roomsBody = document.getElementById("roomsBody");
  roomsBody.innerHTML = "";

  for (var r = 0; r < data.rooms.length; r++) {
    var room = data.rooms[r];
    var rRow = document.createElement("tr");

    rRow.appendChild(makeCell("Room " + room.roomNo));
    rRow.appendChild(makeCell("Floor " + room.floor));
    rRow.appendChild(makeCell(room.department ? room.department : "Unreserved"));
    rRow.appendChild(makeCell(room.gender));
    rRow.appendChild(makeCell(room.count + " / " + room.capacity));

    var occText = "Empty";
    if (Array.isArray(room.occupants) && room.occupants.length > 0) {
      var names = [];
      for (var m = 0; m < room.occupants.length; m++) {
        var occ = room.occupants[m];
        names.push(occ.name + " (ID " + occ.id + ", Y" + occ.year + " " + occ.dept + ")");
      }
      occText = names.join(", ");
    }
    rRow.appendChild(makeCell(occText));
    roomsBody.appendChild(rRow);
  }

  if (data.rooms.length === 0) {
    addEmptyRow(roomsBody, "No rooms found in report.", 6);
  }

  // --- 4. Student Records table & 5. Waiting List / Left tables ---
  var studentsBody = document.getElementById("studentsBody");
  var waitingBody = document.getElementById("waitingBody");
  var leftBody = document.getElementById("leftBody");
  studentsBody.innerHTML = "";
  waitingBody.innerHTML = "";
  leftBody.innerHTML = "";

  var waitShown = 0;
  var leftShown = 0;

  for (var i = 0; i < data.students.length; i++) {
    var s = data.students[i];

    // Add every student to the Student Records table.
    var sRow = document.createElement("tr");
    sRow.appendChild(makeCell(s.id));
    sRow.appendChild(makeCell(s.name));
    sRow.appendChild(makeCell(s.gender));
    sRow.appendChild(makeCell("Y" + s.year + " " + s.dept));
    sRow.appendChild(makeCell(Number(s.cgpa).toFixed(2)));
    sRow.appendChild(makeCell(s.distanceKm + " km"));
    sRow.appendChild(makeCell(s.needLevel));
    sRow.appendChild(makeCell(Number(s.score).toFixed(1)));
    sRow.appendChild(makeCell(s.roomNo > 0 ? "Room " + s.roomNo : "—"));
    sRow.appendChild(makeStatusCell(s.status));
    studentsBody.appendChild(sRow);

    // Also place waiting students in the dedicated Waiting List table.
    if (s.status === "WAITING") {
      var wRow = document.createElement("tr");
      wRow.className = "waiting-row";
      wRow.appendChild(makeCell(s.id));
      wRow.appendChild(makeCell(s.name));
      wRow.appendChild(makeCell(s.gender));
      wRow.appendChild(makeCell("Y" + s.year + " " + s.dept));
      wRow.appendChild(makeCell(Number(s.cgpa).toFixed(2)));
      wRow.appendChild(makeCell(s.distanceKm + " km"));
      wRow.appendChild(makeCell(s.needLevel));
      wRow.appendChild(makeCell(Number(s.score).toFixed(1)));
      wRow.appendChild(makeStatusCell("WAITING"));
      waitingBody.appendChild(wRow);
      waitShown++;
    } else if (s.status === "LEFT") {
      var lRow = document.createElement("tr");
      lRow.appendChild(makeCell(s.id));
      lRow.appendChild(makeCell(s.name));
      lRow.appendChild(makeCell("Y" + s.year + " " + s.dept));
      lRow.appendChild(makeStatusCell("LEFT"));
      leftBody.appendChild(lRow);
      leftShown++;
    }
  }

  if (data.students.length === 0) {
    addEmptyRow(studentsBody, "No students found in report.", 10);
  }
  if (waitShown === 0) {
    addEmptyRow(waitingBody, "Waiting list is empty.", 9);
  }
  document.getElementById("leftSection").hidden = (leftShown === 0);
}

// Loads data.json from the same folder using fetch().
// async/await pauses until the file finishes loading; try/catch handles missing/broken files.
async function loadDataJson() {
  document.getElementById("statusMsg").textContent = "Loading data.json...";
  try {
    var response = await fetch("data.json?t=" + Date.now());
    if (!response.ok) {
      throw new Error("data.json not found (HTTP " + response.status + ").");
    }
    var text = await response.text();
    var data = JSON.parse(text);
    displayReport(data, "data.json");
  } catch (err) {
    showError("Could not read data.json: " + err.message);
  }
}

// Lets the user pick a JSON file manually (useful when opening index.html via file://).
function handleManualFile(event) {
  var file = event.target.files[0];
  if (!file) return;

  var reader = new FileReader();
  reader.onload = function () {
    try {
      var data = JSON.parse(reader.result);
      displayReport(data, file.name);
    } catch (err) {
      showError("Invalid JSON file (" + file.name + "): " + err.message);
    }
  };
  reader.onerror = function () {
    showError("Failed to read the selected file.");
  };
  reader.readAsText(file);
}

// Connect sidebar navigation buttons to showSection().
var navButtons = document.querySelectorAll(".nav-btn");
for (var n = 0; n < navButtons.length; n++) {
  navButtons[n].addEventListener("click", function () {
    showSection(this.getAttribute("data-section"));
  });
}

// Connect action buttons.
document.getElementById("btnReload").addEventListener("click", loadDataJson);
document.getElementById("btnPrint").addEventListener("click", function () {
  window.print();
});
document.getElementById("fileInput").addEventListener("change", handleManualFile);

// Automatically load data.json when the page opens.
loadDataJson();
