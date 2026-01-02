#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <SPI.h>

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite graphSprite = TFT_eSprite(&tft);  // Sprite for smooth graph rendering

// Touchscreen pins for ESP32-2432S028R (CYD)
#define XPT2046_IRQ 36
#define XPT2046_MOSI 32
#define XPT2046_MISO 39
#define XPT2046_CLK 25
#define XPT2046_CS 33

SPIClass touchscreenSPI = SPIClass(VSPI);
XPT2046_Touchscreen touchscreen(XPT2046_CS, XPT2046_IRQ);

// Screen dimensions (Landscape mode: 320x240)
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

// Color definitions
#define COLOR_BG 0xFFFF          // White background
#define COLOR_GRID 0xD6BA        // Light gray grid
#define COLOR_CURRENT 0xF800     // Red for Current
#define COLOR_VOLTAGE 0x07E0     // Green for Voltage
#define COLOR_POWER 0x001F       // Blue for Power
#define COLOR_TEXT 0x0000        // Black text
#define COLOR_BUTTON 0x5AEB      // Light blue button
#define COLOR_BUTTON_BORDER 0x2965  // Dark blue border

// Graph settings
#define GRAPH_X 15
#define GRAPH_Y 45
#define GRAPH_WIDTH 290
#define GRAPH_HEIGHT 130
#define MAX_DATA_POINTS 60

// Button settings
#define BUTTON_WIDTH 60
#define BUTTON_HEIGHT 25
#define BUTTON_Y 210

// Solar cell data arrays
float currentData[MAX_DATA_POINTS];
float voltageData[MAX_DATA_POINTS];
float powerData[MAX_DATA_POINTS];
int dataIndex = 0;

// Current sensor values
float currentCurrent = 0.0;
float currentVoltage = 0.0;
float currentPower = 0.0;

// Screen state
int currentPage = 0;  // 0 = Current/Voltage, 1 = Power
bool needsRedraw = true;
bool needsFullRedraw = true;  // For full screen redraw on page change

// Time tracking
unsigned long lastUpdate = 0;
unsigned long lastDataUpdate = 0;
unsigned long lastTouchTime = 0;

// Touch calibration for landscape mode (rotation 1)
// These values map raw touch coordinates to screen coordinates
#define TS_MINX 200
#define TS_MINY 200
#define TS_MAXX 3700
#define TS_MAXY 3700

// Function declarations
void drawPage0();
void drawPage1();
void drawGraph(int graphType);
void updateSensorData();
void drawButtons();
void checkButtonPress();

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("Solar Cell Monitor Starting...");

  // Turn on backlight
  #ifdef TFT_BL
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);
    Serial.println("Backlight turned ON");
  #endif

  // Initialize TFT
  tft.init();
  tft.setRotation(1);  // Landscape mode (320x240)

  // Clear screen
  tft.fillScreen(COLOR_BG);
  delay(100);

  // Initialize touchscreen
  touchscreenSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  touchscreen.begin(touchscreenSPI);
  touchscreen.setRotation(1);  // Match TFT rotation
  Serial.println("Touchscreen initialized");

  // Initialize data arrays
  for (int i = 0; i < MAX_DATA_POINTS; i++) {
    currentData[i] = 0;
    voltageData[i] = 0;
    powerData[i] = 0;
  }

  // Create sprite for graph area (off-screen buffer for flicker-free rendering)
  graphSprite.createSprite(GRAPH_WIDTH + 2, GRAPH_HEIGHT + 2);
  Serial.println("Graph sprite created");

  Serial.println("Solar Cell Monitor Initialized");

  // Draw initial screen
  tft.fillScreen(COLOR_BG);
  needsRedraw = true;
}

void loop() {
  unsigned long currentMillis = millis();

  // Check for touch input
  checkButtonPress();

  // Update sensor data every 500ms
  if (currentMillis - lastDataUpdate >= 500) {
    updateSensorData();
    needsRedraw = true;
    lastDataUpdate = currentMillis;
  }

  // Redraw screen (throttled to reduce flicker)
  if (needsRedraw && (currentMillis - lastUpdate >= 200)) {  // Increased to 200ms for smoother updates
    if (currentPage == 0) {
      drawPage0();
    } else {
      drawPage1();
    }
    needsRedraw = false;
    needsFullRedraw = false;
    lastUpdate = currentMillis;
  }
}

