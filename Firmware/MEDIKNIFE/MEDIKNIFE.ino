#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>

Preferences prefs;

// --- Pin Definitions ---
const int touchPin = 4;   // ESP32 touch sensor pin (T0 = GPIO4)
const int buttonPin = 15; // Calibration button

// --- ST7735 Display Pins ---
#define TFT_CS    5
#define TFT_RST   17
#define TFT_DC    16
#define TFT_SCLK  18
#define TFT_MOSI  23

// --- Display Object ---
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_RST);

// --- Counter and Calibration ---
int baseline = 0;
int threshold = 0;
int counter = 0;
int autoDelta = 3;
bool ready = false;
unsigned long lastTrigger = 0;
const unsigned long debounceTime = 500;
const int confirmSamples = 3;
int belowCount = 0;

// --- BLE Settings ---
BLEServer* pServer = NULL;
BLECharacteristic* pTxCharacteristic = NULL;
BLECharacteristic* pRxCharacteristic = NULL;
bool deviceConnected = false;
bool oldDeviceConnected = false;

// BLE Service and Characteristic UUIDs
#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_TX_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define CHARACTERISTIC_RX_UUID "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"

// --- Mirror Settings ---
const bool mirrorX = false;
const bool mirrorY = true;

// --- 5x7 Font Bitmaps ---
const uint8_t font5x7[][5] = {
  {0x7C, 0x12, 0x11, 0x12, 0x7C}, // A
  {0x7F, 0x49, 0x49, 0x49, 0x36}, // B
  {0x3E, 0x41, 0x41, 0x41, 0x22}, // C
  {0x7F, 0x41, 0x41, 0x22, 0x1C}, // D
  {0x7F, 0x49, 0x49, 0x49, 0x41}, // E
  {0x7F, 0x09, 0x09, 0x09, 0x01}, // F
  {0x3E, 0x41, 0x49, 0x49, 0x7A}, // G
  {0x7F, 0x08, 0x08, 0x08, 0x7F}, // H
  {0x00, 0x41, 0x7F, 0x41, 0x00}, // I
  {0x20, 0x40, 0x41, 0x3F, 0x01}, // J
  {0x7F, 0x08, 0x14, 0x22, 0x41}, // K
  {0x7F, 0x40, 0x40, 0x40, 0x40}, // L
  {0x7F, 0x02, 0x0C, 0x02, 0x7F}, // M
  {0x7F, 0x04, 0x08, 0x10, 0x7F}, // N
  {0x3E, 0x41, 0x41, 0x41, 0x3E}, // O
  {0x7F, 0x09, 0x09, 0x09, 0x06}, // P
  {0x3E, 0x41, 0x51, 0x21, 0x5E}, // Q
  {0x7F, 0x09, 0x19, 0x29, 0x46}, // R
  {0x46, 0x49, 0x49, 0x49, 0x31}, // S
  {0x01, 0x01, 0x7F, 0x01, 0x01}, // T
  {0x3F, 0x40, 0x40, 0x40, 0x3F}, // U
  {0x1F, 0x20, 0x40, 0x20, 0x1F}, // V
  {0x3F, 0x40, 0x30, 0x40, 0x3F}, // W
  {0x63, 0x14, 0x08, 0x14, 0x63}, // X
  {0x07, 0x08, 0x70, 0x08, 0x07}, // Y
  {0x61, 0x51, 0x49, 0x45, 0x43}, // Z
  {0x3E, 0x51, 0x49, 0x45, 0x3E}, // 0
  {0x00, 0x42, 0x7F, 0x40, 0x00}, // 1
  {0x42, 0x61, 0x51, 0x49, 0x46}, // 2
  {0x21, 0x41, 0x45, 0x4B, 0x31}, // 3
  {0x18, 0x14, 0x12, 0x7F, 0x10}, // 4
  {0x27, 0x45, 0x45, 0x45, 0x39}, // 5
  {0x3C, 0x4A, 0x49, 0x49, 0x30}, // 6
  {0x01, 0x71, 0x09, 0x05, 0x03}, // 7
  {0x36, 0x49, 0x49, 0x49, 0x36}, // 8
  {0x06, 0x49, 0x49, 0x29, 0x1E}, // 9
  {0x00, 0x36, 0x36, 0x00, 0x00}, // :
  {0x00, 0x00, 0x00, 0x00, 0x00}  // space
};

