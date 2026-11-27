#define ESP32

#include <Adafruit_GFX.h>
#include <MCUFRIEND_kbv.h>
#include <TouchScreen.h>

MCUFRIEND_kbv tft;

#define SCR_W 320
#define SCR_H 240

// Touch Pins
#define XP 26
#define XM 25
#define YP 27
#define YM 23

TouchScreen ts = TouchScreen(XP, YP, XM, YM, 300);

// Colors
#define BLACK   0x0000
#define WHITE   0xFFFF
#define RED     0xF800
#define GREEN   0x07E0
#define BLUE    0x001F
#define CYAN    0x07FF
#define MAGENTA 0xF81F
#define YELLOW  0xFFE0
#define DKGRAY  0x4208
#define GOLD    0xFE60

const uint16_t palette[] = {
  WHITE, RED, GREEN, BLUE, CYAN, MAGENTA, YELLOW, BLACK
};
const int NUM_COLORS = 8;

const int brushSizes[] = { 1, 3, 5, 8 };
const int NUM_BRUSHES = 4;

#define TOOLBAR_H    40   
#define PALETTE_W    30   
#define CANVAS_X     PALETTE_W
#define CANVAS_Y     TOOLBAR_H
#define CANVAS_W     (SCR_W - PALETTE_W)
#define CANVAS_H     (SCR_H - TOOLBAR_H)

uint16_t currentColor = WHITE;
int currentBrush = 1;  
bool eraserMode = false;
int prevTouchX = -1, prevTouchY = -1;

void drawToolbar() {
  tft.fillRect(0, 0, SCR_W, TOOLBAR_H, 0x2104); 
  
  // Brushes
  int bx = PALETTE_W + 5;
  for (int i = 0; i < NUM_BRUSHES; i++) {
    if (i == currentBrush) tft.fillRoundRect(bx - 1, 4, 32, 32, 4, GOLD);
    tft.fillRoundRect(bx, 5, 30, 30, 3, 0x2104);
    int r = brushSizes[i] / 2; if (r < 1) r = 1;
    tft.fillCircle(bx + 15, 20, r, WHITE);
    bx += 35;
  }
  
  // Eraser
  int ex = bx + 5;
  if (eraserMode) tft.fillRoundRect(ex - 1, 4, 42, 32, 4, RED);
  tft.fillRoundRect(ex, 5, 40, 30, 3, 0x3186);
  tft.setTextColor(WHITE); tft.setTextSize(1); 
  tft.setCursor(ex + 5, 16); tft.print("ERASE");

  // Clear Button
  int cx = SCR_W - 55;
  tft.fillRoundRect(cx, 5, 50, 30, 4, RED);
  tft.setTextColor(WHITE); 
  tft.setCursor(cx + 10, 16); tft.print("CLEAR");

  tft.drawFastHLine(0, TOOLBAR_H - 1, SCR_W, GOLD);
}

void drawPalette() {
  int cellH = CANVAS_H / NUM_COLORS;
  for (int i = 0; i < NUM_COLORS; i++) {
    int py = TOOLBAR_H + i * cellH;
    if (palette[i] == currentColor && !eraserMode) {
      tft.fillRect(0, py, PALETTE_W, cellH, WHITE);
      tft.fillRect(2, py + 2, PALETTE_W - 4, cellH - 4, palette[i]);
    } else {
      tft.fillRect(0, py, PALETTE_W, cellH, palette[i]);
      // Draw outline if black so we can see it
      if (palette[i] == BLACK) tft.drawRect(0, py, PALETTE_W, cellH, DKGRAY);
    }
    tft.drawFastHLine(0, py, PALETTE_W, DKGRAY);
  }
  tft.drawFastVLine(PALETTE_W - 1, TOOLBAR_H, CANVAS_H, GOLD);
}

void clearCanvas() {
  tft.fillRect(CANVAS_X, CANVAS_Y, CANVAS_W, CANVAS_H, BLACK);
  prevTouchX = -1; prevTouchY = -1;
}

