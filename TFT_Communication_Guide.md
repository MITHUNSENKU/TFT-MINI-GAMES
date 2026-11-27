# TFT Display Communication Guide

This guide explains how to communicate with the TFT display using the configuration from your `tft_check_disp.ino` file. It covers the necessary libraries, hardware configuration, initialization, drawing to the screen, and reading touch inputs.

## 1. Required Libraries

To communicate with this specific TFT display and its touch controller on an ESP32, you need the following libraries:

```cpp
#include <Adafruit_GFX.h>    // Core graphics library for drawing shapes, text, etc.
#include <MCUFRIEND_kbv.h>   // Hardware-specific library for the TFT display controller
#include <TouchScreen.h>     // Library to read analog resistive touch screens
```

## 2. Hardware Configuration (Pins & Resolution)

Based on your code, the display resolution is **320x240** (when rotated to landscape). 
The touch screen uses specific pins on the ESP32:

```cpp
// Display dimensions
#define SCR_W 320
#define SCR_H 240

// Touch Screen Pins
#define XP 26 // X+ (Must be an analog pin)
#define XM 25 // X- (Can be a digital pin)
#define YP 27 // Y+ (Must be an analog pin)
#define YM 23 // Y- (Can be a digital pin)
```

### Instantiating the Objects
You must create global objects for both the TFT display and the Touch Screen controller:

```cpp
MCUFRIEND_kbv tft;
// 300 is the resistance across the X plate (in ohms). You can adjust this if touch is inaccurate.
TouchScreen ts = TouchScreen(XP, YP, XM, YM, 300); 
```

## 3. Initialization (Setup)

To initialize the display properly, you need to read the TFT driver's ID and pass it to `begin()`. 

```cpp
void setup() {
  // 1. Read the display controller ID
  uint16_t ID = tft.readID();
  
  // 2. Fallback to a known driver (like ILI9341) if the ID is not read correctly
  if (ID == 0x0000 || ID == 0xFFFF || ID == 0xD3D3) {
    ID = 0x9341;
  }
  
  // 3. Start the display with the ID
  tft.begin(ID);
  
  // 4. Set the rotation (0 = Portrait, 1 = Landscape, 2 = Portrait Inverted, 3 = Landscape Inverted)
  tft.setRotation(1); 
  
  // 5. Clear the screen to a default color (e.g., Black)
  tft.fillScreen(0x0000); 
}
```

## 4. Drawing to the Display

Communication for drawing is handled by the `MCUFRIEND_kbv` object (`tft`), which inherits from `Adafruit_GFX`. Colors are defined in 16-bit format (RGB565).

### Common Color Definitions
```cpp
#define BLACK   0x0000
#define WHITE   0xFFFF
#define RED     0xF800
#define GREEN   0x07E0
#define BLUE    0x001F
```

### Common Drawing Commands
```cpp
// Draw a single pixel
tft.drawPixel(x, y, color);

// Draw a filled rectangle
tft.fillRect(x, y, width, height, color);

// Draw an outlined rectangle
tft.drawRect(x, y, width, height, color);

// Draw a filled circle
tft.fillCircle(x, y, radius, color);

// Draw a horizontal or vertical line (optimized, faster than drawLine)
tft.drawFastHLine(x, y, width, color);
tft.drawFastVLine(x, y, height, color);

// Write text
tft.setTextColor(WHITE);
tft.setTextSize(2);
tft.setCursor(x, y);
tft.print("Hello World!");
```

## 5. Reading Touch Input

Reading the touch screen requires a few specific steps because the touch screen shares pins with the TFT display. When you read the touch point, the pin modes are changed. You **must** set them back to `OUTPUT` before attempting to draw anything else on the screen.

```cpp
void loop() {
  // 1. Read the touch coordinates
  TSPoint p = ts.getPoint();
  
  // 2. IMPORTANT: Restore pin modes for the TFT display to work again!
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);
  pinMode(XP, OUTPUT);
  pinMode(YM, OUTPUT);
  digitalWrite(XP, HIGH);
  digitalWrite(YP, HIGH);

  // 3. Check if the screen is actually being touched (z > threshold)
  // We use abs(p.z) to avoid overflow issues on ESP32 ADCs
  if (abs(p.z) > 20) {
    
    // 4. Map the raw analog values to actual screen coordinates
    // These calibration values (626, -2208, 436, -2153) are specific to your display configuration
    int touchX = map(p.y, 626, -2208, 20, 300);
    int touchY = map(p.x, 436, -2153, 20, 220);

    // 5. Constrain to ensure values stay within the screen bounds
    touchX = constrain(touchX, 0, 319);
    touchY = constrain(touchY, 0, 239);

    // -- You can now use touchX and touchY for your logic --
  }
}
```

### Summary of Communication Flow:
1. **To Display:** Use the `tft` object methods (`fillScreen`, `fillRect`, `print`, etc.).
2. **From Touch:** Use `ts.getPoint()` to read coordinates, but **always** reset the pins (`XM`, `YP`, `XP`, `YM`) to `OUTPUT` immediately after reading. Otherwise, subsequent display drawing commands will fail or cause visual artifacts.
