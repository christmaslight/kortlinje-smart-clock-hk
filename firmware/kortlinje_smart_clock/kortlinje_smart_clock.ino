/*
  KORTLINJE Smart Clock v1.0.0-rc.1 (public edition)
  Created by San Ngan Photography

  Board:
  ESP32S3 Dev Module

  FQBN:
  esp32:esp32:esp32s3:UploadSpeed=115200,FlashSize=16M,PSRAM=opi

  ESP32 Arduino Core:
  3.3.12

  Serial Monitor:
  115200

  v1.2.5:
  - Everything from v1.2.4
  - Browser-based OTA firmware updates
  - OTA authentication
  - /update firmware page
*/

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <esp_random.h>
#include <time.h>
#include "ambient_cycle.h"


static void loadV13Config();
static int v13EffectiveBrightness();
static void renderDashboard();
static void renderPreviewWeatherAnimation();
static void refreshBusList();
static void renderLiveBus();
static void renderLiveWeather();
static void renderLiveSensor();
static void renderDeveloperBusTest();
static void renderDeveloperWeatherTest();
static void renderV13Screen();
static void releaseDiagnosticPreview();
static void holdDiagnosticPreview();
static void checkDiagnosticHoldTimeout();
static void resetRemoteForSettings();
static void resumeOutput();
static void setPublicTestBrightness();

// ============================================================
// SYSTEM
// ============================================================

const char* FIRMWARE_VERSION = "1.0.0-rc.1";

const char* TZ_INFO = "HKT-8";

const char* NTP_SERVER_1 = "pool.ntp.org";
const char* NTP_SERVER_2 = "time.google.com";
const char* NTP_SERVER_3 = "time.cloudflare.com";

const char* MDNS_HOSTNAME = "ikea-clock";

const char* SETUP_AP_SSID = "IKEA-Clock-Setup";
static String setupAPPassword, adminPassword;
static constexpr char ADMIN_USERNAME[] = "admin";
static bool credentialsReady = false;
static bool setupNetworkStarted = false;


// Public binary contains no passwords. Each device generates its own codes.


WebServer server(80);
Preferences preferences;


// ============================================================
// DISPLAY GEOMETRY
// ============================================================

constexpr uint8_t GRID_WIDTH = 42;
constexpr uint8_t GRID_HEIGHT = 9;

constexpr uint16_t GRID_PIXELS =
  GRID_WIDTH * GRID_HEIGHT;


// ============================================================
// SYMBOLS
// ============================================================

enum ClockSymbol {

  SYMBOL_AM = 0,
  SYMBOL_PM,
  SYMBOL_AL1,
  SYMBOL_SNZ,
  SYMBOL_AL2,
  SYMBOL_STATUS_UNKNOWN,

  SYMBOL_COUNT
};


const uint16_t SYMBOL_ADDRESS[SYMBOL_COUNT] = {

  0x07E,   // AM
  0x07F,   // PM

  0x0FE,   // AL1
  0x17E,   // SNZ

  0x0FF,   // AL2
  0x17F    // STATUS / UNKNOWN

};


bool logicalGrid[GRID_PIXELS];
bool symbolState[SYMBOL_COUNT];


// ============================================================
// VK1640 BUSES
// ============================================================

struct VK1640Bus {

  uint8_t clk;
  uint8_t din;
};


// U1
// GPIO4  -> AHCT -> U1 SCLK
// GPIO5  -> AHCT -> U1 DIN
//
// U2
// GPIO10 -> AHCT -> U2 SCLK
// GPIO11 -> AHCT -> U2 DIN
//
// U4
// GPIO8  -> AHCT -> U4 SCLK
// GPIO9  -> AHCT -> U4 DIN

VK1640Bus U1 = {4, 5};
VK1640Bus U2 = {10, 11};
VK1640Bus U4 = {8, 9};


unsigned int HALF_CLOCK_US = 43;
// A normal write cache never applies to raw engineering tests.
static bool normalFrameSent=false;
static uint8_t lastSentFrame[3][16]={},lastSentBrightness=0;
static uint32_t lastFrameWriteMs=0;
static uint8_t rawDiagTarget = 0; // 0 normal, 1 U1, 2 U2, 3 sync sparse, 4 U4, 5 sync full, 9 blank
static unsigned long rawDiagStarted = 0;
static unsigned int rawDiagHalf = 43;
static bool rawDiagSwap = false;
static bool rawDiagFirst = false;
static bool staticDiagActive = false;
static unsigned long staticDiagStarted = 0;
static uint8_t staticDiagState = 0;


// ============================================================
// RAW VK1640 FRAMEBUFFERS
// ============================================================

uint8_t frameU1[16];
uint8_t frameU2[16];
uint8_t frameU4[16];


const uint8_t referenceU1[16] = {

  0x63, 0x63, 0x63, 0x63,
  0x7F, 0x63, 0x63, 0x63,
  0x63, 0x00, 0x6F, 0x0E,
  0xFF, 0x30, 0x18, 0x3C

};


const uint8_t referenceU2[16] = {

  0x80, 0x00, 0x81, 0x83,
  0x83, 0x80, 0x98, 0x9B,
  0xF1, 0x01, 0x96, 0x65,
  0x59, 0x96, 0x05, 0x18

};


const uint8_t referenceU4[16] = {

  0x30, 0x78, 0xFC, 0xFC,
  0xF8, 0xF0, 0xE0, 0xC0,
  0x80, 0xC6, 0xF3, 0x7D,
  0xCF, 0x31, 0x04, 0x00

};


// ============================================================
// SAVED CONFIGURATION
// ============================================================

String wifiSSID = "";
String wifiPassword = "";

String displayMode = "AUTO";

int brightness = 6;
int nightBrightness = 2;
int lateNightBrightness = 1;
bool reduceDisplayWrites = true;

bool morningBusEnabled = false;

String morningBusStart = "08:00";
String morningBusEnd = "10:00";

String busRoute = "";
String busStopID = "";
String busDirection = "";


// ============================================================
// SYSTEM STATE
// ============================================================

bool setupAPActive = false;
bool timeIsValid = false;
bool mdnsActive = false;


// During OTA we intentionally stop display refresh and
// non-essential processing to give Wi-Fi maximum attention.

volatile bool firmwareUpdateInProgress = false;


unsigned long lastClockPrint = 0;
unsigned long lastWiFiCheck = 0;
unsigned long wifiLostAt = 0;

const unsigned long CLOCK_PRINT_INTERVAL = 1000;
const unsigned long WIFI_CHECK_INTERVAL = 10000;


String activeSource = "REFERENCE";


// ============================================================
// DISPLAY TEST
// ============================================================

int testX = 0;
int testY = 0;


// ============================================================
// PREVIEW
// ============================================================

enum PreviewMode {

  PREVIEW_CLOCK = 0,
  PREVIEW_BUS,
  PREVIEW_WEATHER,
  PREVIEW_SENSOR,
  PREVIEW_DATE,
  PREVIEW_MAP_TEST,
  PREVIEW_BUS_TEST,
  PREVIEW_WEATHER_TEST,
  PREVIEW_WEATHER_ANIMATION

};


PreviewMode previewMode =
  PREVIEW_CLOCK;


bool previewLive = false;

unsigned long lastPreviewRender = 0;
static time_t lastPreviewClockEpoch=0;

const unsigned long PREVIEW_RENDER_INTERVAL =
  1000;


int mockBusETA1 = 3;
int mockBusETA2 = 12;

int mockTemperature = 25;
int mockHumidity = 72;

String previewTestRoute = "123X";
int previewTestEta = 3;
int previewTestBusStatus = 0;  // 0 arrival, 1 WAIT, 2 NO BUS, 3 BUS --
int previewTestIcon = 0;       // Nine v1.3 weather icons
int previewTestRain = 60;
int previewTestWeatherPage = 0; // 0 icon + temperature, 1 rain, 2 RH
int previewTestHumidity = 78;
static uint32_t previewAnimationStarted=0;


// ============================================================
// RAW MAPPER
// ============================================================

enum MapperPattern {

  MAPPER_REFERENCE,
  MAPPER_SINGLE,
  MAPPER_ALL_OFF,
  MAPPER_ALL_ON

};


MapperPattern mapperPattern =
  MAPPER_REFERENCE;


int mapperDriver = 0;
int mapperByte = 0;
int mapperBit = 0;

bool mapperBlinkEnabled = false;
bool mapperSingleOn = true;

unsigned long mapperBlinkLastChange = 0;
unsigned long mapperBlinkInterval = 500;


// ============================================================
// MAPPING SELF TEST
// ============================================================

struct MapTestResult {

  int matrixInputs;
  int symbolInputs;

  int uniqueAddresses;

  int duplicates;
  int invalid;
  int missing;

  bool pass;
};


// ============================================================
// UTILITIES
// ============================================================

String htmlEscape(String value) {

  value.replace("&", "&amp;");
  value.replace("<", "&lt;");
  value.replace(">", "&gt;");
  value.replace("\"", "&quot;");
  value.replace("'", "&#39;");

  return value;
}


String twoDigitHex(uint8_t value) {

  char buffer[4];

  snprintf(
    buffer,
    sizeof(buffer),
    "%02X",
    value
  );

  return String(buffer);
}


String threeDigitHex(uint16_t value) {

  char buffer[6];

  snprintf(
    buffer,
    sizeof(buffer),
    "%03X",
    value
  );

  return String(buffer);
}


String optionSelected(bool value) {

  return value
    ? " selected"
    : "";
}


bool validTimeString(
  const String &value
) {

  if (value.length() != 5) {
    return false;
  }


  if (value.charAt(2) != ':') {
    return false;
  }


  if (

    !isDigit(value.charAt(0)) ||
    !isDigit(value.charAt(1)) ||
    !isDigit(value.charAt(3)) ||
    !isDigit(value.charAt(4))

  ) {

    return false;
  }


  int hour =
    value.substring(
      0,
      2
    ).toInt();


  int minute =
    value.substring(
      3,
      5
    ).toInt();


  return (

    hour >= 0 &&
    hour <= 23 &&
    minute >= 0 &&
    minute <= 59

  );
}


// ============================================================
// SETTINGS
// ============================================================

void loadSettings() {

  preferences.begin(
    "kortcfg",
    true
  );


  wifiSSID =
    preferences.getString(
      "ssid",
      ""
    );


  wifiPassword =
    preferences.getString(
      "pass",
      ""
    );


  displayMode =
    preferences.getString(
      "mode",
      "AUTO"
    );


  brightness =
    preferences.getInt(
      "bright2",
      6
    );


  nightBrightness =
    preferences.getInt(
      "nightbr2",
      2
    );


  lateNightBrightness = constrain(preferences.getInt("latebr",1),0,7);
  reduceDisplayWrites = preferences.getBool("reducewr",true);

  morningBusEnabled =
    preferences.getBool(
      "busen",
      false
    );


  morningBusStart =
    preferences.getString(
      "busstart",
      "08:00"
    );


  morningBusEnd =
    preferences.getString(
      "busend",
      "10:00"
    );


  busRoute =
    preferences.getString(
      "route",
      ""
    );


  busStopID =
    preferences.getString(
      "stopid",
      ""
    );


  busDirection =
    preferences.getString(
      "direction",
      ""
    );


  preferences.end();


  brightness =
    constrain(
      brightness,
      0,
      7
    );


  nightBrightness =
    constrain(
      nightBrightness,
      0,
      7
    );
}