void drawBrush(int x, int y) {
  uint16_t col = eraserMode ? BLACK : currentColor;
  int r = brushSizes[currentBrush];
  if (r <= 1) tft.drawPixel(x, y, col);
  else tft.fillCircle(x, y, r, col);
}

void drawBrushLine(int x0, int y0, int x1, int y1) {
  int dx = abs(x1 - x0), dy = abs(y1 - y0);
  int sx = (x0 < x1) ? 1 : -1, sy = (y0 < y1) ? 1 : -1;
  int err = dx - dy;
  int stepSkip = (brushSizes[currentBrush] <= 3) ? 1 : (brushSizes[currentBrush] / 3);
  int stepCounter = 0;
  while (true) {
    if (stepCounter % stepSkip == 0) drawBrush(x0, y0);
    stepCounter++;
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 > -dy) { err -= dy; x0 += sx; }
    if (e2 < dx) { err += dx; y0 += sy; }
  }
  drawBrush(x1, y1);
}

void setup() {
  uint16_t ID = tft.readID();
  if (ID == 0x0000 || ID == 0xFFFF || ID == 0xD3D3) ID = 0x9341;
  tft.begin(ID);
  tft.setRotation(1); 
  tft.fillScreen(BLACK);
  
  drawToolbar();
  drawPalette();
  clearCanvas();
}

void loop() {
  TSPoint p = ts.getPoint();
  
  pinMode(XM, OUTPUT); pinMode(YP, OUTPUT);
  pinMode(XP, OUTPUT); pinMode(YM, OUTPUT);
  digitalWrite(XP, HIGH); digitalWrite(YP, HIGH);

  // Use absolute value to fix ESP32 ADC math overflow at the bottom of the screen
  if (abs(p.z) > 20) {
    
    // Mapped perfectly for your 2.4 inch display
    int touchX = map(p.y, 626, -2208, 20, 300);
    int touchY = map(p.x, 436, -2153, 20, 220);

    touchX = constrain(touchX, 0, SCR_W - 1);
    touchY = constrain(touchY, 0, SCR_H - 1);

    // Toolbar Area (Top)
    if (touchY < TOOLBAR_H) {
      int bx = PALETTE_W + 5;
      for (int i = 0; i < NUM_BRUSHES; i++) {
        if (touchX >= bx && touchX <= bx + 30) {
          currentBrush = i; eraserMode = false; drawToolbar(); drawPalette(); delay(200); break;
        }
        bx += 35;
      }
      int ex = bx + 5;
      if (touchX >= ex && touchX <= ex + 40) {
        eraserMode = !eraserMode; drawToolbar(); drawPalette(); delay(200);
      }
      int cx = SCR_W - 55;
      if (touchX >= cx && touchX <= cx + 50) {
        clearCanvas(); delay(300);
      }
      prevTouchX = -1; prevTouchY = -1;
      return;
    }

    // Palette Area (Left)
    if (touchX < PALETTE_W && touchY >= TOOLBAR_H) {
      int cellH = CANVAS_H / NUM_COLORS;
      int idx = (touchY - TOOLBAR_H) / cellH;
      if (idx >= 0 && idx < NUM_COLORS) {
        currentColor = palette[idx]; eraserMode = false; drawToolbar(); drawPalette(); delay(200);
      }
      prevTouchX = -1; prevTouchY = -1;
      return;
    }

    // Canvas Area
    if (touchX >= CANVAS_X && touchY >= CANVAS_Y) {
      if (prevTouchX >= 0 && prevTouchY >= 0) drawBrushLine(prevTouchX, prevTouchY, touchX, touchY);
      else drawBrush(touchX, touchY);
      prevTouchX = touchX; prevTouchY = touchY;
    }
  } else {
    // Lifted finger
    prevTouchX = -1; prevTouchY = -1;
  }
}
