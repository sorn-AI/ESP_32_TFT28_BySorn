# ESP32 Solar Cell Monitor with 2.8" TFT Display

![ESP32 Solar Monitor](https://img.shields.io/badge/ESP32-Solar%20Monitor-blue)
![PlatformIO](https://img.shields.io/badge/PlatformIO-Arduino-orange)
![License](https://img.shields.io/badge/License-MIT-green)

โปรเจคระบบติดตามข้อมูล Solar Cell แบบ Real-time บนจอ TFT 2.8 นิ้ว พร้อม Touchscreen

## 📸 Features

- ✅ **Flicker-Free Display** - ใช้ Sprite Buffer เพื่อการแสดงผลที่ไม่กระพริบ
- ✅ **Real-time Graphs** - กราฟแสดงค่า Current, Voltage และ Power
- ✅ **Touch Navigation** - เปลี่ยนหน้าจอด้วยการสัมผัส
- ✅ **Two-Page Interface** - หน้า 1: Current & Voltage, หน้า 2: Power
- ✅ **Optimized Performance** - Partial screen updates และ throttled refresh

## 🔧 Hardware

### Board
- **ESP32-2432S028R** (Cheap Yellow Display - CYD)
- ESP32 240MHz, 320KB RAM, 4MB Flash

### Display
- **ILI9341** 2.8" TFT LCD
- Resolution: 240x320 pixels
- Orientation: Landscape (320x240)

### Touch
- **XPT2046** Resistive Touchscreen

## 📌 Pin Configuration

### TFT Display
| Function | GPIO |
|----------|------|
| MISO     | 12   |
| MOSI     | 13   |
| SCLK     | 14   |
| CS       | 15   |
| DC       | 2    |
| RST      | -1   |
| BL       | 21   |

### Touchscreen
| Function | GPIO |
|----------|------|
| IRQ      | 36   |
| MOSI     | 32   |
| MISO     | 39   |
| CLK      | 25   |
| CS       | 33   |

## 📚 Dependencies

- [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) v2.5.43
- [XPT2046_Touchscreen](https://github.com/PaulStoffregen/XPT2046_Touchscreen) v1.4.0
- SPI (Built-in)

## 🚀 Installation

### 1. Clone Repository
```bash
git clone https://github.com/[your-username]/ESP_32_TFT28_BySorn.git
cd ESP_32_TFT28_BySorn
```

### 2. Install PlatformIO
- Install [VS Code](https://code.visualstudio.com/)
- Install [PlatformIO IDE extension](https://platformio.org/install/ide?install=vscode)

### 3. Build and Upload
```bash
# Build project
platformio run

# Upload to ESP32
platformio run --target upload

# Monitor serial output
platformio device monitor -b 115200
```

## 💻 Usage

### Touch Controls
- **BACK Button** (Left) - ย้อนกลับหน้าก่อนหน้า
- **NEXT Button** (Right) - ไปหน้าถัดไป
- **Fallback**: กดครึ่งล่างซ้าย = BACK, กดครึ่งล่างขวา = NEXT

### Display Pages
**Page 1: Current & Voltage**
- กราฟแสดงกระแสไฟฟ้า (0-8A) - สีแดง
- กราฟแสดงแรงดันไฟฟ้า (18-24V) - สีเขียว

**Page 2: Power Output**
- กราฟแสดงกำลังไฟฟ้า (0-0.2kW) - สีน้ำเงิน

## 🎯 Technical Highlights

### Flicker-Free Rendering
ใช้ **TFT_eSprite** (off-screen buffer) เพื่อลดการกระพริบ:

```cpp
// Create sprite buffer
TFT_eSprite graphSprite = TFT_eSprite(&tft);
graphSprite.createSprite(292, 132);

// Draw to buffer (off-screen)
graphSprite.fillSprite(COLOR_BG);
graphSprite.drawLine(x1, y1, x2, y2, COLOR);

// Push to display in one operation
graphSprite.pushSprite(x, y);
```

### Smart Updates
- **Full Screen Clear**: เฉพาะตอนเปลี่ยนหน้า
- **Partial Updates**: อัปเดตเฉพาะพื้นที่ที่เปลี่ยน
- **Throttled Refresh**: 200ms interval

### Touch Calibration
```cpp
// Landscape mode coordinate mapping
int x = map(p.y, TS_MINY, TS_MAXY, 0, SCREEN_WIDTH);
int y = map(p.x, TS_MINX, TS_MAXX, SCREEN_HEIGHT, 0);
```

## 📊 Performance

```
RAM Usage:   23,748 bytes (7.2%)
Flash Usage: 341,789 bytes (26.1%)
Sprite Buffer: ~77 KB
Update Rate: 500ms (sensor) / 200ms (display)
```

## 🔄 Program Flow

```
┌─────────────┐
│   setup()   │
│  Initialize │
└──────┬──────┘
       │
       ▼
┌─────────────────────────┐
│       loop()            │
├─────────────────────────┤
│ Every 500ms:            │
│ → updateSensorData()    │
│                         │
│ Continuous:             │
│ → checkButtonPress()    │
│                         │
│ Every 200ms:            │
│ → drawPage0/1()         │
│   └─ drawGraph()        │
│      (sprite buffer)    │
└─────────────────────────┘
```

## 🛠️ Customization

### Change Graph Scale
```cpp
// In drawGraph() function
// Current: 0-8A
float normalizedCurrent = constrain(currentData[idx] / 8.0, 0.0, 1.0);

// Voltage: 18-24V
float normalizedVoltage = constrain((voltageData[idx] - 18.0) / 6.0, 0.0, 1.0);

// Power: 0-0.2kW
float normalizedPower = constrain(powerData[idx] / 0.2, 0.0, 1.0);
```

### Change Update Speed
```cpp
// In loop() function
if (currentMillis - lastDataUpdate >= 500) {  // Change this value
    updateSensorData();
}

if (needsRedraw && (currentMillis - lastUpdate >= 200)) {  // Change this value
    drawPage();
}
```

### Change Number of Data Points
```cpp
// In main.cpp
#define MAX_DATA_POINTS 60  // Change this value (30, 60, 120, etc.)
```

## 🔮 Future Enhancements

- [ ] Real sensor integration (INA219/INA226)
- [ ] SD card data logging
- [ ] WiFi connectivity
- [ ] Web dashboard
- [ ] Battery status indicator
- [ ] Configurable alerts
- [ ] Theme customization

## 🐛 Troubleshooting

### Display Issues

**Q: จอไม่แสดงผล/จอดำ**
- ตรวจสอบ backlight (GPIO 21)
- เช็คว่าใช้ `ILI9341_2_DRIVER`
- ตรวจสอบ SPI pins

**Q: จอกระพริบ**
- ใช้ sprite buffer (แก้ไขแล้ว)
- ลด SPI_FREQUENCY ถ้ายังมีปัญหา

### Touch Issues

**Q: Touch ไม่ทำงาน**
- ตรวจสอบ IRQ pin (GPIO 36)
- เช็ค Touch CS (GPIO 33)
- ดู debug output ใน Serial Monitor

**Q: พิกัดไม่ตรง**
- ปรับค่า `TS_MINX`, `TS_MAXX`, `TS_MINY`, `TS_MAXY`
- ใช้ fallback mode (กดครึ่งจอ)

## 📄 License

MIT License - ใช้และแก้ไขได้ตามสบาย

## 👨‍💻 Author

**Sorn**
- GitHub: [@[your-username]](https://github.com/[your-username])

## 🙏 Acknowledgments

- [Bodmer](https://github.com/Bodmer) - TFT_eSPI Library
- [Paul Stoffregen](https://github.com/PaulStoffregen) - XPT2046_Touchscreen Library
- ESP32 Arduino Core Team
- Artronshop - Hardware Information

## 📖 Documentation

สำหรับรายละเอียดเพิ่มเติม ดูได้ที่ [Project_Summary.txt](Project_Summary.txt)

---

⭐ ถ้าชอบโปรเจคนี้ อย่าลืมกด Star ด้วยนะครับ!