void saveWiFiSettings() {

  preferences.begin(
    "kortcfg",
    false
  );


  preferences.putString(
    "ssid",
    wifiSSID
  );


  preferences.putString(
    "pass",
    wifiPassword
  );


  preferences.end();
}


void saveDisplaySettings() {

  preferences.begin(
    "kortcfg",
    false
  );


  preferences.putString(
    "mode",
    displayMode
  );


  preferences.putInt(
    "bright2",
    brightness
  );


  preferences.putInt(
    "nightbr2",
    nightBrightness
  );
  preferences.putInt("latebr",lateNightBrightness);
  preferences.putBool("reducewr",reduceDisplayWrites);


  preferences.end();
}


void saveAutoSettings() {

  preferences.begin(
    "kortcfg",
    false
  );


  preferences.putBool(
    "busen",
    morningBusEnabled
  );


  preferences.putString(
    "busstart",
    morningBusStart
  );


  preferences.putString(
    "busend",
    morningBusEnd
  );


  preferences.end();
}


void saveBusSettings() {

  preferences.begin(
    "kortcfg",
    false
  );


  preferences.putString(
    "route",
    busRoute
  );


  preferences.putString(
    "stopid",
    busStopID
  );


  preferences.putString(
    "direction",
    busDirection
  );


  preferences.end();
}


// ============================================================
// FRAMEBUFFERS
// ============================================================

void clearRawFrames() {

  memset(
    frameU1,
    0,
    sizeof(frameU1)
  );


  memset(
    frameU2,
    0,
    sizeof(frameU2)
  );


  memset(
    frameU4,
    0,
    sizeof(frameU4)
  );
}


void fillRawFrames() {

  memset(
    frameU1,
    0xFF,
    sizeof(frameU1)
  );


  memset(
    frameU2,
    0xFF,
    sizeof(frameU2)
  );


  memset(
    frameU4,
    0xFF,
    sizeof(frameU4)
  );
}


void copyReferenceFrames() {

  memcpy(
    frameU1,
    referenceU1,
    16
  );


  memcpy(
    frameU2,
    referenceU2,
    16
  );


  memcpy(
    frameU4,
    referenceU4,
    16
  );


  activeSource =
    "REFERENCE";
}


uint8_t* frameForDriver(
  uint8_t driver
) {

  if (driver == 0) {
    return frameU1;
  }


  if (driver == 1) {
    return frameU2;
  }


  return frameU4;
}


// ============================================================
// PHYSICAL MAPPING
// ============================================================

uint16_t physicalAddressForXY(
  uint8_t x,
  uint8_t y
) {

  if (

    x >= GRID_WIDTH ||
    y >= GRID_HEIGHT

  ) {

    return 0xFFFF;
  }


  uint8_t driver =
    x / 14;


  uint8_t localX =
    x % 14;


  uint16_t driverBase =
    static_cast<uint16_t>(
      driver
    ) * 0x80;


  if (localX < 8) {

    return (

      driverBase +
      static_cast<uint16_t>(y) * 8 +
      localX

    );
  }


  return (

    driverBase +
    0x48 +
    static_cast<uint16_t>(y) * 6 +
    (localX - 8)

  );
}


void setPhysicalAddress(
  uint16_t address,
  bool lit
) {

  if (address == 0xFFFF) {
    return;
  }


  uint8_t driver =
    address >> 7;


  if (driver > 2) {
    return;
  }


  uint8_t localAddress =
    address & 0x7F;


  uint8_t byteIndex =
    localAddress >> 3;


  uint8_t bitIndex =
    localAddress & 0x07;


  uint8_t* frame =
    frameForDriver(
      driver
    );


  uint8_t mask =
    1U << bitIndex;


  if (lit) {

    frame[byteIndex] |=
      mask;

  } else {

    frame[byteIndex] &=
      ~mask;
  }
}


// ============================================================
// LOGICAL DISPLAY
// ============================================================

void clearLogicalDisplay() {

  memset(
    logicalGrid,
    0,
    sizeof(logicalGrid)
  );


  memset(
    symbolState,
    0,
    sizeof(symbolState)
  );
}


void setPixel(
  int x,
  int y,
  bool lit
) {

  if (

    x < 0 ||
    y < 0 ||
    x >= GRID_WIDTH ||
    y >= GRID_HEIGHT

  ) {

    return;
  }


  logicalGrid[
    static_cast<uint16_t>(y) *
    GRID_WIDTH +
    x
  ] = lit;
}


bool getPixel(
  int x,
  int y
) {

  if (

    x < 0 ||
    y < 0 ||
    x >= GRID_WIDTH ||
    y >= GRID_HEIGHT

  ) {

    return false;
  }


  return logicalGrid[
    static_cast<uint16_t>(y) *
    GRID_WIDTH +
    x
  ];
}


void setSymbol(
  ClockSymbol symbol,
  bool lit
) {

  if (symbol >= SYMBOL_COUNT) {
    return;
  }


  symbolState[symbol] =
    lit;
}


void renderLogicalToRaw() {

  clearRawFrames();


  for (
    uint8_t y = 0;
    y < GRID_HEIGHT;
    y++
  ) {

    for (
      uint8_t x = 0;
      x < GRID_WIDTH;
      x++
    ) {

      if (
        getPixel(
          x,
          y
        )
      ) {

        setPhysicalAddress(

          physicalAddressForXY(
            x,
            y
          ),

          true

        );
      }
    }
  }


  for (
    uint8_t i = 0;
    i < SYMBOL_COUNT;
    i++
  ) {

    if (symbolState[i]) {

      setPhysicalAddress(
        SYMBOL_ADDRESS[i],
        true
      );
    }
  }
}


// ============================================================
// 5 x 7 FONT
// ============================================================

void getGlyph(
  char c,
  uint8_t glyph[5]
) {

  if (
    c >= 'a' &&
    c <= 'z'
  ) {

    c =
      c - 'a' + 'A';
  }


  memset(
    glyph,
    0,
    5
  );


  switch (c) {

    case '0':
      glyph[0]=0x3E; glyph[1]=0x51; glyph[2]=0x49; glyph[3]=0x45; glyph[4]=0x3E;
      break;

    case '1':
      glyph[0]=0x00; glyph[1]=0x42; glyph[2]=0x7F; glyph[3]=0x40; glyph[4]=0x00;
      break;

    case '2':
      glyph[0]=0x42; glyph[1]=0x61; glyph[2]=0x51; glyph[3]=0x49; glyph[4]=0x46;
      break;

    case '3':
      glyph[0]=0x21; glyph[1]=0x41; glyph[2]=0x45; glyph[3]=0x4B; glyph[4]=0x31;
      break;

    case '4':
      glyph[0]=0x18; glyph[1]=0x14; glyph[2]=0x12; glyph[3]=0x7F; glyph[4]=0x10;
      break;

    case '5':
      glyph[0]=0x27; glyph[1]=0x45; glyph[2]=0x45; glyph[3]=0x45; glyph[4]=0x39;
      break;

    case '6':
      glyph[0]=0x3C; glyph[1]=0x4A; glyph[2]=0x49; glyph[3]=0x49; glyph[4]=0x30;
      break;

    case '7':
      glyph[0]=0x01; glyph[1]=0x71; glyph[2]=0x09; glyph[3]=0x05; glyph[4]=0x03;
      break;

    case '8':
      glyph[0]=0x36; glyph[1]=0x49; glyph[2]=0x49; glyph[3]=0x49; glyph[4]=0x36;
      break;

    case '9':
      glyph[0]=0x06; glyph[1]=0x49; glyph[2]=0x49; glyph[3]=0x29; glyph[4]=0x1E;
      break;


    case 'A':
      glyph[0]=0x7E; glyph[1]=0x11; glyph[2]=0x11; glyph[3]=0x11; glyph[4]=0x7E;
      break;

    case 'B':
      glyph[0]=0x7F; glyph[1]=0x49; glyph[2]=0x49; glyph[3]=0x49; glyph[4]=0x36;
      break;

    case 'C':
      glyph[0]=0x3E; glyph[1]=0x41; glyph[2]=0x41; glyph[3]=0x41; glyph[4]=0x22;
      break;

    case 'D':
      glyph[0]=0x7F; glyph[1]=0x41; glyph[2]=0x41; glyph[3]=0x22; glyph[4]=0x1C;
      break;

    case 'E':
      glyph[0]=0x7F; glyph[1]=0x49; glyph[2]=0x49; glyph[3]=0x49; glyph[4]=0x41;
      break;

    case 'F':
      glyph[0]=0x7F; glyph[1]=0x09; glyph[2]=0x09; glyph[3]=0x09; glyph[4]=0x01;
      break;

    case 'G':
      glyph[0]=0x3E; glyph[1]=0x41; glyph[2]=0x49; glyph[3]=0x49; glyph[4]=0x7A;
      break;

    case 'H':
      glyph[0]=0x7F; glyph[1]=0x08; glyph[2]=0x08; glyph[3]=0x08; glyph[4]=0x7F;
      break;

    case 'I':
      glyph[0]=0x00; glyph[1]=0x41; glyph[2]=0x7F; glyph[3]=0x41; glyph[4]=0x00;
      break;

    case 'J':
      glyph[0]=0x20; glyph[1]=0x40; glyph[2]=0x41; glyph[3]=0x3F; glyph[4]=0x01;
      break;

    case 'K':
      glyph[0]=0x7F; glyph[1]=0x08; glyph[2]=0x14; glyph[3]=0x22; glyph[4]=0x41;
      break;

    case 'L':
      glyph[0]=0x7F; glyph[1]=0x40; glyph[2]=0x40; glyph[3]=0x40; glyph[4]=0x40;
      break;

    case 'M':
      glyph[0]=0x7F; glyph[1]=0x02; glyph[2]=0x0C; glyph[3]=0x02; glyph[4]=0x7F;
      break;

    case 'N':
      glyph[0]=0x7F; glyph[1]=0x04; glyph[2]=0x08; glyph[3]=0x10; glyph[4]=0x7F;
      break;

    case 'O':
      glyph[0]=0x3E; glyph[1]=0x41; glyph[2]=0x41; glyph[3]=0x41; glyph[4]=0x3E;
      break;

    case 'P':
      glyph[0]=0x7F; glyph[1]=0x09; glyph[2]=0x09; glyph[3]=0x09; glyph[4]=0x06;
      break;

    case 'Q':
      glyph[0]=0x3E; glyph[1]=0x41; glyph[2]=0x51; glyph[3]=0x21; glyph[4]=0x5E;
      break;

    case 'R':
      glyph[0]=0x7F; glyph[1]=0x09; glyph[2]=0x19; glyph[3]=0x29; glyph[4]=0x46;
      break;

    case 'S':
      glyph[0]=0x46; glyph[1]=0x49; glyph[2]=0x49; glyph[3]=0x49; glyph[4]=0x31;
      break;

    case 'T':
      glyph[0]=0x01; glyph[1]=0x01; glyph[2]=0x7F; glyph[3]=0x01; glyph[4]=0x01;
      break;

    case 'U':
      glyph[0]=0x3F; glyph[1]=0x40; glyph[2]=0x40; glyph[3]=0x40; glyph[4]=0x3F;
      break;

    case 'V':
      glyph[0]=0x1F; glyph[1]=0x20; glyph[2]=0x40; glyph[3]=0x20; glyph[4]=0x1F;
      break;

    case 'W':
      glyph[0]=0x3F; glyph[1]=0x40; glyph[2]=0x38; glyph[3]=0x40; glyph[4]=0x3F;
      break;

    case 'X':
      glyph[0]=0x63; glyph[1]=0x14; glyph[2]=0x08; glyph[3]=0x14; glyph[4]=0x63;
      break;

    case 'Y':
      glyph[0]=0x07; glyph[1]=0x08; glyph[2]=0x70; glyph[3]=0x08; glyph[4]=0x07;
      break;

    case 'Z':
      glyph[0]=0x61; glyph[1]=0x51; glyph[2]=0x49; glyph[3]=0x45; glyph[4]=0x43;
      break;


    case ':':
      glyph[0]=0x00; glyph[1]=0x36; glyph[2]=0x36; glyph[3]=0x00; glyph[4]=0x00;
      break;

    case '-':
      glyph[0]=0x08; glyph[1]=0x08; glyph[2]=0x08; glyph[3]=0x08; glyph[4]=0x08;
      break;

    case '%':
      glyph[0]=0x62; glyph[1]=0x64; glyph[2]=0x08; glyph[3]=0x13; glyph[4]=0x23;
      break;

    case ' ':
      break;


    default:
      glyph[0]=0x02; glyph[1]=0x01; glyph[2]=0x51; glyph[3]=0x09; glyph[4]=0x06;
      break;
  }
}