void updateSensorData() {
  // Simulate solar cell sensor readings with realistic variations
  // In real application, replace with actual sensor readings

  float timeOfDay = (millis() / 1000.0) * 0.1;
  float solarIntensity = (sin(timeOfDay) + 1.0) / 2.0; // 0.0 to 1.0

  // Simulate Current (0-8 A)
  currentCurrent = 3.5 + solarIntensity * 4.0 + random(-50, 50) / 100.0;
  currentCurrent = constrain(currentCurrent, 0, 8);

  // Simulate Voltage (18-24 V)
  currentVoltage = 20.0 + solarIntensity * 3.5 + random(-30, 30) / 100.0;
  currentVoltage = constrain(currentVoltage, 18, 24);

  // Calculate Power (kW)
  currentPower = (currentCurrent * currentVoltage) / 1000.0;

  // Store data
  currentData[dataIndex] = currentCurrent;
  voltageData[dataIndex] = currentVoltage;
  powerData[dataIndex] = currentPower;

  dataIndex = (dataIndex + 1) % MAX_DATA_POINTS;

  // Debug output
  Serial.printf("Current: %.2fA, Voltage: %.2fV, Power: %.3fkW\n",
                currentCurrent, currentVoltage, currentPower);
}

void drawPage0() {
  // Only clear and redraw static elements on full redraw (page change)
  if (needsFullRedraw) {
    tft.fillScreen(COLOR_BG);

    // Draw title
    tft.setTextColor(COLOR_TEXT, COLOR_BG);
    tft.setTextSize(2);
    tft.setCursor(10, 5);
    tft.print("Solar Monitor");

    tft.setTextSize(1);
    tft.setCursor(10, 25);
    tft.print("Current & Voltage");

    // Draw buttons
    drawButtons();
  }

  // Draw current time indicator (small area update)
  tft.setTextSize(1);
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.fillRect(250, 8, 60, 10, COLOR_BG);
  tft.setCursor(250, 8);
  char timeStr[10];
  sprintf(timeStr, "%02d:%02d", (millis() / 60000) % 60, (millis() / 1000) % 60);
  tft.print(timeStr);

  // Draw graph for Current and Voltage (using sprite - no flicker!)
  drawGraph(0);

  // Update legend values (small area update)
  int legendY = GRAPH_Y + GRAPH_HEIGHT + 8;
  tft.setTextSize(1);

  tft.fillRect(GRAPH_X, legendY, 10, 6, COLOR_CURRENT);
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.fillRect(GRAPH_X + 15, legendY - 1, 100, 10, COLOR_BG);
  tft.setCursor(GRAPH_X + 15, legendY);
  tft.printf("Current: %.2f A", currentCurrent);

  tft.fillRect(GRAPH_X + 150, legendY, 10, 6, COLOR_VOLTAGE);
  tft.fillRect(GRAPH_X + 165, legendY - 1, 100, 10, COLOR_BG);
  tft.setCursor(GRAPH_X + 165, legendY);
  tft.printf("Voltage: %.2f V", currentVoltage);
}

void drawPage1() {
  // Only clear and redraw static elements on full redraw (page change)
  if (needsFullRedraw) {
    tft.fillScreen(COLOR_BG);

    // Draw title
    tft.setTextColor(COLOR_TEXT, COLOR_BG);
    tft.setTextSize(2);
    tft.setCursor(10, 5);
    tft.print("Solar Monitor");

    tft.setTextSize(1);
    tft.setCursor(10, 25);
    tft.print("Power Output");

    // Draw buttons
    drawButtons();
  }

  // Draw current time indicator (small area update)
  tft.setTextSize(1);
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.fillRect(250, 8, 60, 10, COLOR_BG);
  tft.setCursor(250, 8);
  char timeStr[10];
  sprintf(timeStr, "%02d:%02d", (millis() / 60000) % 60, (millis() / 1000) % 60);
  tft.print(timeStr);

  // Draw graph for Power (using sprite - no flicker!)
  drawGraph(1);

  // Update legend values (small area update)
  int legendY = GRAPH_Y + GRAPH_HEIGHT + 8;
  tft.setTextSize(1);

  tft.fillRect(GRAPH_X, legendY, 10, 6, COLOR_POWER);
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.fillRect(GRAPH_X + 15, legendY - 1, 120, 10, COLOR_BG);
  tft.setCursor(GRAPH_X + 15, legendY);
  tft.printf("Power: %.3f kW", currentPower);
}

