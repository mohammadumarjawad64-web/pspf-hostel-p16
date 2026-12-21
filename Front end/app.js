// P16: Hostel Room Allocation System - Simple Report Viewer (Tier 2)
//
// How this file works:
// 1. Your C++ program (Back end/hostel.cpp) runs the allocation and saves data.json.
// 2. This JavaScript file reads data.json and puts the data into the HTML tables.
// 3. It does NOT run the allocation algorithm itself (C++ is the source of truth).

// A helper function that creates one table cell (<td>...</td>).
// "textContent" puts plain text safely into the page (like cout for HTML).
function makeCell(text) {
  var td = document.createElement("td");
  td.textContent = text;
  return td;
}

// A helper function that creates a colored status label inside a table cell.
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

// Shows an error message and hides the report tables.
function showError(message) {
  var errorBox = document.getElementById("errorBox");
  var errorText = document.getElementById("errorText");
  var reportContent = document.getElementById("reportContent");
  var statusMsg = document.getElementById("statusMsg");

  errorText.textContent = message;
  errorBox.hidden = false;
  reportContent.hidden = true;
  statusMsg.textContent = "Report not loaded.";
}

// Checks that the JSON file actually has the sections we expect.
// Returns true if valid, false if something important is missing.
function isValidReport(data) {
  if (!data || typeof data !== "object") return false;
  if (!data.stats || typeof data.stats !== "object") return false;
  if (!Array.isArray(data.rooms)) return false;
  if (!Array.isArray(data.students)) return false;
  return true;
}