void drawChar(
  int x,
  int y,
  char c
) {

  uint8_t glyph[5];


  getGlyph(
    c,
    glyph
  );


  for (
    int column = 0;
    column < 5;
    column++
  ) {

    for (
      int row = 0;
      row < 7;
      row++
    ) {

      if (
        glyph[column] &
        (1U << row)
      ) {

        setPixel(
          x + column,
          y + row,
          true
        );
      }
    }
  }
}


int textWidth(
  const String &text
) {

  if (
    text.length() == 0
  ) {

    return 0;
  }


  return (

    static_cast<int>(
      text.length()
    ) * 5 +

    (
      static_cast<int>(
        text.length()
      ) - 1
    )

  );
}


void drawText(
  int x,
  int y,
  const String &text
) {

  int cursorX =
    x;


  for (
    unsigned int i = 0;
    i < text.length();
    i++
  ) {

    drawChar(
      cursorX,
      y,
      text.charAt(i)
    );


    cursorX += 6;
  }
}


void drawTextCentered(
  const String &text,
  int y
) {

  int width =
    textWidth(
      text
    );


  int x =
    (
      GRID_WIDTH -
      width
    ) / 2;


  if (
    x < 0
  ) {

    x = 0;
  }


  drawText(
    x,
    y,
    text
  );
}


// ============================================================
// MAPPING SELF TEST
// ============================================================

void addAddressToSelfTest(
  uint16_t address,
  bool used[384],
  MapTestResult &result
) {

  if (
    address >= 384
  ) {

    result.invalid++;

    return;
  }


  if (
    used[address]
  ) {

    result.duplicates++;

  } else {

    used[address] =
      true;
  }
}


MapTestResult runMapSelfTest() {

  MapTestResult result = {};


  bool used[384] = {
    false
  };


  for (
    uint8_t y = 0;
    y < GRID_HEIGHT;
    y++
  ) {

    for (
      uint8_t x = 0;
      x < GRID_WIDTH;
      x++
    ) {

      result.matrixInputs++;


      addAddressToSelfTest(

        physicalAddressForXY(
          x,
          y
        ),

        used,

        result

      );
    }
  }


  for (
    uint8_t i = 0;
    i < SYMBOL_COUNT;
    i++
  ) {

    result.symbolInputs++;


    addAddressToSelfTest(

      SYMBOL_ADDRESS[i],

      used,

      result

    );
  }


  for (
    int i = 0;
    i < 384;
    i++
  ) {

    if (
      used[i]
    ) {

      result.uniqueAddresses++;

    } else {

      result.missing++;
    }
  }


  result.pass = (

    result.matrixInputs == 378 &&
    result.symbolInputs == 6 &&
    result.uniqueAddresses == 384 &&
    result.duplicates == 0 &&
    result.invalid == 0 &&
    result.missing == 0

  );


  return result;
}


// ============================================================
// SCREEN RENDERERS
// ============================================================

// Full-height 7 x 9 clock face with heavier, mostly two-pixel vertical strokes.
// Bus/weather text retains its existing independent compact font.
static const uint8_t CLOCK_FACE_ROWS[10][9] = {
  { 62,99,99,99,99,99,99,99,62 }, // 0
  { 24,28,30,24,24,24,24,24,126 }, // 1
  { 62,99,96,48,24,12,6,3,127 }, // 2
  { 62,99,96,96,60,96,96,99,62 }, // 3
  { 48,56,60,54,51,127,48,48,48 }, // 4
  { 127,3,3,3,63,96,96,99,62 }, // 5
  { 62,99,3,3,63,99,99,99,62 }, // 6
  { 127,96,48,24,12,6,6,6,6 }, // 7
  { 62,99,99,99,62,99,99,99,62 }, // 8
  { 62,99,99,99,126,96,96,99,62 } // 9
};
static uint8_t clockFaceGlyphWidth(char c) {
  return c==':' ? 2 : 7;
}
static uint8_t clockFaceRow(char c,int y) {
  if(c>='0' && c<='9') return CLOCK_FACE_ROWS[c-'0'][y];
  if(c==':') return (y==2 || y==3 || y==5 || y==6) ? 0x03 : 0;
  if(c=='-') return y==4 ? 0x3E : 0;
  return 0;
}
static int clockFaceWidth(const char *text) {
  int width=0;
  for(const char *c=text; *c; ++c) {
    if(c!=text) width+=2; // keep digits visually separated
    width+=clockFaceGlyphWidth(*c);
  }
  return width;
}
static void drawLargeClockText(const char *text, bool colonVisible) {
  int x=(GRID_WIDTH-clockFaceWidth(text))/2;
  for(const char *c=text; *c; ++c) {
    uint8_t width=clockFaceGlyphWidth(*c);
    for(int y=0;y<9;++y) {
      uint8_t row=(*c==':' && !colonVisible) ? 0 : clockFaceRow(*c,y);
      for(int col=0;col<width;++col)
        if(row&(1U<<col)) setPixel(x+col,y,true);
    }
    x+=width+2;
  }
}

void renderClockScreen() {

  clearLogicalDisplay();


  struct tm timeInfo;


  if (
    getLocalTime(
      &timeInfo,
      50
    )
  ) {

    char buffer[8];


    snprintf(

      buffer,
      sizeof(buffer),

      "%d:%02d",

      ambient::hour12(timeInfo.tm_hour),
      timeInfo.tm_min

    );


    // Blink against synchronized wall-clock seconds, without moving the digits.
    drawLargeClockText(buffer, (timeInfo.tm_sec & 1)==0);
    setSymbol(timeInfo.tm_hour < 12 ? SYMBOL_AM : SYMBOL_PM, true);

  } else {

    drawLargeClockText("--:--",true);
  }


  renderLogicalToRaw();


  activeSource =
    "PREVIEW CLOCK";
}


void renderDateScreen() {

  clearLogicalDisplay();


  struct tm timeInfo;


  if (
    getLocalTime(
      &timeInfo,
      50
    )
  ) {

    const char* weekday[] = {

      "SUN",
      "MON",
      "TUE",
      "WED",
      "THU",
      "FRI",
      "SAT"

    };


    char buffer[12];


    snprintf(

      buffer,
      sizeof(buffer),

      "%s %02d",

      weekday[
        timeInfo.tm_wday
      ],

      timeInfo.tm_mday

    );


    drawTextCentered(
      String(buffer),
      1
    );

  } else {

    drawTextCentered(
      "--- --",
      1
    );
  }


  renderLogicalToRaw();


  activeSource =
    "PREVIEW DATE";
}


void renderBusScreen() {

  clearLogicalDisplay();


  char buffer[16];


  snprintf(

    buffer,
    sizeof(buffer),

    "%d %d",

    mockBusETA1,
    mockBusETA2

  );


  drawTextCentered(
    String(buffer),
    1
  );


  renderLogicalToRaw();


  activeSource =
    "PREVIEW BUS";
}


void renderWeatherScreen() {

  clearLogicalDisplay();


  char buffer[16];


  snprintf(

    buffer,
    sizeof(buffer),

    "%dC %d%%",

    mockTemperature,
    mockHumidity

  );


  drawTextCentered(
    String(buffer),
    1
  );


  renderLogicalToRaw();


  activeSource =
    "PREVIEW WEATHER";
}


void renderMapTestScreen() {

  clearLogicalDisplay();


  MapTestResult result =
    runMapSelfTest();


  drawTextCentered(
    result.pass
      ? "PASS"
      : "FAIL",
    1
  );


  renderLogicalToRaw();


  activeSource =
    "PREVIEW MAP TEST";
}


void renderCurrentPreview() {

  switch (
    previewMode
  ) {

    case PREVIEW_CLOCK:
      lastPreviewClockEpoch=time(nullptr);
      renderClockScreen();
      break;

    case PREVIEW_DATE:
      renderDateScreen();
      break;

    case PREVIEW_BUS:
      refreshBusList();
      renderLiveBus();
      break;

    case PREVIEW_WEATHER:
      renderLiveWeather();
      break;

    case PREVIEW_SENSOR:
      renderLiveSensor();
      break;

    case PREVIEW_MAP_TEST:
      renderMapTestScreen();
      break;

    case PREVIEW_BUS_TEST:
      renderDeveloperBusTest();
      break;

    case PREVIEW_WEATHER_TEST:
      renderDeveloperWeatherTest();
      break;
    case PREVIEW_WEATHER_ANIMATION:
      renderPreviewWeatherAnimation();
      break;
  }


  lastPreviewRender =
    millis();
}


// A wall-clock second transition can trigger a CLOCK render before the
// usual millisecond interval elapses. Other screens retain their cadence.
static bool clockSecondChanged(time_t now,time_t last) {
  return now>=1700000000 && now!=last;
}

void updatePreview() {

  if (
    !previewLive
  ) {

    return;
  }


  if (

    millis() -
    lastPreviewRender <
    (previewMode==PREVIEW_WEATHER_ANIMATION ? 100UL : PREVIEW_RENDER_INTERVAL) &&
    !(previewMode==PREVIEW_CLOCK && clockSecondChanged(time(nullptr),lastPreviewClockEpoch))

  ) {

    return;
  }


  renderCurrentPreview();
}


// ============================================================
// TEST PATTERNS
// ============================================================

void patternBlank() {

  clearLogicalDisplay();

  renderLogicalToRaw();

  activeSource =
    "TEST BLANK";
}


void patternAllOn() {

  clearLogicalDisplay();


  for (
    uint8_t y = 0;
    y < GRID_HEIGHT;
    y++
  ) {

    for (
      uint8_t x = 0;
      x < GRID_WIDTH;
      x++
    ) {

      setPixel(
        x,
        y,
        true
      );
    }
  }


  renderLogicalToRaw();

  activeSource =
    "TEST ALL ON";
}


