#define ESP32
#include <Adafruit_GFX.h>
#include <MCUFRIEND_kbv.h>
#include <TouchScreen.h>

MCUFRIEND_kbv tft;

// Touch Pins
#define XP 26
#define XM 25
#define YP 27
#define YM 23

TouchScreen ts = TouchScreen(XP, YP, XM, YM, 300);

// Colors
#define BLACK   0x0000
#define WHITE   0xFFFF
#define GREEN   0x07E0
#define RED     0xF800
#define LIGHT_SQ 0xDEFB // Beige
#define DARK_SQ  0x8330 // Brown
#define DKGRAY  0x4208

// Board State
// 0=Empty, 1=wP, 2=wR, 3=wN, 4=wB, 5=wQ, 6=wK
// - = Black pieces
int board[8][8];

int selectedX = -1;
int selectedY = -1;
bool whiteTurn = true;

void resetBoard() {
  int initialBoard[8][8] = {
    {-2, -3, -4, -5, -6, -4, -3, -2},
    {-1, -1, -1, -1, -1, -1, -1, -1},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 1,  1,  1,  1,  1,  1,  1,  1},
    { 2,  3,  4,  5,  6,  4,  3,  2}
  };
  for(int r=0; r<8; r++) {
    for(int c=0; c<8; c++) {
      board[r][c] = initialBoard[r][c];
    }
  }
  selectedX = -1;
  selectedY = -1;
  whiteTurn = true;
  drawFullBoard();
  drawUI();
}

void setup() {
  Serial.begin(115200);
  uint16_t ID = tft.readID();
  if (ID == 0x0000 || ID == 0xFFFF || ID == 0xD3D3) ID = 0x9341;
  tft.begin(ID);
  tft.setRotation(1); 
  tft.fillScreen(BLACK);
  
  resetBoard();
}

void drawSquare(int col, int row) {
  int x = col * 30;
  int y = row * 30;
  
  bool selected = (col == selectedX && row == selectedY);
  uint16_t color = selected ? GREEN : (((col + row) % 2 == 0) ? LIGHT_SQ : DARK_SQ);
  
  tft.fillRect(x, y, 30, 30, color);
  
  int p = board[row][col];
  if (p != 0) {
    char c = ' ';
    switch(abs(p)) {
      case 1: c = 'P'; break;
      case 2: c = 'R'; break;
      case 3: c = 'N'; break;
      case 4: c = 'B'; break;
      case 5: c = 'Q'; break;
      case 6: c = 'K'; break;
    }
    
    tft.setTextSize(3);
    
    // Draw shadow for visibility
    tft.setTextColor(DKGRAY);
    tft.setCursor(x + 5 + 1, y + 4 + 1);
    tft.print(c);
    
    // Draw piece
    tft.setTextColor(p > 0 ? WHITE : BLACK);
    tft.setCursor(x + 5, y + 4);
    tft.print(c);
  }
}

void drawFullBoard() {
  for(int r=0; r<8; r++) {
    for(int c=0; c<8; c++) {
      drawSquare(c, r);
    }
  }
}

void drawUI() {
  tft.fillRect(240, 0, 80, 240, 0x2104); // UI Background
  
  // Turn indicator
  tft.setTextSize(2);
  tft.setTextColor(WHITE);
  tft.setCursor(245, 20);
  tft.print("TURN:");
  
  tft.fillRect(245, 45, 70, 30, whiteTurn ? WHITE : BLACK);
  tft.drawRect(245, 45, 70, 30, DKGRAY);
  tft.setTextColor(whiteTurn ? BLACK : WHITE);
  tft.setTextSize(1);
  tft.setCursor(260, 55);
  tft.print(whiteTurn ? "WHITE" : "BLACK");
  
  // Reset Button
  tft.fillRect(245, 190, 70, 40, RED);
  tft.setTextColor(WHITE);
  tft.setTextSize(2);
  tft.setCursor(252, 202);
  tft.print("RESET");
}

bool isPathClear(int x0, int y0, int x1, int y1) {
  int dx = (x1 > x0) ? 1 : ((x1 < x0) ? -1 : 0);
  int dy = (y1 > y0) ? 1 : ((y1 < y0) ? -1 : 0);
  int x = x0 + dx;
  int y = y0 + dy;
  while (x != x1 || y != y1) {
    if (board[y][x] != 0) return false;
    x += dx;
    y += dy;
  }
  return true;
}

