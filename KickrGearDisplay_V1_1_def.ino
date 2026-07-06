#include <BLEDevice.h>
#include <TFT_eSPI.h>

// =====================================================
// KickrGearDisplay V1.1 EQUAL SIZE
// Voor: Wahoo KICKR BIKE V1 + LilyGO T-Display-S3
// Alleen versnellingen: links voorblad, rechts achterblad
// Zwarte achtergrond, witte 7-segment cijfers
// =====================================================

// Jouw Wahoo KICKR Bike V1
#define BLE_SERVER_NAME "KICKR BIKE 2C6B"

// Display LilyGO T-Display S3
#define RESOLUTION_X 320
#define RESOLUTION_Y 170

// BLE Wahoo proprietary gearing service/characteristic
static BLEUUID gearingServiceUUID("a026ee0d-0a7d-4ab3-97fa-f1500f9feb8b");
static BLEUUID gearingCharUUID("a026e03a-0a7d-4ab3-97fa-f1500f9feb8b");

TFT_eSPI tft = TFT_eSPI();

static bool doConnect = false;
static bool connected = false;
static BLEAddress *pServerAddress = nullptr;
static BLEScan *pBLEScan = nullptr;
static BLERemoteCharacteristic *pRemoteGearingCharacteristic = nullptr;

int lastFrontGear = -1;
int lastRearGear = -1;
unsigned long lastScanStart = 0;

// -----------------------------------------------------
// 7-segment cijfer tekenen
// Segmenten: A top, B rechtsboven, C rechtsonder,
// D onder, E linksonder, F linksboven, G midden
// -----------------------------------------------------
const byte DIGIT_SEGMENTS[10] = {
  // GFEDCBA bit order internally hieronder gebruikt per segment index A-G
  0b0111111, // 0: A B C D E F
  0b0000110, // 1: B C
  0b1011011, // 2: A B D E G
  0b1001111, // 3: A B C D G
  0b1100110, // 4: B C F G
  0b1101101, // 5: A C D F G
  0b1111101, // 6: A C D E F G
  0b0000111, // 7: A B C
  0b1111111, // 8: A B C D E F G
  0b1101111  // 9: A B C D F G
};

void fillSegment(int x, int y, int w, int h) {
  tft.fillRoundRect(x, y, w, h, 4, TFT_WHITE);
}

void drawDigit(int digit, int x, int y, int w, int h) {
  if (digit < 0 || digit > 9) return;

  int t = max(6, w / 7);       // segmentdikte
  int gap = max(3, t / 2);     // kleine tussenruimte
  byte s = DIGIT_SEGMENTS[digit];

  // Segmentcoördinaten binnen kader x,y,w,h
  int ax = x + t + gap;
  int ay = y;
  int aw = w - 2 * (t + gap);
  int ah = t;

  int gx = ax;
  int gy = y + (h - t) / 2;
  int gw = aw;
  int gh = t;

  int dx = ax;
  int dy = y + h - t;
  int dw = aw;
  int dh = t;

  int fx = x;
  int fy = y + t + gap;
  int fw = t;
  int fh = (h / 2) - t - gap - (gap / 2);

  int bx = x + w - t;
  int by = fy;
  int bw = t;
  int bh = fh;

  int ex = x;
  int ey = y + (h / 2) + gap;
  int ew = t;
  int eh = fh;

  int cx = x + w - t;
  int cy = ey;
  int cw = t;
  int ch = fh;

  // bit 0=A, 1=B, 2=C, 3=D, 4=E, 5=F, 6=G
  if (s & (1 << 0)) fillSegment(ax, ay, aw, ah);
  if (s & (1 << 1)) fillSegment(bx, by, bw, bh);
  if (s & (1 << 2)) fillSegment(cx, cy, cw, ch);
  if (s & (1 << 3)) fillSegment(dx, dy, dw, dh);
  if (s & (1 << 4)) fillSegment(ex, ey, ew, eh);
  if (s & (1 << 5)) fillSegment(fx, fy, fw, fh);
  if (s & (1 << 6)) fillSegment(gx, gy, gw, gh);
}

void drawNumberEqualSize(int number, int areaX, int areaY, int areaW, int areaH) {
  // Wis alleen dit veld
  tft.fillRect(areaX, areaY, areaW, areaH, TFT_BLACK);

  if (number < 0) {
    // streepje bij nog geen data
    int dashW = areaW / 4;
    int dashH = max(6, areaH / 12);
    tft.fillRoundRect(areaX + (areaW - dashW) / 2, areaY + (areaH - dashH) / 2, dashW, dashH, 3, TFT_WHITE);
    return;
  }

  // Belangrijk: voorblad 1-cijferig en achterblad 1/2-cijferig gebruiken dezelfde digit-hoogte.
  // Achterblad 10-12 krijgt twee smallere digits naast elkaar, maar dezelfde hoogte.
  int digitH = areaH - 16;
  int digitW = 64;         // breedte per digit; past 2 digits ruim in rechter vak
  int spacing = 10;

  String str = String(number);
  int totalW = str.length() * digitW + (str.length() - 1) * spacing;
  int startX = areaX + (areaW - totalW) / 2;
  int startY = areaY + (areaH - digitH) / 2;

  for (int i = 0; i < str.length(); i++) {
    drawDigit(str.charAt(i) - '0', startX + i * (digitW + spacing), startY, digitW, digitH);
  }
}