int getCharIndex(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a';
  if (c >= '0' && c <= '9') return c - '0' + 26;
  if (c == ':') return 36;
  return 37;
}

void drawMirroredChar(char c, int x, int y, uint16_t color, int scale) {
  int index = getCharIndex(c);
  for (int col = 0; col < 5; col++) {
    uint8_t line = font5x7[index][col];
    for (int row = 0; row < 8; row++) {
      if (line & (1 << row)) {
        int drawRow = mirrorY ? (7 - row) : row;
        for (int sx = 0; sx < scale; sx++) {
          for (int sy = 0; sy < scale; sy++) {
            tft.drawPixel(x + col * scale + sx, y + drawRow * scale + sy, color);
            // Bold effect
            tft.drawPixel(x + col * scale + sx + 1, y + drawRow * scale + sy, color);
            tft.drawPixel(x + col * scale + sx, y + drawRow * scale + sy + 1, color);
          }
        }
      }
    }
  }
}

void drawWrappedString(const char* str, int x, int y, uint16_t color, int scale, int maxWidth) {
  int charWidth = 6 * scale;
  int len = strlen(str);
  int cx = x, cy = y;

  for (int i = 0; i < len; i++) {
    if (str[i] == ' ') {
      cx += charWidth;
      continue;
    }
    if (cx + charWidth > x + maxWidth) {
      cx = x;
      cy += 10 * scale;
    }
    drawMirroredChar(str[i], cx, cy, color, scale);
    cx += charWidth;
  }
}

void showCenteredMessage(const char* msg, int y, uint16_t color, int scale) {
  int charWidth = 6 * scale;
  int maxChars = tft.width() / charWidth;
  if ((int)strlen(msg) <= maxChars) {
    int width = strlen(msg) * charWidth;
    int x = (tft.width() - width) / 2;
    drawWrappedString(msg, x, y, color, scale, tft.width());
  } else {
    drawWrappedString(msg, 0, y, color, scale, tft.width());
  }
}

void showMessage(const char* msg, int value, uint16_t msgColor = ST77XX_BLACK) {
  tft.fillRect(0, 0, tft.width(), tft.height(), ST77XX_BLACK);
  showCenteredMessage(msg, 15, msgColor, 2);

  char buf[20];
  sprintf(buf, "SAYAC: %d", value);
  showCenteredMessage(buf, 55, ST77XX_GREEN, 2);
  
  // Send to BLE
  if (deviceConnected && pTxCharacteristic != NULL) {
    String btMsg = "MSG:" + String(msg) + "#COUNT:" + String(value);
    pTxCharacteristic->setValue(btMsg.c_str());
    pTxCharacteristic->notify();
    Serial.println("Sent: " + btMsg);
  }
}

// Send counter update to BLE
void sendBLEUpdate() {
  if (deviceConnected && pTxCharacteristic != NULL) {
    String data = "UPDATE#COUNTER:" + String(counter) + "#STATUS:" + (ready ? "READY" : "CALIBRATING");
    pTxCharacteristic->setValue(data.c_str());
    pTxCharacteristic->notify();
    Serial.println("Update: " + data);
  }
}

