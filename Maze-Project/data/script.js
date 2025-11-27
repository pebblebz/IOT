const ROWS = 15;
const COLS = 15;

// Choose positions for S and E
// These must NOT be border cells.
const startPos = { row: 1, col: 1 };         // S
const endPos = { row: ROWS - 2, col: COLS - 2 }; // E

function createGrid() {
  const board = document.getElementById("gameBoard");
  board.innerHTML = "";

  for (let row = 0; row < ROWS; row++) {
    for (let col = 0; col < COLS; col++) {
      const cell = document.createElement("div");
      cell.classList.add("cell");

      // BORDER CELLS → '#'
      if (row === 0 || col === 0 || row === ROWS - 1 || col === COLS - 1) {
        cell.textContent = "#";
        cell.classList.add("wall");
      }
      // START POSITION → 'S'
      else if (row === startPos.row && col === startPos.col) {
        cell.textContent = "S";
        cell.classList.add("start");
        cell.setAttribute("id", "position");
        // cell.id("position")
      }
      // END POSITION → 'E'
      else if (row === endPos.row && col === endPos.col) {
        cell.textContent = "E";
        cell.classList.add("end");
      }
      else if ((row % 3 == 0 && col % 2 == 0) || (col % 3 == 0 && row % 2 == 0) || (col % 4 == 0 && row % 4 == 0) || (row % 5 == 0 && col % 2 == 0)) {
        cell.textContent = "#";
        cell.classList.add("wall");
      }
      // Otherwise empty space
      else {
        cell.textContent = "";
      }

      // Save coordinates
      cell.dataset.row = row;
      cell.dataset.col = col;

      board.appendChild(cell);
    }
  }
}

function gameWon() {
  alert("Maze Completed!");

  const position = document.getElementById("position");
  // Clear old position
  position.removeAttribute("id");

  // Create new grid
  createGrid();
}

function move(nextRow, nextCol) {
  const position = document.getElementById("position");
  
  if (position.classList.contains("end")) {
    gameWon();
    return;
  }

  const nextCell = document.querySelector(
    `.cell[data-row='${nextRow}'][data-col='${nextCol}']`
  );

  // If next cell exists AND is not a wall
  if (nextCell && !nextCell.classList.contains("wall")) {

    // Clear old position
    position.removeAttribute("id");

    // Move player to new cell
    nextCell.id = "position";

  } else {
    console.log("Blocked!");
  }
}

function moveUp() {
  const position = document.getElementById("position");

  const row = parseInt(position.dataset.row);
  const col = parseInt(position.dataset.col);

  const nextRow = row - 1;
  const nextCol = col;

  move(nextRow, nextCol);
}


function moveLeft() {
  const position = document.getElementById("position");

  const row = parseInt(position.dataset.row);
  const col = parseInt(position.dataset.col);

  const nextRow = row;
  const nextCol = col - 1;

  move(nextRow, nextCol);
}

function moveRight() {
  const position = document.getElementById("position");

  const row = parseInt(position.dataset.row);
  const col = parseInt(position.dataset.col);

  const nextRow = row;
  const nextCol = col + 1;

  move(nextRow, nextCol);
}

function moveDown() {
  const position = document.getElementById("position");

  const row = parseInt(position.dataset.row);
  const col = parseInt(position.dataset.col);

  const nextRow = row + 1;
  const nextCol = col;

  move(nextRow, nextCol);
}


window.addEventListener("DOMContentLoaded", createGrid);

async function updateMove() {
  try {
    const response = await fetch('/get-remote');
    const direction = await response.text();

    switch (direction) {
      case "UP":
        moveUp();
        break;
      case "DOWN":
        moveDown();
        break;
      case "LEFT":
        moveLeft();
        break;
      case "RIGHT":
        moveRight();
        break;
      case "NONE":
        break;
      default:
        break;
    }
  } catch (error) {
    console.error('Error fetching data:', error);
  }
}

// Refresh every second
setInterval(updateMove, 1000);
// Run once on load
updateMove();