bool isValidMove(int fromX, int fromY, int toX, int toY) {
  int p = board[fromY][fromX];
  int target = board[toY][toX];
  
  // Cannot capture own piece
  if (target != 0) {
    if ((p > 0 && target > 0) || (p < 0 && target < 0)) return false;
  }
  
  int dx = abs(toX - fromX);
  int dy = abs(toY - fromY);
  int type = abs(p);
  
  if (type == 1) { // Pawn
    int dir = (p > 0) ? -1 : 1; // White moves up (-1 y), Black moves down (+1 y)
    if (dx == 0 && target == 0) { // Move forward
      if (toY - fromY == dir) return true;
      // Double move from start
      if ((p > 0 && fromY == 6 && toY == 4) || (p < 0 && fromY == 1 && toY == 3)) {
        if (board[fromY + dir][fromX] == 0) return true;
      }
    } else if (dx == 1 && (toY - fromY) == dir && target != 0) { // Capture diagonally
      return true;
    }
    return false;
  }
  
  if (type == 3) { // Knight
    if ((dx == 2 && dy == 1) || (dx == 1 && dy == 2)) return true;
    return false;
  }
  
  if (type == 4) { // Bishop
    if (dx == dy) return isPathClear(fromX, fromY, toX, toY);
    return false;
  }
  
  if (type == 2) { // Rook
    if (dx == 0 || dy == 0) return isPathClear(fromX, fromY, toX, toY);
    return false;
  }
  
  if (type == 5) { // Queen
    if (dx == dy || dx == 0 || dy == 0) return isPathClear(fromX, fromY, toX, toY);
    return false;
  }
  
  if (type == 6) { // King
    if (dx <= 1 && dy <= 1) return true;
    return false;
  }
  
  return false;
}

void loop() {
  TSPoint p = ts.getPoint();
  
  pinMode(XM, OUTPUT); pinMode(YP, OUTPUT);
  pinMode(XP, OUTPUT); pinMode(YM, OUTPUT);
  digitalWrite(XP, HIGH); digitalWrite(YP, HIGH);

  if (abs(p.z) > 20) {
    int touchX = map(p.y, 626, -2208, 20, 300);
    int touchY = map(p.x, 436, -2153, 20, 220);

    touchX = constrain(touchX, 0, 319);
    touchY = constrain(touchY, 0, 239);

    // Check Reset Button
    if (touchX >= 245 && touchX <= 315 && touchY >= 190 && touchY <= 230) {
      resetBoard();
      delay(500);
      return;
    }

    // Check Board Touch
    if (touchX < 240 && touchY < 240) {
      int col = touchX / 30;
      int row = touchY / 30;
      
      if (selectedX == -1) {
        // Select a piece
        int piece = board[row][col];
        if (piece != 0) {
          // Check if it's the correct player's turn
          if ((whiteTurn && piece > 0) || (!whiteTurn && piece < 0)) {
            selectedX = col;
            selectedY = row;
            drawSquare(selectedX, selectedY); // Draw green highlight
          }
        }
      } else {
        // Move or Deselect
        if (col == selectedX && row == selectedY) {
          // Deselect
          int oldX = selectedX, oldY = selectedY;
          selectedX = -1; selectedY = -1;
          drawSquare(oldX, oldY);
        } else {
          // Attempt move
          if (isValidMove(selectedX, selectedY, col, row)) {
            // Execute move
            board[row][col] = board[selectedY][selectedX];
            board[selectedY][selectedX] = 0;
            
            int oldX = selectedX, oldY = selectedY;
            selectedX = -1; selectedY = -1;
            
            drawSquare(oldX, oldY);
            drawSquare(col, row);
            
            whiteTurn = !whiteTurn;
            drawUI();
          } else {
            // Invalid move, try selecting a different piece
            int piece = board[row][col];
            if ((whiteTurn && piece > 0) || (!whiteTurn && piece < 0)) {
              int oldX = selectedX, oldY = selectedY;
              selectedX = col;
              selectedY = row;
              drawSquare(oldX, oldY);
              drawSquare(selectedX, selectedY);
            }
          }
        }
      }
      delay(200); // Debounce
    }
  }
}