// Builds a simple visual floor plan grouped by floor using data.rooms from data.json.
function renderFloorPlan(rooms) {
  var container = document.getElementById("floorPlanContainer");
  container.innerHTML = ""; // clear previous floor plan

  if (rooms.length === 0) {
    var msg = document.createElement("p");
    msg.textContent = "No rooms found in report.";
    container.appendChild(msg);
    return;
  }

  // Group rooms by floor number using a plain JavaScript object.
  // Example: groups[1] will hold the array of all rooms on Floor 1.
  var groups = {};
  for (var i = 0; i < rooms.length; i++) {
    var room = rooms[i];
    var f = room.floor;
    if (!groups[f]) {
      groups[f] = []; // create an empty list the first time we see this floor
    }
    groups[f].push(room); // add this room to its floor list
  }

  // Object.keys(groups) gets all floor numbers as a list of strings (e.g. ["1", "2", "3"]).
  // .sort() puts them in ascending numeric order (a - b).
  var floorNumbers = Object.keys(groups).sort(function (a, b) {
    return Number(a) - Number(b);
  });

  // Draw one section box per floor.
  for (var fi = 0; fi < floorNumbers.length; fi++) {
    var floorKey = floorNumbers[fi];
    var floorRooms = groups[floorKey];

    // Count used and total beds on this floor.
    var floorUsed = 0;
    var floorTotal = 0;
    for (var j = 0; j < floorRooms.length; j++) {
      floorUsed += floorRooms[j].count;
      floorTotal += floorRooms[j].capacity;
    }

    var deptLabel = floorRooms[0].department ? floorRooms[0].department : "Unreserved";

    var floorBlock = document.createElement("div");
    floorBlock.className = "floor-block";

    var heading = document.createElement("div");
    heading.className = "floor-heading";
    heading.textContent =
      "Floor " + floorKey + " (" + deptLabel + ") — " +
      floorUsed + " / " + floorTotal + " beds occupied, " +
      (floorTotal - floorUsed) + " available";
    floorBlock.appendChild(heading);

    var roomsGrid = document.createElement("div");
    roomsGrid.className = "floor-rooms";

    // Draw one card per room on this floor.
    for (var ri = 0; ri < floorRooms.length; ri++) {
      var rm = floorRooms[ri];
      var freeBeds = rm.capacity - rm.count;

      var roomBox = document.createElement("div");
      roomBox.className = freeBeds === 0 ? "room-box room-box-full" : "room-box";

      var header = document.createElement("div");
      header.className = "room-header";
      var titleSpan = document.createElement("span");
      titleSpan.textContent = "Room " + rm.roomNo;
      var countSpan = document.createElement("span");
      countSpan.textContent = freeBeds === 0 ? "FULL" : freeBeds + " free";
      header.appendChild(titleSpan);
      header.appendChild(countSpan);
      roomBox.appendChild(header);

      var meta = document.createElement("div");
      meta.className = "room-meta";
      meta.textContent = "Gender: " + rm.gender + " | Capacity: " + rm.count + " / " + rm.capacity;
      roomBox.appendChild(meta);

      // Draw one slot for each bed (occupied first, then available).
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

// Fills all numbers and tables on the webpage using the loaded JSON object.
function displayReport(data, sourceName) {
  // First verify the JSON format. If it is invalid, show an error cleanly.
  if (!isValidReport(data)) {
    showError("The loaded JSON file does not match the expected hostel report format.");
    return;
  }

  // Hide the error box and show the main report section.
  document.getElementById("errorBox").hidden = true;
  document.getElementById("reportContent").hidden = false;
  document.getElementById("statusMsg").textContent = "Loaded report from: " + sourceName;

  // --- 1. Statistics boxes ---
  var stats = data.stats;
  document.getElementById("statTotalStudents").textContent = stats.totalStudents;
  document.getElementById("statAllocated").textContent = stats.allocatedCount;
  document.getElementById("statWaiting").textContent = stats.waitingCount;
  document.getElementById("statLeft").textContent = stats.leftCount;
  document.getElementById("statBeds").textContent = stats.usedBeds + " / " + stats.totalBeds;
  document.getElementById("statRooms").textContent = stats.totalRooms;
  document.getElementById("statPairs").textContent = stats.mutualPairs;
  document.getElementById("statConflicts").textContent = stats.conflictCount;

  var allocNote = document.getElementById("allocStateNote");
  if (data.allocated) {
    allocNote.textContent = "Status: Allocation has been run by the C++ program.";
  } else {
    allocNote.textContent = "Status: Allocation has NOT been run yet. Run option 1 in the C++ menu.";
  }

  // --- 2. Visual floor plan (grouped by floor) ---
  renderFloorPlan(data.rooms);

  // --- 3. Rooms table ---
  var roomsBody = document.getElementById("roomsBody");
  roomsBody.innerHTML = ""; // clear old rows before adding new ones

  // Loop through every room from data.rooms (just like a for-loop in C++).
  for (var r = 0; r < data.rooms.length; r++) {
    var room = data.rooms[r];
    var tr = document.createElement("tr");

    tr.appendChild(makeCell("Room " + room.roomNo));
    tr.appendChild(makeCell("Floor " + room.floor));
    tr.appendChild(makeCell(room.department ? room.department : "Unreserved"));
    tr.appendChild(makeCell(room.gender));
    tr.appendChild(makeCell(room.count + " / " + room.capacity));

    // Build a comma-separated list of students living in this room.
    var occText = "Empty";
    if (Array.isArray(room.occupants) && room.occupants.length > 0) {
      var names = [];
      for (var m = 0; m < room.occupants.length; m++) {
        var o = room.occupants[m];
        names.push(o.name + " (ID " + o.id + ", Y" + o.year + " " + o.dept + ")");
      }
      occText = names.join(", ");
    }
    tr.appendChild(makeCell(occText));

    roomsBody.appendChild(tr);
  }

  if (data.rooms.length === 0) {
    var emptyRoomRow = document.createElement("tr");
    var emptyRoomCell = makeCell("No rooms found in report.");
    emptyRoomCell.colSpan = 6;
    emptyRoomRow.appendChild(emptyRoomCell);
    roomsBody.appendChild(emptyRoomRow);
  }

  // --- 3. Separate students into Allocated, Waiting List, and Left ---
  var allocatedBody = document.getElementById("allocatedBody");
  var waitingBody = document.getElementById("waitingBody");
  var leftBody = document.getElementById("leftBody");
  allocatedBody.innerHTML = "";
  waitingBody.innerHTML = "";
  leftBody.innerHTML = "";

  var allocShown = 0;
  var waitShown = 0;
  var leftShown = 0;

  for (var i = 0; i < data.students.length; i++) {
    var s = data.students[i];
    var row = document.createElement("tr");

    if (s.status === "ALLOCATED") {
      row.appendChild(makeCell(s.id));
      row.appendChild(makeCell(s.name));
      row.appendChild(makeCell(s.gender));
      row.appendChild(makeCell("Y" + s.year));
      row.appendChild(makeCell(s.dept));
      row.appendChild(makeCell(Number(s.cgpa).toFixed(2)));
      row.appendChild(makeCell(s.distanceKm));
      row.appendChild(makeCell(s.needLevel));
      row.appendChild(makeCell(Number(s.score).toFixed(1)));
      row.appendChild(makeCell("Room " + s.roomNo));
      row.appendChild(makeStatusCell("ALLOCATED"));
      allocatedBody.appendChild(row);
      allocShown++;
    } else if (s.status === "WAITING") {
      row.appendChild(makeCell(s.id));
      row.appendChild(makeCell(s.name));
      row.appendChild(makeCell(s.gender));
      row.appendChild(makeCell("Y" + s.year));
      row.appendChild(makeCell(s.dept));
      row.appendChild(makeCell(Number(s.cgpa).toFixed(2)));
      row.appendChild(makeCell(s.distanceKm));
      row.appendChild(makeCell(s.needLevel));
      row.appendChild(makeCell(Number(s.score).toFixed(1)));
      row.appendChild(makeStatusCell("WAITING"));
      waitingBody.appendChild(row);
      waitShown++;
    } else {
      row.appendChild(makeCell(s.id));
      row.appendChild(makeCell(s.name));
      row.appendChild(makeCell("Y" + s.year));
      row.appendChild(makeCell(s.dept));
      row.appendChild(makeStatusCell("LEFT"));
      leftBody.appendChild(row);
      leftShown++;
    }
  }

  // If a table has no rows, show a short message instead of leaving it blank.
  if (allocShown === 0) {
    var r1 = document.createElement("tr");
    var c1 = makeCell("No allocated students.");
    c1.colSpan = 11;
    r1.appendChild(c1);
    allocatedBody.appendChild(r1);
  }
  if (waitShown === 0) {
    var r2 = document.createElement("tr");
    var c2 = makeCell("Waiting list is empty.");
    c2.colSpan = 10;
    r2.appendChild(c2);
    waitingBody.appendChild(r2);
  }
  document.getElementById("leftSection").hidden = (leftShown === 0);

  // --- 4. Special rules summary (T2 pairs, T3 floors, T4 conflicts) ---
  var pairsText = "None";
  if (Array.isArray(data.mutualPairs) && data.mutualPairs.length > 0) {
    var pairList = [];
    for (var p = 0; p < data.mutualPairs.length; p++) {
      var pair = data.mutualPairs[p];
      var where = pair.sameRoom ? "Room " + pair.roomNo : "not paired in a room";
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
}

// Loads data.json from the same folder using fetch().
// "async" / "await" tells JS to wait until the file finishes loading.
// "try" / "catch" catches errors (like missing file or broken JSON) without crashing.
async function loadDataJson() {
  document.getElementById("statusMsg").textContent = "Loading data.json...";
  try {
    // "?t=" + Date.now() prevents the browser from showing an old cached copy.
    var response = await fetch("data.json?t=" + Date.now());

    // If the file is missing (404) or server returned an error, stop and throw an error.
    if (!response.ok) {
      throw new Error("data.json not found (HTTP " + response.status + ").");
    }

    // Read the file text and convert it from JSON string into a JavaScript object.
    var text = await response.text();
    var data = JSON.parse(text);

    displayReport(data, "data.json");
  } catch (err) {
    showError("Could not read data.json: " + err.message);
  }
}

// Lets the user pick data.json manually (helpful when opening index.html directly via file://).
function handleManualFile(event) {
  var file = event.target.files[0];
  if (!file) return;

  // FileReader reads a file chosen by the user on their own computer.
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

// Connect buttons and file input to their functions ("event listeners").
document.getElementById("btnReload").addEventListener("click", loadDataJson);
document.getElementById("btnPrint").addEventListener("click", function () {
  window.print();
});
document.getElementById("fileInput").addEventListener("change", handleManualFile);

// Automatically try to load data.json when the page first opens.
loadDataJson();