void drawGraph(int graphType) {
  // Clear sprite buffer
  graphSprite.fillSprite(COLOR_BG);

  // Draw graph border in sprite
  graphSprite.drawRect(0, 0, GRAPH_WIDTH + 2, GRAPH_HEIGHT + 2, COLOR_TEXT);

  // Draw grid lines in sprite
  for (int i = 0; i <= 4; i++) {
    int y = 1 + (GRAPH_HEIGHT * i / 4);
    graphSprite.drawFastHLine(1, y, GRAPH_WIDTH, COLOR_GRID);
  }
  for (int i = 0; i <= 5; i++) {
    int x = 1 + (GRAPH_WIDTH * i / 5);
    graphSprite.drawFastVLine(x, 1, GRAPH_HEIGHT, COLOR_GRID);
  }

  // Draw data lines in sprite
  for (int i = 1; i < MAX_DATA_POINTS; i++) {
    int idx1 = (dataIndex + i - 1) % MAX_DATA_POINTS;
    int idx2 = (dataIndex + i) % MAX_DATA_POINTS;

    int x1 = 1 + ((i - 1) * GRAPH_WIDTH / MAX_DATA_POINTS);
    int x2 = 1 + (i * GRAPH_WIDTH / MAX_DATA_POINTS);

    if (graphType == 0) {
      // Page 0: Current and Voltage

      // Current line (0-8A scale)
      float normalizedCurrent1 = constrain(currentData[idx1] / 8.0, 0.0, 1.0);
      float normalizedCurrent2 = constrain(currentData[idx2] / 8.0, 0.0, 1.0);
      int y1_current = 1 + GRAPH_HEIGHT - (normalizedCurrent1 * GRAPH_HEIGHT);
      int y2_current = 1 + GRAPH_HEIGHT - (normalizedCurrent2 * GRAPH_HEIGHT);
      graphSprite.drawLine(x1, y1_current, x2, y2_current, COLOR_CURRENT);

      // Voltage line (18-24V scale, normalized to 0-1)
      float normalizedVoltage1 = constrain((voltageData[idx1] - 18.0) / 6.0, 0.0, 1.0);
      float normalizedVoltage2 = constrain((voltageData[idx2] - 18.0) / 6.0, 0.0, 1.0);
      int y1_voltage = 1 + GRAPH_HEIGHT - (normalizedVoltage1 * GRAPH_HEIGHT);
      int y2_voltage = 1 + GRAPH_HEIGHT - (normalizedVoltage2 * GRAPH_HEIGHT);
      graphSprite.drawLine(x1, y1_voltage, x2, y2_voltage, COLOR_VOLTAGE);

    } else {
      // Page 1: Power only

      // Power line (0-0.2kW scale)
      float normalizedPower1 = constrain(powerData[idx1] / 0.2, 0.0, 1.0);
      float normalizedPower2 = constrain(powerData[idx2] / 0.2, 0.0, 1.0);
      int y1_power = 1 + GRAPH_HEIGHT - (normalizedPower1 * GRAPH_HEIGHT);
      int y2_power = 1 + GRAPH_HEIGHT - (normalizedPower2 * GRAPH_HEIGHT);
      graphSprite.drawLine(x1, y1_power, x2, y2_power, COLOR_POWER);
    }
  }

  // Push sprite to screen in one operation (no flicker!)
  graphSprite.pushSprite(GRAPH_X - 1, GRAPH_Y - 1);
}

void drawButtons() {
  // Draw BACK button (bottom left)
  int backX = 10;
  tft.fillRoundRect(backX, BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT, 5, COLOR_BUTTON);
  tft.drawRoundRect(backX, BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT, 5, COLOR_BUTTON_BORDER);
  tft.setTextColor(COLOR_TEXT, COLOR_BUTTON);
  tft.setTextSize(1);
  tft.setCursor(backX + 15, BUTTON_Y + 9);
  tft.print("BACK");

  // Draw page indicator (center)
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.setCursor(140, BUTTON_Y + 9);
  tft.printf("Page %d/2", currentPage + 1);

  // Draw NEXT button (bottom right)
  int nextX = SCREEN_WIDTH - BUTTON_WIDTH - 10;
  tft.fillRoundRect(nextX, BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT, 5, COLOR_BUTTON);
  tft.drawRoundRect(nextX, BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT, 5, COLOR_BUTTON_BORDER);
  tft.setTextColor(COLOR_TEXT, COLOR_BUTTON);
  tft.setCursor(nextX + 15, BUTTON_Y + 9);
  tft.print("NEXT");
}