void patternCorners() {

  clearLogicalDisplay();


  setPixel(0, 0, true);

  setPixel(
    GRID_WIDTH - 1,
    0,
    true
  );

  setPixel(
    0,
    GRID_HEIGHT - 1,
    true
  );

  setPixel(
    GRID_WIDTH - 1,
    GRID_HEIGHT - 1,
    true
  );

  setPixel(
    20,
    4,
    true
  );

  setPixel(
    21,
    4,
    true
  );


  renderLogicalToRaw();

  activeSource =
    "TEST CORNERS";
}


void patternHorizontal() {

  clearLogicalDisplay();


  for (
    uint8_t x = 0;
    x < GRID_WIDTH;
    x++
  ) {

    setPixel(
      x,
      4,
      true
    );
  }


  renderLogicalToRaw();

  activeSource =
    "TEST HORIZONTAL";
}


void patternVertical() {

  clearLogicalDisplay();


  for (
    uint8_t y = 0;
    y < GRID_HEIGHT;
    y++
  ) {

    setPixel(
      20,
      y,
      true
    );
  }


  renderLogicalToRaw();

  activeSource =
    "TEST VERTICAL";
}


void patternCheckerboard() {

  clearLogicalDisplay();


  for (
    uint8_t y = 0;
    y < GRID_HEIGHT;
    y++
  ) {

    for (
      uint8_t x = 0;
      x < GRID_WIDTH;
      x++
    ) {

      if (
        ((x + y) & 1) == 0
      ) {

        setPixel(
          x,
          y,
          true
        );
      }
    }
  }


  renderLogicalToRaw();

  activeSource =
    "TEST CHECKER";
}


void patternSinglePixel(
  uint8_t x,
  uint8_t y
) {

  clearLogicalDisplay();

  setPixel(
    x,
    y,
    true
  );

  renderLogicalToRaw();

  activeSource =
    "TEST PIXEL";
}


void patternSymbols() {

  clearLogicalDisplay();


  for (
    uint8_t i = 0;
    i < SYMBOL_COUNT;
    i++
  ) {

    symbolState[i] =
      true;
  }


  renderLogicalToRaw();

  activeSource =
    "TEST SYMBOLS";
}


// ============================================================
// ADDRESS DESCRIPTION
// ============================================================

String driverName(
  uint8_t driver
) {

  if (driver == 0) {
    return "U1";
  }

  if (driver == 1) {
    return "U2";
  }

  return "U4";
}


String describePixel(
  uint8_t x,
  uint8_t y
) {

  uint16_t address =
    physicalAddressForXY(
      x,
      y
    );


  uint8_t driver =
    address >> 7;


  uint8_t localAddress =
    address & 0x7F;


  uint8_t byteIndex =
    localAddress >> 3;


  uint8_t bitIndex =
    localAddress & 0x07;


  String result;


  result += "(";

  result += String(x);

  result += ",";

  result += String(y);

  result += ") = 0x";

  result +=
    threeDigitHex(
      address
    );

  result += " = ";

  result +=
    driverName(
      driver
    );

  result += " / Byte ";

  result +=
    String(
      byteIndex
    );

  result += " / Bit ";

  result +=
    String(
      bitIndex
    );


  return result;
}


// ============================================================
// RAW MAPPER
// ============================================================

int mapperIndex() {

  return (

    mapperDriver * 128 +
    mapperByte * 8 +
    mapperBit

  );
}


int mapperProgress() {

  return mapperIndex() + 1;
}


void setMapperIndex(
  int index
) {

  while (
    index < 0
  ) {

    index += 384;
  }


  index =
    index % 384;


  mapperDriver =
    index / 128;


  int withinDriver =
    index % 128;


  mapperByte =
    withinDriver / 8;


  mapperBit =
    withinDriver % 8;
}


void applyMapperPattern() {

  activeSource =
    "MAPPER";


  if (
    mapperPattern ==
    MAPPER_REFERENCE
  ) {

    copyReferenceFrames();

    activeSource =
      "MAPPER REFERENCE";

    return;
  }


  if (
    mapperPattern ==
    MAPPER_ALL_OFF
  ) {

    clearRawFrames();

    return;
  }


  if (
    mapperPattern ==
    MAPPER_ALL_ON
  ) {

    fillRawFrames();

    return;
  }


  clearRawFrames();


  if (
    !mapperSingleOn
  ) {

    return;
  }


  uint8_t* frame =
    frameForDriver(
      mapperDriver
    );


  frame[mapperByte] =
    1U << mapperBit;
}


void selectCurrentMapperLED() {

  mapperPattern =
    MAPPER_SINGLE;


  mapperSingleOn =
    true;


  mapperBlinkLastChange =
    millis();


  applyMapperPattern();
}


void mapperNext() {

  setMapperIndex(
    mapperIndex() + 1
  );


  selectCurrentMapperLED();
}


void mapperPrevious() {

  setMapperIndex(
    mapperIndex() - 1
  );


  selectCurrentMapperLED();
}


void startMapperBlink() {

  mapperPattern =
    MAPPER_SINGLE;


  mapperBlinkEnabled =
    true;


  mapperSingleOn =
    true;


  mapperBlinkLastChange =
    millis();


  applyMapperPattern();
}


void stopMapperBlink() {

  mapperBlinkEnabled =
    false;


  mapperSingleOn =
    true;


  if (
    mapperPattern ==
    MAPPER_SINGLE
  ) {

    applyMapperPattern();
  }
}


void updateMapperBlink() {

  if (
    !mapperBlinkEnabled
  ) {

    return;
  }


  if (
    mapperPattern !=
    MAPPER_SINGLE
  ) {

    mapperBlinkEnabled =
      false;

    return;
  }


  if (

    millis() -
    mapperBlinkLastChange <
    mapperBlinkInterval

  ) {

    return;
  }


  mapperBlinkLastChange =
    millis();


  mapperSingleOn =
    !mapperSingleOn;


  applyMapperPattern();
}


String currentMapperDriverName() {

  return driverName(
    mapperDriver
  );
}


String currentFrameHex() {

  uint8_t* frame =
    frameForDriver(
      mapperDriver
    );


  String output;


  for (
    int i = 0;
    i < 16;
    i++
  ) {

    if (i > 0) {
      output += " ";
    }


    output +=
      twoDigitHex(
        frame[i]
      );
  }


  return output;
}


// ============================================================
// VK1640 TRANSPORT
// ============================================================

void busStart(
  const VK1640Bus &bus
) {

  digitalWrite(
    bus.clk,
    HIGH
  );

  digitalWrite(
    bus.din,
    HIGH
  );

  delayMicroseconds(
    HALF_CLOCK_US
  );

  digitalWrite(
    bus.din,
    LOW
  );

  delayMicroseconds(
    HALF_CLOCK_US
  );

  digitalWrite(
    bus.clk,
    LOW
  );
}


void busStop(
  const VK1640Bus &bus
) {

  digitalWrite(
    bus.clk,
    LOW
  );

  digitalWrite(
    bus.din,
    LOW
  );

  delayMicroseconds(
    HALF_CLOCK_US
  );

  digitalWrite(
    bus.clk,
    HIGH
  );

  delayMicroseconds(
    HALF_CLOCK_US
  );

  digitalWrite(
    bus.din,
    HIGH
  );

  delayMicroseconds(
    HALF_CLOCK_US
  );
}


void writeByte(
  const VK1640Bus &bus,
  uint8_t value
) {

  for (
    uint8_t bit = 0;
    bit < 8;
    bit++
  ) {

    digitalWrite(
      bus.clk,
      LOW
    );


    digitalWrite(
      bus.din,
      (value & 0x01)
      ? HIGH
      : LOW
    );


    delayMicroseconds(
      HALF_CLOCK_US
    );


    digitalWrite(
      bus.clk,
      HIGH
    );


    delayMicroseconds(
      HALF_CLOCK_US
    );


    value >>= 1;
  }


  digitalWrite(
    bus.clk,
    LOW
  );
}


void sendCommand(
  const VK1640Bus &bus,
  uint8_t command
) {

  busStart(bus);

  writeByte(
    bus,
    command
  );

  busStop(bus);
}


uint8_t currentBrightnessCommand() {

  int safeBrightness =
    constrain(
      v13EffectiveBrightness(),
      0,
      7
    );


  return static_cast<uint8_t>(
    0x88 +
    safeBrightness
  );
}


void writeFrame(
  const VK1640Bus &bus,
  const uint8_t frame[16]
) {

  sendCommand(

    bus,

    currentBrightnessCommand()

  );


  sendCommand(
    bus,
    0x40
  );


  busStart(bus);


  writeByte(
    bus,
    0xC0
  );


  for (
    uint8_t i = 0;
    i < 16;
    i++
  ) {

    writeByte(
      bus,
      frame[i]
    );
  }


  busStop(bus);
}


void initialiseBus(
  const VK1640Bus &bus
) {
  normalFrameSent=false;

  pinMode(
    bus.clk,
    OUTPUT
  );


  pinMode(
    bus.din,
    OUTPUT
  );


  digitalWrite(
    bus.clk,
    HIGH
  );


  digitalWrite(
    bus.din,
    HIGH
  );
}


// Raw diagnostic bypasses logical mapping and normal brightness.
void rawDiagnosticFrame(const VK1640Bus &bus, bool on) {
  normalFrameSent=false;
  sendCommand(bus, 0x88); // minimum brightness
  sendCommand(bus, 0x40);
  busStart(bus);
  writeByte(bus, 0xC0);
  for (uint8_t i = 0; i < 16; ++i) writeByte(bus, on ? 0xFF : 0x00);
  busStop(bus);
}

// Independent GPIO outputs, identical bits and shared timing. No physical bus ties.
void syncClock(uint8_t level) {
  digitalWrite(U1.clk, level); digitalWrite(U2.clk, level); digitalWrite(U4.clk, level);
}
void syncData(uint8_t level) {
  digitalWrite(U1.din, level); digitalWrite(U2.din, level); digitalWrite(U4.din, level);
}
void syncStart() {
  syncClock(HIGH); syncData(HIGH); delayMicroseconds(HALF_CLOCK_US);
  syncData(LOW); delayMicroseconds(HALF_CLOCK_US); syncClock(LOW);
}
void syncStop() {
  syncClock(LOW); syncData(LOW); delayMicroseconds(HALF_CLOCK_US);
  syncClock(HIGH); delayMicroseconds(HALF_CLOCK_US);
  syncData(HIGH); delayMicroseconds(HALF_CLOCK_US);
}
void syncByte(uint8_t value) {
  for (uint8_t bit = 0; bit < 8; ++bit) {
    syncClock(LOW); syncData((value & 1) ? HIGH : LOW);
    delayMicroseconds(HALF_CLOCK_US); syncClock(HIGH);
    delayMicroseconds(HALF_CLOCK_US); value >>= 1;
  }
  syncClock(LOW);
}
void syncCommand(uint8_t command) {
  syncStart(); syncByte(command); syncStop();
}
// Parallel transport: independent data bits, synchronized clock edges.
void syncFrameByte(uint8_t a, uint8_t b, uint8_t c) {
  for (uint8_t bit = 0; bit < 8; ++bit) {
    syncClock(LOW);
    digitalWrite(U1.din, (a & 1) ? HIGH : LOW);
    digitalWrite(U2.din, (b & 1) ? HIGH : LOW);
    digitalWrite(U4.din, (c & 1) ? HIGH : LOW);
    delayMicroseconds(HALF_CLOCK_US);
    syncClock(HIGH);
    delayMicroseconds(HALF_CLOCK_US);
    a >>= 1; b >>= 1; c >>= 1;
  }
  syncClock(LOW);
}
void syncDisplayFrame(const uint8_t* a, const uint8_t* b, const uint8_t* c) {
  syncCommand(currentBrightnessCommand());
  syncCommand(0x40);
  syncStart(); syncByte(0xC0);
  for (uint8_t i = 0; i < 16; ++i) syncFrameByte(a[i], b[i], c[i]);
  syncStop();
}

