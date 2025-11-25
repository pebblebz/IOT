const ROWS = 15;
const COLS = 15;

function createGrid() {
  const board = document.getElementById('gameBoard');
  if (!board) return;

  // Clear anything that might already be inside
  board.innerHTML = '';

  for (let row = 0; row < ROWS; row++) {
    for (let col = 0; col < COLS; col++) {
        if (row == 0 && col == 2) {
            cell.innerHTML = "S";
        }
      const cell = document.createElement('div');
      cell.classList.add('cell');

      // Optional: store coordinates on the element
      cell.dataset.row = row;
      cell.dataset.col = col;

      board.appendChild(cell);
    }
  }
}

// Run once the page has loaded
window.addEventListener('DOMContentLoaded', createGrid);