void checkButtonPress() {
  // Check if touchscreen was touched
  if (touchscreen.tirqTouched() && touchscreen.touched()) {
    // Debounce - ignore touches within 300ms of last touch
    unsigned long currentMillis = millis();
    if (currentMillis - lastTouchTime < 300) {
      return;
    }
    lastTouchTime = currentMillis;

    // Get touch coordinates
    TS_Point p = touchscreen.getPoint();

    // Try different mapping combinations to find the correct one
    // Map 1: Original (swap X/Y)
    int x1 = map(p.y, TS_MINY, TS_MAXY, 0, SCREEN_WIDTH);
    int y1 = map(p.x, TS_MINX, TS_MAXX, SCREEN_HEIGHT, 0);

    // Map 2: No swap
    int x2 = map(p.x, TS_MINX, TS_MAXX, 0, SCREEN_WIDTH);
    int y2 = map(p.y, TS_MINY, TS_MAXY, 0, SCREEN_HEIGHT);

    // Map 3: Swap with different inversion
    int x3 = map(p.y, TS_MINY, TS_MAXY, SCREEN_WIDTH, 0);
    int y3 = map(p.x, TS_MINX, TS_MAXX, 0, SCREEN_HEIGHT);

    // Map 4: No swap with inversion
    int x4 = map(p.x, TS_MINX, TS_MAXX, SCREEN_WIDTH, 0);
    int y4 = map(p.y, TS_MINY, TS_MAXY, SCREEN_HEIGHT, 0);

    Serial.printf("\n=== Touch Debug ===\n");
    Serial.printf("Raw: X=%d, Y=%d\n", p.x, p.y);
    Serial.printf("Map1 (swap):     X=%d, Y=%d\n", x1, y1);
    Serial.printf("Map2 (no swap):  X=%d, Y=%d\n", x2, y2);
    Serial.printf("Map3 (swap inv): X=%d, Y=%d\n", x3, y3);
    Serial.printf("Map4 (inv):      X=%d, Y=%d\n", x4, y4);

    // Use the original mapping for now
    int x = x1;
    int y = y1;

    // Constrain to screen bounds
    x = constrain(x, 0, SCREEN_WIDTH - 1);
    y = constrain(y, 0, SCREEN_HEIGHT - 1);

    // Define button positions
    int backX = 10;
    int nextX = SCREEN_WIDTH - BUTTON_WIDTH - 10;  // 320 - 60 - 10 = 250

    Serial.printf("\nUsing: X=%d, Y=%d\n", x, y);
    Serial.printf("BACK button: X[%d-%d], Y[%d-%d]\n", backX, backX + BUTTON_WIDTH, BUTTON_Y, BUTTON_Y + BUTTON_HEIGHT);
    Serial.printf("NEXT button: X[%d-%d], Y[%d-%d]\n", nextX, nextX + BUTTON_WIDTH, BUTTON_Y, BUTTON_Y + BUTTON_HEIGHT);

    // Expanded hit areas
    int expandedMargin = 15;

    // Check if BACK button was pressed
    if (x >= (backX - expandedMargin) && x <= (backX + BUTTON_WIDTH + expandedMargin) &&
        y >= (BUTTON_Y - expandedMargin) && y <= (BUTTON_Y + BUTTON_HEIGHT + expandedMargin)) {
      Serial.println(">>> BACK PRESSED <<<\n");
      currentPage = (currentPage - 1 + 2) % 2;
      needsFullRedraw = true;
      needsRedraw = true;
      return;
    }

    // Check if NEXT button was pressed
    if (x >= (nextX - expandedMargin) && x <= (nextX + BUTTON_WIDTH + expandedMargin) &&
        y >= (BUTTON_Y - expandedMargin) && y <= (BUTTON_Y + BUTTON_HEIGHT + expandedMargin)) {
      Serial.println(">>> NEXT PRESSED <<<\n");
      currentPage = (currentPage + 1) % 2;
      needsFullRedraw = true;
      needsRedraw = true;
      return;
    }

    // Simplified: Any touch in bottom half switches page
    if (y > SCREEN_HEIGHT / 2) {
      if (x < SCREEN_WIDTH / 2) {
        Serial.println(">>> BACK PRESSED (left half) <<<\n");
        currentPage = (currentPage - 1 + 2) % 2;
      } else {
        Serial.println(">>> NEXT PRESSED (right half) <<<\n");
        currentPage = (currentPage + 1) % 2;
      }
      needsFullRedraw = true;
      needsRedraw = true;
      return;
    }

    Serial.println("Touch outside button areas\n");
  }
}