// Process commands from mobile app
void processCommand(String command) {
  command.trim();
  Serial.println("Received Command: " + command);
  
  if (command == "INCREMENT") {
    counter++;
    prefs.putInt("count", counter);
    showMessage("APP: ARTTIRILDI", counter, ST77XX_BLUE);
    sendBLEUpdate();
  } 
  else if (command == "CALIBRATE") {
    calibrateSequence();
  }
  else if (command == "RESET") {
    counter = 0;
    prefs.putInt("count", 0);
    showMessage("APP: SAYAC SIFIRLANDI", counter, ST77XX_RED);
    sendBLEUpdate();
  }
  else if (command == "GET_STATUS") {
    String status = "STATUS#COUNTER:" + String(counter) + "#READY:" + String(ready);
    if (deviceConnected && pTxCharacteristic != NULL) {
      pTxCharacteristic->setValue(status.c_str());
      pTxCharacteristic->notify();
      Serial.println("Status: " + status);
    }
  }
  else if (command == "PING") {
    if (deviceConnected && pTxCharacteristic != NULL) {
      pTxCharacteristic->setValue("PONG#DEVICE:MediKnife#VERSION:2.0");
      pTxCharacteristic->notify();
      Serial.println("Sent PONG");
    }
  }
  else {
    Serial.println("Unknown command: " + command);
  }
}

// BLE Server Callbacks
class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
      deviceConnected = true;
      Serial.println("*** Device connected ***");
      showMessage("TELEFON BAGLANDI", counter, ST77XX_BLUE);
      
      // Send welcome message
      if (pTxCharacteristic != NULL) {
        pTxCharacteristic->setValue("CONNECTED#MediKnife-Counter");
        pTxCharacteristic->notify();
      }
    };

    void onDisconnect(BLEServer* pServer) {
      deviceConnected = false;
      Serial.println("*** Device disconnected ***");
      showMessage("BAGLANTI KESILDI", counter, ST77XX_RED);
      // Restart advertising to allow reconnection
      delay(500);
      pServer->startAdvertising();
      Serial.println("Advertising restarted");
    }
};

// BLE Characteristic Callbacks - COMPLETELY FIXED VERSION
// REPLACE JUST THE MyCharacteristicCallbacks class with this:

class MyCharacteristicCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
      Serial.println("*** Characteristic write received ***");
      
      // SIMPLE FIX: Use getData() method which always works
      size_t length = pCharacteristic->getLength();
      uint8_t* data = pCharacteristic->getData();
      
      if (length > 0) {
        String command = "";
        for (int i = 0; i < length; i++) {
          // Skip newline characters
          if (data[i] != '\n' && data[i] != '\r') {
            command += (char)data[i];
          }
        }
        
        command.trim();
        
        if (command.length() > 0) {
          Serial.println("Processing command: " + command);
          processCommand(command);
        }
      }
    }
};

void startupEffect() {
  uint16_t red = ST77XX_RED;
  tft.fillScreen(ST77XX_BLACK);

  tft.drawRect(2, 15, tft.width()-4, 50, red);
  tft.drawRect(4, 17, tft.width()-8, 46, red);

  showCenteredMessage("MediKnife", 25, red, 2);
  showCenteredMessage("BLE: ACTIVE", 45, red, 1);

  for (int i = 0; i < 3; i++) {
    showCenteredMessage("Gen 2...", 60, red, 1);
    delay(400);
    tft.fillRect(0, 60, tft.width(), 12, ST77XX_BLACK);
    delay(200);
  }
}