void drawGearDisplay(int frontGear, int rearGear) {
  // frontGear/rearGear zijn al 1-based
  drawNumberEqualSize(frontGear, 0, 0, RESOLUTION_X / 2, RESOLUTION_Y);
  drawNumberEqualSize(rearGear, RESOLUTION_X / 2, 0, RESOLUTION_X / 2, RESOLUTION_Y);
}

void drawWaitingScreen() {
  tft.fillScreen(TFT_BLACK);
  drawNumberEqualSize(-1, 0, 0, RESOLUTION_X / 2, RESOLUTION_Y);
  drawNumberEqualSize(-1, RESOLUTION_X / 2, 0, RESOLUTION_X / 2, RESOLUTION_Y);
}

void showMessage(const String &msg) {
  Serial.println(msg);
}

// -----------------------------------------------------
// BLE callbacks
// -----------------------------------------------------
static void notifyGearing(BLERemoteCharacteristic *pBLERemoteCharacteristic, uint8_t *pData, size_t length, bool isNotify) {
  if (length < 6) return;

  // Wahoo gear data:
  // pData[2] = geselecteerd voorblad, 0-based
  // pData[3] = geselecteerd achterblad, 0-based
  int front = pData[2] + 1;
  int rear  = pData[3] + 1;

  if (front != lastFrontGear || rear != lastRearGear) {
    lastFrontGear = front;
    lastRearGear = rear;
    drawGearDisplay(front, rear);
    Serial.println("Gear: " + String(front) + " / " + String(rear));
  }
}

class MyClientCallback : public BLEClientCallbacks {
  void onConnect(BLEClient *pClient) {
    showMessage("Connected");
  }

  void onDisconnect(BLEClient *pClient) {
    connected = false;
    doConnect = false;
    pServerAddress = nullptr;
    lastFrontGear = -1;
    lastRearGear = -1;
    drawWaitingScreen();
    showMessage("Disconnected");
  }
};

bool connectToServer(BLEAddress pAddress) {
  showMessage("Connecting to " + String(pAddress.toString().c_str()));

  BLEClient *pClient = BLEDevice::createClient();
  pClient->setClientCallbacks(new MyClientCallback());

  if (!pClient->connect(pAddress, BLE_ADDR_TYPE_RANDOM)) {
    showMessage("Connect failed random, trying public");
    if (!pClient->connect(pAddress)) {
      showMessage("Connect failed");
      return false;
    }
  }

  BLERemoteService *pRemoteService = pClient->getService(gearingServiceUUID);
  if (pRemoteService == nullptr) {
    showMessage("Gearing service not found");
    pClient->disconnect();
    return false;
  }

  pRemoteGearingCharacteristic = pRemoteService->getCharacteristic(gearingCharUUID);
  if (pRemoteGearingCharacteristic == nullptr) {
    showMessage("Gearing characteristic not found");
    pClient->disconnect();
    return false;
  }

  if (pRemoteGearingCharacteristic->canNotify()) {
    pRemoteGearingCharacteristic->registerForNotify(notifyGearing);
  } else {
    showMessage("Gearing characteristic cannot notify");
    pClient->disconnect();
    return false;
  }

  connected = true;
  showMessage("Ready for gear data");
  return true;
}

class MyAdvertisedDeviceCallbacks : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice advertisedDevice) {
    String name = String(advertisedDevice.getName().c_str());

    bool nameMatches = (name == BLE_SERVER_NAME);
    bool serviceMatches = advertisedDevice.haveServiceUUID() && advertisedDevice.isAdvertisingService(gearingServiceUUID);

    if (nameMatches || serviceMatches) {
      showMessage("Found KICKR: " + String(advertisedDevice.toString().c_str()));
      advertisedDevice.getScan()->stop();
      pServerAddress = new BLEAddress(advertisedDevice.getAddress());
      doConnect = true;
    }
  }
};

void startScan() {
  showMessage("Scanning for KICKR BIKE 2C6B...");
  pBLEScan->clearResults();
  pBLEScan->start(5, false);
  lastScanStart = millis();
}

void setup() {
  Serial.begin(115200);

  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  drawWaitingScreen();

  BLEDevice::init("");
  pBLEScan = BLEDevice::getScan();
  pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
  pBLEScan->setActiveScan(true);
  pBLEScan->setInterval(1349);
  pBLEScan->setWindow(449);

  startScan();
}

void loop() {
  if (doConnect) {
    doConnect = false;
    if (!connectToServer(*pServerAddress)) {
      connected = false;
      delay(1000);
      startScan();
    }
  }

  // Als niet verbonden: blijf periodiek scannen
  if (!connected && !doConnect && millis() - lastScanStart > 7000) {
    startScan();
  }

  delay(50);
}
