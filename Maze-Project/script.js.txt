// COMP-10184 - Mohawk College
// Maze Project
//
// @author Fiona Wilson
// @id 000877910
// 
// @author Phaedra Buzek
// @id 000907515
//
// Statement of Authorship:
// We, Fiona Wilson 000877910 and Phaedra Buzek 000907515 certify this material is our original work. 
// We have not shared this file. No other person's work has been used without due acknowledgement

// Grid dimensions
const ROWS = 15;
const COLS = 15;

// Choose positions for Start and End
// NOT border cells.
const startPos = { row: 1, col: 1 };                // S
const endPos = { row: ROWS - 2, col: COLS - 2 };    // E

/*
* Create game grid
* Add in position piece
*/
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

/*
* Show alert when game is completed
*/
function gameWon() {
  alert("Maze Completed!");

  const position = document.getElementById("position");
  // Clear old position
  position.removeAttribute("id");

  // Create new grid
  createGrid();
}

/*
* Move to new position 
* nextRow = row positon to move to
* nextCol = col position to move to
*/
function move(nextRow, nextCol) {
  const position = document.getElementById("position");
  
  // check if compeleted maze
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

/*
* Move position up
*/
function moveUp() {
  const position = document.getElementById("position");

  const row = parseInt(position.dataset.row);
  const col = parseInt(position.dataset.col);

  const nextRow = row - 1;
  const nextCol = col;

  move(nextRow, nextCol);
}


/*
* Move position left
*/
function moveLeft() {
  const position = document.getElementById("position");

  const row = parseInt(position.dataset.row);
  const col = parseInt(position.dataset.col);

  const nextRow = row;
  const nextCol = col - 1;

  move(nextRow, nextCol);
}


/*
* Move position right
*/
function moveRight() {
  const position = document.getElementById("position");

  const row = parseInt(position.dataset.row);
  const col = parseInt(position.dataset.col);

  const nextRow = row;
  const nextCol = col + 1;

  move(nextRow, nextCol);
}


/*
* Move position down
*/
function moveDown() {
  const position = document.getElementById("position");

  const row = parseInt(position.dataset.row);
  const col = parseInt(position.dataset.col);

  const nextRow = row + 1;
  const nextCol = col;

  move(nextRow, nextCol);
}


/*
* Get the potision from ESP32
*/
async function updateMove() {
  try {
    const response = await fetch('/get-remote');
    const direction = await response.text();

    switch (direction) {
      case "RESET":
        // Rebuild the maze and reset player to start
        createGrid();
        break;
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

// Create grid on DOM loaded
window.addEventListener("DOMContentLoaded", createGrid);

// Refresh every second
setInterval(updateMove, 500);

// Run once on load
updateMove();