void syncDiagnosticFrame(uint8_t pattern) {
  normalFrameSent=false;
  syncCommand(0x88); syncCommand(0x40);
  syncStart(); syncByte(0xC0);
  for (uint8_t i = 0; i < 16; ++i) syncByte(pattern);
  syncStop();
}

void refreshDisplay() {
  if (staticDiagActive) {
    normalFrameSent=false;
    if (millis() - staticDiagStarted < 300000UL) { delay(1); return; }
    staticDiagActive = false;
    initialiseBus(U1); initialiseBus(U2); initialiseBus(U4);
    rawDiagTarget = 9;
  }
  if (rawDiagTarget == 3 || rawDiagTarget == 5) {
    HALF_CLOCK_US = 43;
    if (millis() - rawDiagStarted >= (rawDiagTarget == 5 ? 2000UL : 8000UL)) {
      syncDiagnosticFrame(0x00); rawDiagTarget = 9;
    } else {
      syncDiagnosticFrame(rawDiagTarget == 5 ? 0xFF : 0x11);
    }
    delay(1); return;
  }
  if (rawDiagTarget == 9) {
    HALF_CLOCK_US = 43;
    syncDiagnosticFrame(0x00);
    delay(1); return;
  }
  if (rawDiagTarget != 0) {
    if (rawDiagTarget != 9 && millis() - rawDiagStarted >= 8000UL) rawDiagTarget = 9;
    HALF_CLOCK_US = 43;
    // Use the same two output pins, optionally exchanging their roles.
    const VK1640Bus testU2 = rawDiagSwap ? VK1640Bus{U2.din, U2.clk} : U2;
    if (rawDiagTarget == 2 && rawDiagFirst) {
      initialiseBus(testU2);
      HALF_CLOCK_US = rawDiagHalf;
      rawDiagnosticFrame(testU2, true);
      HALF_CLOCK_US = 43;
    }
    // Blank the other drivers first, so only one section is illuminated.
    if (rawDiagTarget != 1) rawDiagnosticFrame(U1, false);
    if (rawDiagTarget != 2) {
      rawDiagnosticFrame(testU2, false);
      if (rawDiagSwap) rawDiagnosticFrame(U2, false);
    }
    if (rawDiagTarget != 4) rawDiagnosticFrame(U4, false);
    HALF_CLOCK_US = rawDiagHalf;
    if (rawDiagTarget == 1) rawDiagnosticFrame(U1, true);
    if (rawDiagTarget == 2 && !rawDiagFirst) {
      initialiseBus(testU2);
      rawDiagnosticFrame(testU2, true);
    }
    if (rawDiagTarget == 4) rawDiagnosticFrame(U4, true);
    HALF_CLOCK_US = 43;
    delay(1);
    return;
  }

  HALF_CLOCK_US = 43;
  // The controller retains its frame RAM. Keep the identical synchronized
  // write sequence, but only transmit changed content or a 250 ms keepalive.
  // Standard continuous refresh remains selectable for compatibility.
  uint8_t cmd=currentBrightnessCommand();
  bool changed=!normalFrameSent || cmd!=lastSentBrightness ||
    memcmp(lastSentFrame[0],frameU1,16) || memcmp(lastSentFrame[1],frameU2,16) ||
    memcmp(lastSentFrame[2],frameU4,16);
  if(!reduceDisplayWrites || changed || uint32_t(millis()-lastFrameWriteMs)>=250UL) {
    syncDisplayFrame(frameU1, frameU2, frameU4);
    memcpy(lastSentFrame[0],frameU1,16);memcpy(lastSentFrame[1],frameU2,16);memcpy(lastSentFrame[2],frameU4,16);
    lastSentBrightness=cmd;lastFrameWriteMs=millis();normalFrameSent=true;
  }

  delay(1);
}


// ============================================================
// mDNS
// ============================================================

void startMDNS() {

  if (
    WiFi.status() !=
    WL_CONNECTED
  ) {

    return;
  }


  if (
    mdnsActive
  ) {

    return;
  }


  if (
    MDNS.begin(
      MDNS_HOSTNAME
    )
  ) {

    mdnsActive =
      true;


    MDNS.addService(
      "http",
      "tcp",
      80
    );


    Serial0.println(
      "[mDNS] http://ikea-clock.local"
    );

  } else {

    Serial0.println(
      "[mDNS] Failed to start"
    );
  }
}


// Device provisioning. Wi-Fi must be started before drawing random codes.
static String newDeviceCode() {
  char buf[33];
  snprintf(buf,sizeof(buf),"%08lx%08lx%08lx%08lx",
    (unsigned long)esp_random(),(unsigned long)esp_random(),
    (unsigned long)esp_random(),(unsigned long)esp_random());
  return String(buf);
}
static bool validDeviceCode(const String &code) {
  if(code.length()!=32)return false;
  for(unsigned i=0;i<code.length();++i){
    char c=code[i];if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;
  }
  return true;
}
static bool initialiseDeviceCredentials() {
  credentialsReady=false;
  // Enable RF entropy before generating credentials. Do not join a network.
  if(!WiFi.mode(WIFI_STA))return false;
  if(!preferences.begin("kortauth",false))return false;
  adminPassword=preferences.getString("admin","");
  setupAPPassword=preferences.getString("ap","");
  if(!validDeviceCode(adminPassword) || !validDeviceCode(setupAPPassword) || adminPassword==setupAPPassword) {
    adminPassword=newDeviceCode();setupAPPassword=newDeviceCode();
    if(adminPassword==setupAPPassword ||
       !preferences.putString("admin",adminPassword) ||
       !preferences.putString("ap",setupAPPassword)) {
      preferences.end();return false;
    }
  }
  credentialsReady=preferences.getString("admin","")==adminPassword &&
    preferences.getString("ap","")==setupAPPassword;
  preferences.end();return credentialsReady;
}
static void printDeviceCodes() {
  if(!credentialsReady){Serial0.println("[USB] Credentials unavailable; erase and reflash.");return;}
  Serial0.println("[USB] PRIVATE device codes. Do not share or screenshot.");
  Serial0.print("Setup Wi-Fi: ");Serial0.println(SETUP_AP_SSID);
  Serial0.print("Setup Wi-Fi password: ");Serial0.println(setupAPPassword);
  Serial0.print("Web username: ");Serial0.println(ADMIN_USERNAME);
  Serial0.print("Web password: ");Serial0.println(adminPassword);
}
static void serviceUsbCommands() {
  static char line[40];static uint8_t len=0;static bool overflow=false;
  while(Serial0.available()) {
    int c=Serial0.read();
    if(c=='\n'||c=='\r'){
      line[len]=0;
      if(!overflow && !strcmp(line,"SHOW CODES"))printDeviceCodes();
      len=0;overflow=false;
    } else if(len<sizeof(line)-1)line[len++]=char(c);
    else overflow=true;
  }
}
static bool adminAuthenticated() {
  if(!credentialsReady){server.send(503,"text/plain","Device credentials unavailable");return false;}
  if(server.authenticate(ADMIN_USERNAME,adminPassword.c_str()))return true;
  server.requestAuthentication(DIGEST_AUTH,"KORTLINJE","Authentication required");
  return false;
}

// ============================================================
// WI-FI
// ============================================================

bool connectSavedWiFi() {

  if (
    wifiSSID.length() == 0
  ) {

    return false;
  }


  Serial0.println();


  Serial0.println("[WiFi] Connecting to saved network");


  WiFi.mode(
    WIFI_STA
  );


  WiFi.begin(
    wifiSSID.c_str(),
    wifiPassword.c_str()
  );


  unsigned long started =
    millis();


  while (

    WiFi.status() !=
    WL_CONNECTED &&

    millis() - started <
    20000

  ) {

    Serial0.print(".");

    refreshDisplay();
  }


  Serial0.println();


  if (
    WiFi.status() ==
    WL_CONNECTED
  ) {

    setupAPActive =
      false;


    Serial0.println(
      "[WiFi] Connected"
    );


    Serial0.print(
      "[WiFi] IP: "
    );


    Serial0.println(
      WiFi.localIP()
    );


    Serial0.print(
      "[WiFi] RSSI: "
    );


    Serial0.print(
      WiFi.RSSI()
    );


    Serial0.println(
      " dBm"
    );


    startMDNS();


    return true;
  }


  Serial0.println(
    "[WiFi] Connection failed"
  );


  return false;
}


void startSetupAP() {

  Serial0.println();


  Serial0.println(
    "[SETUP] Starting configuration Wi-Fi"
  );


  if (
    mdnsActive
  ) {

    MDNS.end();

    mdnsActive =
      false;
  }


  WiFi.disconnect();


  WiFi.mode(
    WIFI_AP
  );


  if(!credentialsReady || !WiFi.softAP(SETUP_AP_SSID,setupAPPassword.c_str())) {
    setupAPActive=false;setupNetworkStarted=false;
    Serial0.println("[SETUP] Protected setup network could not start");
    return;
  }
  setupNetworkStarted=true;
  setupAPActive=true;


  Serial0.print(
    "[SETUP] Network: "
  );


  Serial0.println(
    SETUP_AP_SSID
  );


  Serial0.println("[SETUP] Type SHOW CODES in the USB Serial Monitor (115200 baud).");


  Serial0.print(
    "[SETUP] Open: http://"
  );


  Serial0.println(
    WiFi.softAPIP()
  );
}


// ============================================================
// NTP
// ============================================================

void startNTP() {

  if (
    WiFi.status() !=
    WL_CONNECTED
  ) {

    timeIsValid =
      false;

    return;
  }


  Serial0.println(
    "[NTP] Starting sync..."
  );


  configTzTime(

    TZ_INFO,

    NTP_SERVER_1,
    NTP_SERVER_2,
    NTP_SERVER_3

  );


  struct tm timeInfo;


  unsigned long started =
    millis();


  while (

    !getLocalTime(
      &timeInfo,
      500
    ) &&

    millis() - started <
    15000

  ) {

    Serial0.print(".");

    refreshDisplay();
  }


  Serial0.println();


  if (
    getLocalTime(
      &timeInfo,
      100
    )
  ) {

    timeIsValid =
      true;


    Serial0.println(
      "[NTP] Sync successful"
    );

  } else {

    timeIsValid =
      false;


    Serial0.println(
      "[NTP] Sync failed"
    );
  }
}


// ============================================================
// CLOCK
// ============================================================