void calibrateSequence() {
  showMessage("KALiBRASYON BASLADI", counter, ST77XX_YELLOW);
  if (deviceConnected && pTxCharacteristic != NULL) {
    pTxCharacteristic->setValue("CALIBRATION_STARTED");
    pTxCharacteristic->notify();
  }
  delay(2000);

  long sum = 0;
  const int samples = 100;
  for (int i = 0; i < samples; i++) {
    sum += touchRead(touchPin);
    delay(10);
  }
  baseline = sum / samples;

  showMessage("iSLEM NOKTASINA DOKUNDURUN", counter, ST77XX_CYAN);
  if (deviceConnected && pTxCharacteristic != NULL) {
    pTxCharacteristic->setValue("CALIBRATION_TOUCH_REQUIRED");
    pTxCharacteristic->notify();
  }

  int minVal = baseline;
  unsigned long start = millis();
  while (millis() - start < 5000) {
    int v = touchRead(touchPin);
    if (v < minVal) minVal = v;
    delay(50);
  }

  int diff = baseline - minVal;
  if (diff < 2) diff = 2;
  autoDelta = diff / 2;
  threshold = baseline - autoDelta;

  showMessage("HAZIR", counter, ST77XX_GREEN);
  ready = true;
  
  if (deviceConnected && pTxCharacteristic != NULL) {
    pTxCharacteristic->setValue("CALIBRATION_COMPLETE");
    pTxCharacteristic->notify();
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("=== Starting MediKnife BLE Server ===");

  // Initialize display
  tft.initR(INITR_MINI160x80);
  tft.setRotation(3);
  tft.fillScreen(ST77XX_BLACK);
  startupEffect();

  // Initialize button
  pinMode(buttonPin, INPUT_PULLUP);

  // Initialize preferences
  prefs.begin("touch_counter", false);
  counter = prefs.getInt("count", 0);
  Serial.println("Loaded counter: " + String(counter));

  // Initialize BLE
  BLEDevice::init("MediKnife-Counter");
  
  // Create BLE Server
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // Create BLE Service
  BLEService *pService = pServer->createService(SERVICE_UUID);

  // Create TX Characteristic (for sending data to app)
  pTxCharacteristic = pService->createCharacteristic(
                      CHARACTERISTIC_TX_UUID,
                      BLECharacteristic::PROPERTY_READ   |
                      BLECharacteristic::PROPERTY_NOTIFY |
                      BLECharacteristic::PROPERTY_INDICATE
                    );

  // Create RX Characteristic (for receiving commands from app)
  pRxCharacteristic = pService->createCharacteristic(
                      CHARACTERISTIC_RX_UUID,
                      BLECharacteristic::PROPERTY_WRITE
                    );

  // Set RX characteristic callbacks
  pRxCharacteristic->setCallbacks(new MyCharacteristicCallbacks());

  // Start the service
  pService->start();

  // Start advertising
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);
  pAdvertising->setMinPreferred(0x12);
  BLEDevice::startAdvertising();
  
  Serial.println("=== BLE Server Started ===");
  Serial.println("Device Name: MediKnife-Counter");
  Serial.println("Service UUID: " + String(SERVICE_UUID));
  Serial.println("TX Characteristic: " + String(CHARACTERISTIC_TX_UUID));
  Serial.println("RX Characteristic: " + String(CHARACTERISTIC_RX_UUID));
  Serial.println("Waiting for connections...");

  showMessage("BLE HAZIR", counter, ST77XX_WHITE);
  delay(2000);

  showMessage("KALiBRASYON", counter, ST77XX_YELLOW);
}

void loop() {
  // Handle BLE connection state
  if (!deviceConnected && oldDeviceConnected) {
    delay(500);
    pServer->startAdvertising();
    Serial.println("Advertising restarted");
    oldDeviceConnected = deviceConnected;
  }
  
  if (deviceConnected && !oldDeviceConnected) {
    oldDeviceConnected = deviceConnected;
  }

  // Physical button for calibration
  if (digitalRead(buttonPin) == LOW) {
    delay(50);
    if (digitalRead(buttonPin) == LOW) {
      calibrateSequence();
      delay(1000);
    }
  }

  if (!ready) {
    delay(50);
    return;
  }

  // Touch detection
  int val = touchRead(touchPin);
  
  if (val < threshold) {
    belowCount++;
  } else {
    belowCount = 0;
  }

  unsigned long now = millis();

  if (belowCount >= confirmSamples && (now - lastTrigger > debounceTime)) {
    counter++;
    lastTrigger = now;
    belowCount = 0;
    prefs.putInt("count", counter);
    showMessage("TEMAS ALGILANDI", counter, ST77XX_CYAN);
    
    // Send immediate update to app
    if (deviceConnected && pTxCharacteristic != NULL) {
      String touchMsg = "TOUCH_DETECTED#COUNTER:" + String(counter);
      pTxCharacteristic->setValue(touchMsg.c_str());
      pTxCharacteristic->notify();
      Serial.println("Touch: " + touchMsg);
    }
  }

  // Send periodic updates
  static unsigned long lastUpdate = 0;
  if (millis() - lastUpdate > 2000) {
    if (deviceConnected) {
      sendBLEUpdate();
    }
    lastUpdate = millis();
  }

  delay(50);
}