String getCurrentTimeString() {

  struct tm timeInfo;


  if (
    !getLocalTime(
      &timeInfo,
      50
    )
  ) {

    return "Not synchronized";
  }


  char buffer[40];


  strftime(

    buffer,
    sizeof(buffer),

    "%a %d %b %Y %H:%M:%S",

    &timeInfo

  );


  return String(buffer);
}


void printCurrentTime() {

  if (

    millis() -
    lastClockPrint <
    CLOCK_PRINT_INTERVAL

  ) {

    return;
  }


  lastClockPrint =
    millis();


  Serial0.print(
    "[CLOCK] "
  );


  Serial0.println(
    getCurrentTimeString()
  );
}


// ============================================================
// WEB STYLE
// ============================================================

String commonStyle() {
  return R"rawliteral(<style>
body{max-width:720px;margin:16px auto;padding:0 12px;background:#f3f2ed;color:#222522;font:15px -apple-system,BlinkMacSystemFont,Arial,sans-serif}
.card{background:white;border:1px solid #ddd;border-radius:9px;padding:14px;margin:12px 0}
button,.button{display:inline-block;background:#354d3d;color:white;border:0;border-radius:6px;padding:10px 12px;margin:4px;text-decoration:none;font:inherit}
.secondary{background:#e6e7e0;color:#29342c}input,select{font:inherit;box-sizing:border-box;padding:8px;max-width:100%}
.matrix{display:grid;grid-template-columns:repeat(42,1fr);gap:1px;background:#292929;padding:4px}.pixel{aspect-ratio:1;background:#424242}.pixel.on{background:#fff0bf}
.symbol{margin:4px;padding:6px;background:#ddd}.symbol.on{background:#222;color:white}a{color:#354d3d}
</style>)rawliteral";
}


// ============================================================
// MATRIX PREVIEW
// ============================================================

void appendMatrixPreview(
  String &page
) {

  page +=
    "<div class='matrix'>";


  for (
    uint8_t y = 0;
    y < GRID_HEIGHT;
    y++
  ) {

    for (
      uint8_t x = 0;
      x < GRID_WIDTH;
      x++
    ) {

      if (
        getPixel(
          x,
          y
        )
      ) {

        page +=
          "<div class='pixel on'></div>";

      } else {

        page +=
          "<div class='pixel'></div>";
      }
    }
  }


  page +=
    "</div>";
}


// ============================================================
// ROOT PAGE
// ============================================================

void handleRoot() {
  renderDashboard();
}

// ============================================================
// PREVIEW PAGE
// ============================================================

String previewModeName() {
  switch (previewMode) {
    case PREVIEW_CLOCK: return "CLOCK";
    case PREVIEW_BUS: return "BUS";
    case PREVIEW_WEATHER: return "WEATHER";
    case PREVIEW_SENSOR: return "SENSOR";
    case PREVIEW_DATE: return "DATE TEST";
    case PREVIEW_MAP_TEST: return "MAP TEST";
    case PREVIEW_BUS_TEST: return "BUS TEST DATA";
    case PREVIEW_WEATHER_TEST: return "WEATHER TEST DATA";
    case PREVIEW_WEATHER_ANIMATION: return "WEATHER ANIMATION TEST";
  }
  return "UNKNOWN";
}

static const char* apiAttribution() {
  return "<p class='muted'>Data: Citybus Limited and HKSAR Government via <a href='https://data.gov.hk/'>DATA.GOV.HK</a>; "
         "<a href='https://www.hko.gov.hk/'>Hong Kong Observatory</a> (HKSAR Government); "
         "rain probability derived from <a href='https://open-meteo.com/'>Open-Meteo.com</a> "
         "(<a href='https://creativecommons.org/licenses/by/4.0/'>CC BY 4.0</a>; free API for non-commercial use). "
         "Data ownership remains with providers.</p>";
}

void handlePreviewPage() {
  previewLive=true;
  if(previewMode==PREVIEW_WEATHER_ANIMATION)previewAnimationStarted=millis();
  renderCurrentPreview();
  String page="<!doctype html><meta name='viewport' content='width=device-width,initial-scale=1'><title>Screen preview</title>";
  page+=commonStyle();page+="<h1>Screen preview</h1><p><a href='/?page=tools'>Tools</a></p><div class='card'>";
  page+=previewModeName();appendMatrixPreview(page);page+=apiAttribution();page+="</div><form method='POST' action='/preview-action'>";
  page+="<button name='action' value='clock'>Clock</button><button name='action' value='bus'>Bus</button><button name='action' value='weather'>Weather</button></form>";
  page+="<form method='POST' action='/preview-action'><label>Weather icon / animation</label><select name='icon'>";
  const char *names[]={"Sun","Partly cloudy","Clouds","Light rain","Heavy rain","Thunder","Moon","Fog","Wind"};
  for(int i=0;i<9;i++){page+="<option value='";page+=String(i);page+="'>";page+=names[i];page+="</option>";}
  page+="</select><button name='action' value='weather-test'>Icon</button><button name='action' value='weather-animation'>Animation (12 s)</button></form>";
  page+="<form method='POST' action='/resume-live'><button>Resume live display</button></form>";
  server.send(200,"text/html",page);
}
void handlePreviewAction() {
  String action=server.arg("action");
  if(action=="clock")previewMode=PREVIEW_CLOCK;
  else if(action=="bus")previewMode=PREVIEW_BUS;
  else if(action=="weather")previewMode=PREVIEW_WEATHER;
  else if(action=="weather-animation" || action=="weather-test"){
    previewTestIcon=constrain(server.arg("icon").toInt(),0,8);
    previewMode=action=="weather-animation"?PREVIEW_WEATHER_ANIMATION:PREVIEW_WEATHER_TEST;
    previewAnimationStarted=millis();
  }else{server.send(400,"text/plain","Unknown preview");return;}
  previewLive=true;renderCurrentPreview();
  server.sendHeader("Location","/preview"); server.send(303,"text/plain","");
}

// ============================================================
// DISPLAY TEST WEB PAGE
// ============================================================

void handleTestPage() {
  String page="<!doctype html><meta name='viewport' content='width=device-width,initial-scale=1'><title>Display test</title>";
  page+=commonStyle();page+="<h1>Physical display test</h1><p><a href='/?page=tools'>Tools</a></p>";
  page+="<div class='card'>";appendMatrixPreview(page);page+="</div>";
  page+="<p>Patterns are temporary and run at minimum brightness. Disconnect power if the hardware behaves unexpectedly.</p><form method='POST' action='/test-action'>";
  const char *actions[]={"blank","all","corners","horizontal","vertical","checker","symbols","symbol-am","symbol-pm","symbol-zz"};
  const char *labels[]={"Blank","All On","Corners + Centre","Horizontal Line","Vertical Line","Checkerboard","All Symbols","AM","PM","Zz"};
  for(uint8_t i=0;i<10;++i){page+="<button name='action' value='";page+=actions[i];page+="'>";page+=labels[i];page+="</button>";}
  page+="</form><form method='POST' action='/resume-live'><button>Resume live display</button></form>";
  server.send(200,"text/html",page);
}
void handleTestAction() {
  String action=server.arg("action");
  resumeOutput();holdDiagnosticPreview();
  if(action=="blank")patternBlank();
  else if(action=="all")patternAllOn();
  else if(action=="corners")patternCorners();
  else if(action=="horizontal")patternHorizontal();
  else if(action=="vertical")patternVertical();
  else if(action=="checker")patternCheckerboard();
  else if(action=="symbols")patternSymbols();
  else if(action=="symbol-am" || action=="symbol-pm" || action=="symbol-zz"){
    clearLogicalDisplay();
    setSymbol(action=="symbol-am"?SYMBOL_AM:action=="symbol-pm"?SYMBOL_PM:SYMBOL_SNZ,true);
    renderLogicalToRaw();activeSource="TEST INDICATOR";
  } else {resumeOutput();renderV13Screen();server.send(400,"text/plain","Unknown display test");return;}
  // Minimum brightness, expires with the normal diagnostic hold.
  setPublicTestBrightness();
  server.sendHeader("Location","/test");server.send(303,"text/plain","");
}

// ============================================================
// RAW MAPPER WEB PAGE
// ============================================================

void handleMapperPage() {

  String page;


  page.reserve(
    11000
  );


  page +=
    "<!DOCTYPE html>"
    "<html>"
    "<head>"

    "<meta name='viewport' "
    "content='width=device-width,initial-scale=1'>"

    "<title>Raw LED Mapper</title>";


  page +=
    commonStyle();


  page +=
    "</head>"
    "<body>"

    "<h1>Raw LED Mapper</h1>"

    "<div class='version'>"
    "IKEA Smart Clock v";


  page +=
    FIRMWARE_VERSION;


  page +=
    "</div>"

    "<div class='card'>"

    "<div class='mapperCurrent'>";


  page +=
    currentMapperDriverName();


  page +=
    " / Byte ";


  page +=
    String(
      mapperByte
    );


  page +=
    " / Bit ";


  page +=
    String(
      mapperBit
    );


  page +=
    "</div>"

    "<div class='mapperProgress'>";


  page +=
    String(
      mapperProgress()
    );


  page +=
    " / 384";


  if (
    mapperBlinkEnabled
  ) {

    page +=
      " | BLINKING";

  } else {

    page +=
      " | STATIC";
  }


  page +=
    "</div>"

    "<form "
    "method='POST' "
    "action='/mapper-action'>"

    "<button name='action' value='prev'>Previous</button>";


  if (
    mapperBlinkEnabled
  ) {

    page +=
      "<button name='action' value='blink'>"
      "Stop Blink"
      "</button>";

  } else {

    page +=
      "<button name='action' value='blink'>"
      "Blink"
      "</button>";
  }


  page +=
    "<button name='action' value='next'>Next</button>"

    "<h3>Jump</h3>"

    "<label>Driver</label>"

    "<select name='driver'>";


  page +=
    "<option value='0'";


  page +=
    optionSelected(
      mapperDriver == 0
    );


  page +=
    ">U1</option>"

    "<option value='1'";


  page +=
    optionSelected(
      mapperDriver == 1
    );


  page +=
    ">U2</option>"

    "<option value='2'";


  page +=
    optionSelected(
      mapperDriver == 2
    );


  page +=
    ">U4</option>"

    "</select>"

    "<label>Byte</label>"

    "<input "
    "type='number' "
    "min='0' "
    "max='15' "
    "name='byte' "
    "value='";


  page +=
    String(
      mapperByte
    );


  page +=
    "'>"

    "<label>Bit</label>"

    "<input "
    "type='number' "
    "min='0' "
    "max='7' "
    "name='bit' "
    "value='";


  page +=
    String(
      mapperBit
    );


  page +=
    "'>"

    "<button name='action' value='go'>Jump</button>"

    "<h3>Blink speed</h3>"

    "<select name='blinkInterval'>";


  const unsigned long blinkSpeeds[] = {

    250,
    500,
    1000,
    2000

  };


  for (
    int i = 0;
    i < 4;
    i++
  ) {

    page +=
      "<option value='";


    page +=
      String(
        blinkSpeeds[i]
      );


    page +=
      "'";


    page +=
      optionSelected(
        mapperBlinkInterval ==
        blinkSpeeds[i]
      );


    page +=
      ">";


    page +=
      String(
        blinkSpeeds[i]
      );


    page +=
      " ms</option>";
  }


  page +=
    "</select>"

    "<button name='action' value='speed'>Set Speed</button>"

    "<h3>Raw Patterns</h3>"

    "<button name='action' value='off'>All Off</button>"

    "<button name='action' value='on'>All On</button>"

    "<button name='action' value='reference'>Reference</button>"

    "</form>"

    "</div>"

    "<div class='card'>"

    "<h2>Current Driver Frame</h2>"

    "<div class='mono'>";


  page +=
    currentFrameHex();


  page +=
    "</div>"

    "</div>"

    "<div class='card'>"

    "<a class='button secondary' href='/preview'>"
    "Screen Preview"
    "</a>"

    "<a class='button secondary' href='/test'>"
    "Display Test"
    "</a>"

    "<a class='button secondary' href='/'>"
    "Back to Home"
    "</a>"

    "</div>"

    "</body>"
    "</html>";


  server.send(
    200,
    "text/html",
    page
  );
}


void handleMapperAction() {

  previewLive =
    false;


  if (
    server.hasArg(
      "blinkInterval"
    )
  ) {

    unsigned long requested =
      server.arg(
        "blinkInterval"
      ).toInt();


    if (

      requested == 250 ||
      requested == 500 ||
      requested == 1000 ||
      requested == 2000

    ) {

      mapperBlinkInterval =
        requested;
    }
  }


  String action =
    server.arg(
      "action"
    );


  if (
    action == "next"
  ) {

    mapperNext();

  } else if (
    action == "prev"
  ) {

    mapperPrevious();

  } else if (
    action == "blink"
  ) {

    if (
      mapperBlinkEnabled
    ) {

      stopMapperBlink();

    } else {

      startMapperBlink();
    }

  } else if (
    action == "go"
  ) {

    mapperDriver =
      constrain(
        server.arg("driver").toInt(),
        0,
        2
      );


    mapperByte =
      constrain(
        server.arg("byte").toInt(),
        0,
        15
      );


    mapperBit =
      constrain(
        server.arg("bit").toInt(),
        0,
        7
      );


    selectCurrentMapperLED();

  } else if (
    action == "speed"
  ) {

    mapperBlinkLastChange =
      millis();

  } else if (
    action == "off"
  ) {

    mapperBlinkEnabled =
      false;


    mapperPattern =
      MAPPER_ALL_OFF;


    applyMapperPattern();

  } else if (
    action == "on"
  ) {

    mapperBlinkEnabled =
      false;


    mapperPattern =
      MAPPER_ALL_ON;


    applyMapperPattern();

  } else if (
    action == "reference"
  ) {

    mapperBlinkEnabled =
      false;


    mapperPattern =
      MAPPER_REFERENCE;


    applyMapperPattern();
  }


  server.sendHeader(
    "Location",
    "/mapper"
  );


  server.send(
    303,
    "text/plain",
    ""
  );
}


// ============================================================
// SETTINGS ACTIONS
// ============================================================

void handleSaveDisplay() {
  const char *keys[]={"brightness","nightBrightness","lateNightBrightness"};
  int levels[3]={};
  for(int i=0;i<3;++i) {
    String v=server.arg(keys[i]);
    if(v.length()!=1 || v[0]<'0' || v[0]>'7') {
      server.send(400,"text/plain","Brightness levels must be 0-7");return;
    }
    levels[i]=v[0]-'0';
  }

  String mode =
    server.arg(
      "mode"
    );


  if (

    mode == "AUTO" ||
    mode == "CLOCK" ||
    mode == "BUS" ||
    mode == "WEATHER" ||
    mode == "SENSOR"

  ) {

    displayMode =
      mode;
  }


  brightness=levels[0];nightBrightness=levels[1];lateNightBrightness=levels[2];
  reduceDisplayWrites=server.hasArg("reduceWrites");
  normalFrameSent=false;

  saveDisplaySettings();
  loadV13Config();
  resetRemoteForSettings();
  resumeOutput();
  renderV13Screen();


  server.sendHeader(
    "Location",
    "/?page=settings"
  );


  server.send(
    303,
    "text/plain",
    ""
  );
}


void handleSaveAuto() {

  morningBusEnabled =
    server.hasArg(
      "busEnabled"
    );


  String startValue =
    server.arg(
      "busStart"
    );


  String endValue =
    server.arg(
      "busEnd"
    );


  if (
    validTimeString(
      startValue
    )
  ) {

    morningBusStart =
      startValue;
  }


  if (
    validTimeString(
      endValue
    )
  ) {

    morningBusEnd =
      endValue;
  }


  saveAutoSettings();
  loadV13Config();


  server.sendHeader(
    "Location",
    "/?page=schedule"
  );


  server.send(
    303,
    "text/plain",
    ""
  );
}


void handleSaveBus() {

  busRoute =
    server.arg(
      "route"
    );


  busDirection =
    server.arg(
      "direction"
    );


  busStopID =
    server.arg(
      "stopID"
    );


  saveBusSettings();


  server.sendHeader(
    "Location",
    "/"
  );


  server.send(
    303,
    "text/plain",
    ""
  );
}


// ============================================================
// WI-FI SAVE
// ============================================================

void handleSaveWiFi() {

  String newSSID =
    server.arg(
      "ssid"
    );


  String newPassword =
    server.arg(
      "password"
    );


  newSSID.trim();


  if (
    newSSID.length() == 0
  ) {

    server.send(
      400,
      "text/plain",
      "Wi-Fi network name cannot be empty."
    );


    return;
  }


  if (

    newPassword.length() == 0 &&
    newSSID == wifiSSID

  ) {

    newPassword =
      wifiPassword;
  }


  wifiSSID =
    newSSID;


  wifiPassword =
    newPassword;


  saveWiFiSettings();


  String response =
    R"rawliteral(

<!DOCTYPE html>

<html>

<head>

<meta
  name="viewport"
  content="width=device-width,initial-scale=1">

<title>Wi-Fi Saved</title>

<style>

body{

  font-family:
    -apple-system,
    BlinkMacSystemFont,
    "Segoe UI",
    sans-serif;

  max-width:520px;
  margin:50px auto;
  padding:0 20px;

  text-align:center;

  color:#222;
}

.status{

  margin-top:28px;

  padding:14px;

  border-radius:10px;

  background:#f2f2f2;

  color:#555;
}

a{

  display:inline-block;

  margin-top:22px;

  padding:12px 18px;

  background:#222;

  color:white;

  text-decoration:none;

  border-radius:8px;
}

</style>

</head>

<body>

<h2>Wi-Fi settings saved</h2>

<p>
The clock is restarting and connecting to your Wi-Fi.
</p>

<div
  class="status"
  id="status">

Restarting clock...

</div>

<a href="http://ikea-clock.local">
Open Clock Manually
</a>

<script>

const target =
  "http://ikea-clock.local/";

let attempts = 0;


async function findClock(){

  attempts++;

  const status =
    document.getElementById(
      "status"
    );


  if(attempts < 3){

    status.textContent =
      "Waiting for clock to restart...";

  }else{

    status.textContent =
      "Looking for IKEA Smart Clock...";
  }


  try{

    await fetch(
      target,
      {
        mode:"no-cors",
        cache:"no-store"
      }
    );


    status.textContent =
      "Clock found. Opening...";


    setTimeout(
      function(){

        window.location.href =
          target;

      },
      500
    );

  }catch(error){

    status.textContent =
      "Waiting for clock to reconnect...";
  }
}


setTimeout(
  findClock,
  5000
);


setInterval(
  findClock,
  3000
);

</script>

</body>

</html>

)rawliteral";


  server.send(
    200,
    "text/html",
    response
  );


  delay(
    1200
  );


  ESP.restart();
}


// ============================================================
// OTA FIRMWARE UPDATE
// ============================================================

bool otaAuthenticated() { return adminAuthenticated();
}


// ------------------------------------------------------------

void handleUpdatePage() {

  if (
    !otaAuthenticated()
  ) {

    return;
  }


  String page;


  page.reserve(
    7000
  );


  page +=
    "<!DOCTYPE html>"
    "<html>"
    "<head>"

    "<meta name='viewport' "
    "content='width=device-width,initial-scale=1'>"

    "<title>Firmware Update</title>";


  page +=
    commonStyle();


  page +=
    "</head>"
    "<body>"

    "<h1>Firmware Update</h1>"

    "<div class='version'>"
    "Current firmware v";


  page +=
    FIRMWARE_VERSION;


  page +=
    "</div>"

    "<div class='card'>"

    "<h2>Upload Firmware</h2>"

    "<div class='warning'>"

    "<strong>Use the normal application .bin file.</strong>"
    "<br><br>"
    "Do NOT upload a file containing "
    "<strong>.merged.bin</strong>, "
    "bootloader.bin or partitions.bin."

    "</div>"

    "<p>"
    "In Arduino IDE use "
    "<strong>Sketch → Export Compiled Binary</strong>, "
    "then choose the file named something like:"
    "</p>"

    "<div class='mono'>"
    "smart_clock_v1.2.6.ino.bin"
    "</div>"

    "<form "
    "method='POST' "
    "action='/update' "
    "enctype='multipart/form-data' "
    "onsubmit='document.getElementById(\"uploadStatus\").style.display=\"block\";'>"

    "<label>Firmware .bin</label>"

    "<input "
    "type='file' "
    "name='firmware' "
    "accept='.bin' "
    "required>"

    "<button type='submit'>"
    "Upload & Install"
    "</button>"

    "</form>"

    "<div "
    "id='uploadStatus' "
    "class='warning' "
    "style='display:none;'>"

    "Uploading firmware. "
    "Do not disconnect power or Wi-Fi."

    "</div>"

    "</div>"

    "<div class='card'>"

    "<a "
    "class='button secondary' "
    "href='/'>"
    "Back to Home"
    "</a>"

    "</div>"

    "</body>"
    "</html>";


  server.send(
    200,
    "text/html",
    page
  );
}


// ------------------------------------------------------------

// OTA accepts one authenticated upload transaction only. The streaming
// callback must not send HTTP responses while a multipart request is parsing.
static bool requestAllowed(bool respond);
static bool otaUploadAccepted=false,otaUploadSucceeded=false;
void handleFirmwareUpload() {
  HTTPUpload &upload=server.upload();
  if(upload.status==UPLOAD_FILE_START) {
    if(otaUploadAccepted)Update.abort();
    otaUploadAccepted=otaUploadSucceeded=false;
    firmwareUpdateInProgress=false;
    if(!requestAllowed(false) || !server.authenticate(ADMIN_USERNAME,adminPassword.c_str()))return;
    if(!Update.begin(UPDATE_SIZE_UNKNOWN))return;
    otaUploadAccepted=true;firmwareUpdateInProgress=true;
    previewLive=false;mapperBlinkEnabled=false;
  } else if(upload.status==UPLOAD_FILE_WRITE) {
    if(!otaUploadAccepted)return;
    if(Update.write(upload.buf,upload.currentSize)!=upload.currentSize){
      Update.abort();otaUploadAccepted=false;firmwareUpdateInProgress=false;
    }
  } else if(upload.status==UPLOAD_FILE_END) {
    if(!otaUploadAccepted)return;
    otaUploadSucceeded=upload.totalSize>0 && Update.end(true) && !Update.hasError();
    if(!otaUploadSucceeded){Update.abort();firmwareUpdateInProgress=false;}
    otaUploadAccepted=false;
  } else if(upload.status==UPLOAD_FILE_ABORTED) {
    if(otaUploadAccepted)Update.abort();
    otaUploadAccepted=otaUploadSucceeded=false;firmwareUpdateInProgress=false;
  }
}
void handleUpdateComplete() {
  if(!requestAllowed(true) || !otaAuthenticated()){
    if(otaUploadAccepted)Update.abort();
    otaUploadAccepted=otaUploadSucceeded=false;firmwareUpdateInProgress=false;return;
  }
  if(!otaUploadSucceeded || Update.hasError()){
    if(otaUploadAccepted)Update.abort();
    otaUploadAccepted=otaUploadSucceeded=false;firmwareUpdateInProgress=false;
    server.send(400,"text/plain","No complete valid firmware application was uploaded");
    return;
  }
  otaUploadAccepted=otaUploadSucceeded=false;
  server.send(200,"text/html","<!doctype html><meta http-equiv='refresh' content='8;url=/'><h2>Firmware update successful</h2><p>The clock is restarting.</p>");
  delay(1500);ESP.restart();
}

// ============================================================
// SYSTEM ACTIONS
// ============================================================

void handleResync() {

  startNTP();


  server.sendHeader(
    "Location",
    "/"
  );


  server.send(
    303,
    "text/plain",
    ""
  );
}


void handleRestart() {

  server.send(
    200,
    "text/html",

    "<h2>Restarting...</h2>"
    "<p>"
    "<a href='http://ikea-clock.local'>"
    "Return to IKEA Smart Clock"
    "</a>"
    "</p>"
  );


  delay(
    800
  );


  ESP.restart();
}


#include "v13_runtime.h"
static void setPublicTestBrightness(){v13Runtime.effectiveBrightness=0;}

static int v13EffectiveBrightness() {
  return v13Runtime.effectiveBrightness;
}

// ============================================================
// WEB SERVER
// ============================================================

// Every state and diagnostic page requires the device administrator code.
// Protect changing settings as well as OTA, and remove the obsolete single-bus endpoint.
static bool requestAllowed(bool respond) {
  if(!credentialsReady){if(respond)server.send(503,"text/plain","Device credentials unavailable");return false;}
  // Local-only: prevent a browser from reaching us via an unrelated Host or Origin.
  String host=server.hostHeader();
  String ip=setupAPActive?WiFi.softAPIP().toString():WiFi.localIP().toString();
  if(host!=ip && host!=ip+":80" && host!="ikea-clock.local" && host!="ikea-clock.local:80"){
    if(respond)server.send(403,"text/plain","Use the local clock address");return false;
  }
  String origin=server.header("Origin");
  if(origin.length() && origin!=String("http://")+host){
    if(respond)server.send(403,"text/plain","Cross-origin requests are disabled");return false;
  }
  return true;
}
static void guardedRoute(const char *path,HTTPMethod method,void (*handler)()) {
  server.on(path,method,[handler](){ if(requestAllowed(true) && adminAuthenticated())handler(); });
}
void startWebServer() {
  const char *headers[]={"Origin"};
  server.collectHeaders(headers,1);
  guardedRoute("/live",HTTP_GET,handleLivePage);
  guardedRoute("/live.json",HTTP_GET,handleLiveJson);
  guardedRoute("/preview/bus",HTTP_GET,[](){handleActualPreview(true);});
  guardedRoute("/preview/weather",HTTP_GET,[](){handleActualPreview(false);});
  guardedRoute("/save-night",HTTP_POST,handleSaveNight);
  guardedRoute("/save-bus-routes",HTTP_POST,handleSaveBusRoutes);
  guardedRoute("/save-ambient",HTTP_POST,handleSaveAmbient);
  guardedRoute("/control",HTTP_GET,handleControlPage);
  guardedRoute("/control",HTTP_POST,handleControlAction);
  guardedRoute("/resume-live",HTTP_POST,handleResumeLive);
  guardedRoute("/",HTTP_GET,handleRoot);
  guardedRoute("/preview",HTTP_GET,[](){holdDiagnosticPreview();handlePreviewPage();});
  guardedRoute("/preview-action",HTTP_POST,[](){holdDiagnosticPreview();handlePreviewAction();});
  guardedRoute("/test",HTTP_GET,handleTestPage);
  guardedRoute("/test-action",HTTP_POST,[](){holdDiagnosticPreview();handleTestAction();});
  guardedRoute("/save-display",HTTP_POST,handleSaveDisplay);
  guardedRoute("/save-auto",HTTP_POST,handleSaveAuto);
  guardedRoute("/save-wifi",HTTP_POST,handleSaveWiFi);
  guardedRoute("/resync",HTTP_POST,handleResync);
  guardedRoute("/restart",HTTP_POST,handleRestart);
  // OTA checks credentials in its own handler; guard the origin on both paths.
  server.on("/update",HTTP_GET,[](){if(requestAllowed(true))handleUpdatePage();});
  server.on("/update",HTTP_POST,handleUpdateComplete,handleFirmwareUpload);
  server.begin();
  Serial0.println("[WEB] Protected local server started");
}

// ============================================================
// NETWORK HEALTH
// ============================================================

void checkWiFi() {

  if (
    setupAPActive || !credentialsReady
  ) {

    return;
  }


  if (

    millis() -
    lastWiFiCheck <
    WIFI_CHECK_INTERVAL

  ) {

    return;
  }


  lastWiFiCheck =
    millis();


  if (
    WiFi.status() ==
    WL_CONNECTED
  ) {

    wifiLostAt =
      0;


    if (
      !mdnsActive
    ) {

      startMDNS();
    }


    return;
  }


  if (
    wifiLostAt == 0
  ) {

    wifiLostAt =
      millis();


    Serial0.println(
      "[WiFi] Connection lost"
    );


    WiFi.reconnect();


    return;
  }


  if (

    millis() -
    wifiLostAt >
    30000

  ) {

    Serial0.println(
      "[WiFi] Reconnect failed. Starting setup mode."
    );


    startSetupAP();


    wifiLostAt =
      0;
  }
}


// ============================================================
// SETUP
// ============================================================

void setup() {

  Serial0.begin(
    115200
  );


  delay(
    1000
  );


  Serial0.println();

  Serial0.println(
    "======================================"
  );

  Serial0.println(
    "     KORTLINJE SMART CLOCK v1.0.0-rc.1"
  );

  Serial0.println(
    "======================================"
  );


  WiFi.persistent(false);
  if(!initialiseDeviceCredentials()){
    Serial0.println("[SECURITY] Device setup failed. Networking disabled; erase and reflash.");
    WiFi.mode(WIFI_OFF);
  }
  loadSettings();
  loadBusRoutesAtBoot();
  loadV13Config();
  setMockSensorData();


  clearLogicalDisplay();


  copyReferenceFrames();


  initialiseBus(
    U1
  );

  initialiseBus(
    U2
  );

  initialiseBus(
    U4
  );


  refreshDisplay();


  bool connected =
    credentialsReady && connectSavedWiFi();


  if (
    connected
  ) {

    startNTP();

  } else if(credentialsReady) {

    startSetupAP();
  }


  if(credentialsReady && (connected || setupNetworkStarted)) {
    startWebServer();
    startV13Network();
  }
  renderV13Screen();


  MapTestResult mapResult =
    runMapSelfTest();


  Serial0.println();

  Serial0.println(
    "[MAP] Self-test"
  );


  Serial0.print(
    "[MAP] Matrix pixels: "
  );

  Serial0.println(
    mapResult.matrixInputs
  );


  Serial0.print(
    "[MAP] Symbol bits: "
  );

  Serial0.println(
    mapResult.symbolInputs
  );


  Serial0.print(
    "[MAP] Unique addresses: "
  );

  Serial0.println(
    mapResult.uniqueAddresses
  );


  Serial0.print(
    "[MAP] Duplicates: "
  );

  Serial0.println(
    mapResult.duplicates
  );


  Serial0.print(
    "[MAP] Invalid: "
  );

  Serial0.println(
    mapResult.invalid
  );


  Serial0.print(
    "[MAP] Missing: "
  );

  Serial0.println(
    mapResult.missing
  );


  Serial0.print(
    "[MAP] RESULT: "
  );

  Serial0.println(
    mapResult.pass
    ? "PASS"
    : "FAIL"
  );


  Serial0.println();

  Serial0.println(
    "[SYSTEM] Ready"
  );


  if (
    setupAPActive
  ) {

    Serial0.println(
      "[SYSTEM] Connect to IKEA-Clock-Setup"
    );


    Serial0.println("[SYSTEM] Type SHOW CODES in USB Serial Monitor; keep codes private.");


    Serial0.println(
      "[SYSTEM] Open http://192.168.4.1"
    );

  } else {

    Serial0.println(
      "[SYSTEM] http://ikea-clock.local"
    );


    Serial0.println(
      "[SYSTEM] Preview:"
    );


    Serial0.println(
      "[SYSTEM] http://ikea-clock.local/preview"
    );


    Serial0.println(
      "[SYSTEM] Display test:"
    );


    Serial0.println(
      "[SYSTEM] http://ikea-clock.local/test"
    );


    Serial0.println(
      "[SYSTEM] Firmware update:"
    );


    Serial0.println(
      "[SYSTEM] http://ikea-clock.local/update"
    );


    Serial0.print(
      "[SYSTEM] Fallback IP: http://"
    );


    Serial0.println(
      WiFi.localIP()
    );
  }
}


// ============================================================
// LOOP
// ============================================================

void loop() {
  serviceUsbCommands();

  // Always keep handling the web server.
  // This is how incoming OTA data is received.

  server.handleClient();


  // During firmware upload we deliberately do nothing else.
  //
  // In particular, we stop sending the ~23 Hz VK1640 refresh
  // traffic so OTA gets as much CPU / Wi-Fi time as possible.

  if (
    firmwareUpdateInProgress
  ) {

    delay(1);

    return;
  }


  if (staticDiagActive) { refreshDisplay(); return; }

  static unsigned long lastV13Render=0;
  static time_t lastV13ClockEpoch=0;
  static unsigned long lastMockSensor=millis();
  if (millis()-lastMockSensor>=60000UL) { setMockSensorData(); lastMockSensor=millis(); }
  checkDiagnosticHoldTimeout();
  if (!v13DiagnosticsHeld && rawDiagTarget == 0) {
    const time_t epoch=time(nullptr);
    const bool clockTick=v13Runtime.screen==SCREEN_CLOCK && !v14DisplayOff &&
      clockSecondChanged(epoch,lastV13ClockEpoch);
    if (clockTick || millis()-lastV13Render>=1000UL) {
      lastV13ClockEpoch=epoch;
      renderV13Screen(); lastV13Render=millis();
    }
  }
  // Refresh daytime animation at 10 Hz and calm night animation at 5 Hz.
  // Keep bus selection at 1 Hz.
  if (!v13DiagnosticsHeld && rawDiagTarget == 0 &&
      v13Runtime.screen == SCREEN_ANIMATION && !v14DisplayOff &&
      millis()-v14LastPatternFrameMs>=animationFrameIntervalMs()) {
    renderV14AnimationFrame();
  }

  updatePreview();


  updateMapperBlink();


  refreshDisplay();


  printCurrentTime();


  checkWiFi();
}
