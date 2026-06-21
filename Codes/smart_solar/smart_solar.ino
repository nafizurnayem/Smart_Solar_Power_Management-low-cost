#include <Wire.h>
#include <Adafruit_INA219.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <WiFiManager.h>
#include <EEPROM.h>
#include <WiFi.h>
#include <WiFiClient.h>

// Hardware Definitions
#define I2C_ADDRESS_1 0x41
#define I2C_ADDRESS_2 0x40

#define TRIGGER_PIN 0
#define SDA_SENSOR 17
#define SCL_SENSOR 16
#define TFT_CS   5
#define TFT_DC   2
#define TFT_RST  4
#define BC547_1 25
#define BC547_2 32
#define BC547_3 27

// LED Definitions
#define GREEN_LED 12
#define YELLOW_LED 13
#define RED_LED 33
#define BUILTIN_LED 2  // Most common for ESP32 boards

// EEPROM Structure
struct Settings {
  float consumerPrice;
  float prosumerPrice;
  char prosumerPass[20];
  uint8_t initialized;
};

// Global Variables
Adafruit_INA219 ina219_1(I2C_ADDRESS_1);
Adafruit_INA219 ina219_2(I2C_ADDRESS_2);
TFT_eSPI display = TFT_eSPI();
WebServer server(80);
WiFiManager wm;
Settings settings;
float total_kWh1 = 0.0;
float total_kWh2 = 0.0;
unsigned long lastUnitUpdate = 0;
const unsigned long updateInterval = 10000;
String currentUser = "";

// HTML Templates (updated units to A and W)
const char login_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML><html>
<head><title>Solar Management System</title>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
 body { font-family: Arial; text-align: center; margin-top: 50px; }
 .login-box { display: inline-block; padding: 20px; border: 1px solid #ccc; border-radius: 5px; }
 button { margin: 10px; padding: 15px 30px; font-size: 16px; }
</style></head>
<body>
 <div class="login-box">
  <h2>Select User Type</h2>
  <form action="/selectUser">
   <button type="submit" name="type" value="prosumer">Prosumer</button>
   <button type="submit" name="type" value="consumer">Consumer</button>
  </form>
 </div>
</body></html>
)rawliteral";

const char prosumer_login_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML><html>
<head><title>Prosumer Login</title>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
 body { font-family: Arial; text-align: center; margin-top: 50px; }
 .login-box { display: inline-block; padding: 20px; border: 1px solid #ccc; border-radius: 5px; }
 input { margin: 10px; padding: 8px; width: 200px; }
 .error { color: red; margin-top: 10px; }
</style></head>
<body>
 <div class="login-box">
  <h2>Prosumer Login</h2>
  Enter the password
  <form action="/login" method="post">
   <input type="hidden" name="type" value="prosumer">
   <input type="password" name="password" placeholder="Enter Password" required><br>
   <button type="submit">Login</button>
  </form>
 </div>
</body></html>
)rawliteral";

const char prosumer_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML>
<html>
<head>
  <title>Solar Management System</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta http-equiv="refresh" content="5">
  <style>
    body { font-family: Arial; background-color: #f0f0f0; margin: 0; padding: 20px; }
    .card { background: white; padding: 20px; margin-bottom: 20px; border-radius: 10px; box-shadow: 0 2px 5px rgba(0,0,0,0.1); }
    h2 { color: #2c3e50; border-bottom: 2px solid #3498db; padding-bottom: 10px; }
    .data-row { display: flex; justify-content: space-between; margin: 10px 0; }
    .data-label { font-weight: bold; color: #34495e; }
    .data-value { color: #2ecc71; }
    input[type="number"] { width: 100px; padding: 5px; margin: 5px; }
    button { background: #3498db; color: white; border: none; padding: 10px 20px; border-radius: 5px; cursor: pointer; }
    .status-message { padding: 15px; margin: 20px; border-radius: 5px; display: none; }
    .success { background: #dff0d8; color: #3c763d; }
    .error { background: #f2dede; color: #a94442; }
  </style>
  <script>
    function checkStatus() {
      const statusElem = document.getElementById('statusMessage');
      const urlParams = new URLSearchParams(window.location.search);
      if (!sessionStorage.getItem('statusShown')) {
        if (urlParams.has('success')) {
          statusElem.innerHTML = 'Prices updated successfully!';
          statusElem.className = 'status-message success';
          statusElem.style.display = 'block';
          setTimeout(() => { statusElem.style.display = 'none'; }, 5000);
          sessionStorage.setItem('statusShown', 'true');
        }
        if (urlParams.has('error')) {
          statusElem.innerHTML = 'Error updating prices!';
          statusElem.className = 'status-message error';
          statusElem.style.display = 'block';
          setTimeout(() => { statusElem.style.display = 'none'; }, 5000);
          sessionStorage.setItem('statusShown', 'true');
        }
      }
    }
  </script>
</head>
<body onload="checkStatus()">
  <div id="status-message" class="status-message"></div>

  <div class="card">
    <h2>Real-time Measurements</h2>
    <div class="data-row">
      <span class="data-label">Prosumer Details:</span>
    </div>
    <div class="data-row">
      <span class="data-label">Power1 Voltage:</span>
      <span class="data-value">%VOLTAGE1% V</span>
    </div>
    <div class="data-row">
      <span class="data-label">Power1 Current:</span>
      <span class="data-value">%CURRENT1% A</span>
    </div>
    <div class="data-row">
      <span class="data-label">Power1 Consumption:</span>
      <span class="data-value">%POWER1% W</span>
    </div>
    <div class="data-row">
      <span class="data-label">Consumer Details:</span>
    </div>
    <div class="data-row">
      <span class="data-label">Power2 Voltage:</span>
      <span class="data-value">%VOLTAGE2% V</span>
    </div>
    <div class="data-row">
      <span class="data-label">Power2 Current:</span>
      <span class="data-value">%CURRENT2% A</span>
    </div>
    <div class="data-row">
      <span class="data-label">Power2 Consumption:</span>
      <span class="data-value">%POWER2% W</span>
    </div>
  </div>

  <div class="card">
    <h2>Billing Configuration</h2>
    <form action="/updatePrices">
      Consumer Price/kWh: <input type="number" step="0.01" name="consumer" value="%CONSUMERPRICE%"><br>
      Prosumer Price/kWh: <input type="number" step="0.01" name="prosumer" value="%PROSUMERPRICE%"><br>
      <button type="submit">Update Prices</button>
    </form>
  </div>

  <div class="card">
    <h2>Energy Consumption</h2>
    <div class="data-row">
      <span class="data-label">Prosumer Details:</span>
    </div>
    <div class="data-row">
      <span class="data-label">Total Units (P1):</span>
      <span class="data-value">%TOTAL1% kWh</span>
    </div>
    <div class="data-row">
      <span class="data-label">Total Cost (P1):</span>
      <span class="data-value">%COST1% tk</span>
    </div>
    <div class="data-row">
      <span class="data-label">Consumer Details:</span>
    </div>
    <div class="data-row">
      <span class="data-label">Total Units (P2):</span>
      <span class="data-value">%TOTAL2% kWh</span>
    </div>
    <div class="data-row">
      <span class="data-label">Total Cost (P2):</span>
      <span class="data-value">%COST2% tk</span>
    </div>
  </div>
</body>
</html>
)rawliteral";

const char consumer_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML><html>
<head><title>Consumer Dashboard</title>
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta http-equiv="refresh" content="5">
<style>
 body { font-family: Arial; background-color: #f0f0f0; margin: 0; padding: 20px; }
 .card { background: white; padding: 20px; margin-bottom: 20px; border-radius: 10px; box-shadow: 0 2px 5px rgba(0,0,0,0.1); }
 h2 { color: #2c3e50; border-bottom: 2px solid #3498db; padding-bottom: 10px; }
 .data-row { display: flex; justify-content: space-between; margin: 10px 0; }
 .data-label { font-weight: bold; color: #34495e; }
 .data-value { color: #2ecc71; }
</style></head>
<body>
 <div class="card">
  <h2>Consumer Information</h2>
  <div class="data-row">
   <span class="data-label">Voltage:</span>
   <span class="data-value">%VOLTAGE2% V</span>
  </div>
  <div class="data-row">
   <span class="data-label">Current:</span>
   <span class="data-value">%CURRENT2% A</span>
  </div>
  <div class="data-row">
   <span class="data-label">Power Consumption:</span>
   <span class="data-value">%POWER2% W</span>
  </div>
  <div class="data-row">
   <span class="data-label">Energy Used:</span>
   <span class="data-value">%TOTAL2% kWh</span>
  </div>
  <div class="data-row">
   <span class="data-label">Current Cost:</span>
   <span class="data-value">%COST2% tk</span>
  </div>
 </div>
</body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.println("System Starting...");

  // Initialize I2C for INA219 sensors
  Wire.begin(SDA_SENSOR, SCL_SENSOR);
  delay(100);

// Initialize TFT display
  display.init();
  display.setRotation(1);  // Adjust rotation as needed (0-3)
  display.fillScreen(TFT_BLACK);
  display.setTextColor(TFT_WHITE, TFT_BLACK);
  display.setTextSize(2);

  // Draw static labels for Power1 (Prosumer)
  display.setCursor(10, 10);   display.print("------ Prosumer ------");
  display.setCursor(10, 35);   display.print("Voltage:");
  display.setCursor(10, 60);   display.print("Current:");
  display.setCursor(10, 85);   display.print("Power  :");

  // Draw static labels for Power2 (Consumer)
  display.setCursor(10, 120);  display.print("------ Consumer ------");
  display.setCursor(10, 145);  display.print("Voltage:");
  display.setCursor(10, 170);  display.print("Current:");
  display.setCursor(10, 195);  display.print("Power  :");

  // Unit display labels (smaller text size)
  display.setTextSize(2);
  display.setCursor(260, 60);  display.print("Unit:");
  display.setCursor(260, 170); display.print("Unit:");
  display.setTextSize(2);

  // ACES logo - now with more space on the larger display
  display.setTextColor(TFT_ORANGE);
  display.setTextSize(2);
  display.setCursor(220, 290); 
  display.print("ACES");
  

  initializeSettings();
  setupWiFi();
  setupWebServer();
  initializeSensors();
}
void updateValue(int x, int y, float newValue, const char* unit) {
  // Clear a larger area on the bigger display
  display.fillRect(x, y, 120, 25, TFT_BLACK);
  display.setCursor(x, y);
  display.setTextColor(TFT_GREEN);
  
  if (strcmp(unit, "A") == 0) {
    display.print(newValue / 1000.0, 2);
  } else if (strcmp(unit, "W") == 0) {
    display.print(newValue / 1000.0, 2);
  } else {
    display.print(newValue, 2);
  }
  
  display.print(" ");
  display.print(unit);
}

void loop() {
  server.handleClient();
  updateSensorData();
  
  display.setTextSize(2);
  float busVoltage1 = ina219_1.getBusVoltage_V();
  float current1 = ina219_1.getCurrent_mA();
  float power1 = ina219_1.getPower_mW();


  float busVoltage2 = ina219_2.getBusVoltage_V();
  float current2 = ina219_2.getCurrent_mA();
  float power2 = ina219_2.getPower_mW();


  // Update display readings with proper units
  display.setTextSize(2);
  updateValue(120, 35, busVoltage1, "V");
  display.setTextSize(2);
  updateValue(120, 60, current1, "A");
  display.setTextSize(2);
  updateValue(120, 85, power1, "W");
  display.setTextSize(2);
  updateValue(120, 145, busVoltage2, "V");
  display.setTextSize(2);
  updateValue(120, 170, current2, "A");
  display.setTextSize(2);
  updateValue(120, 195, power2, "W");

  // Update LED states based on current (200mA = 0.2A threshold)
  digitalWrite(YELLOW_LED, (current1 > 200.0) ? HIGH : LOW);
  digitalWrite(RED_LED, (current2 > 200.0) ? HIGH : LOW);

  checkButton();
  delay(100);
}

void initializeSettings() {
  EEPROM.begin(sizeof(Settings));
  EEPROM.get(0, settings);

  if (settings.initialized != 1) {
    settings.consumerPrice = 0.15;
    settings.prosumerPrice = 0.10;
    strlcpy(settings.prosumerPass, "solar123", sizeof(settings.prosumerPass));
    settings.initialized = 1;
    EEPROM.put(0, settings);
    EEPROM.commit();
  }
}

void setupWiFi() {
  pinMode(TRIGGER_PIN, INPUT_PULLUP);
  pinMode(BUILTIN_LED, OUTPUT);
  digitalWrite(BUILTIN_LED, LOW);
  
  if (digitalRead(TRIGGER_PIN) == LOW) {
    digitalWrite(BUILTIN_LED, HIGH);
    wm.resetSettings();
    delay(2000);
    ESP.restart();
  }
  
  WiFi.onEvent([](WiFiEvent_t event, WiFiEventInfo_t info) {
    switch(event) {
      case ARDUINO_EVENT_WIFI_STA_CONNECTED:
        digitalWrite(BUILTIN_LED, HIGH);
        break;
      case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
        digitalWrite(BUILTIN_LED, LOW);
        break;
      default: break;
    }
  });
  
  wm.setConfigPortalTimeout(180);
  if (!wm.autoConnect("SolarManagerAP")) {
    delay(1000);
    ESP.restart();
  }

  // Add IP display after successful connection
  Serial.println("\nConnected to WiFi!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  // Display IP on screen
  display.setTextColor(TFT_CYAN, TFT_BLACK);
  display.setTextSize(2);
  display.setCursor(10, 220);  // Adjust position based on your screen layout
  display.print("\nWeb Interface: ");
  display.print(WiFi.localIP());
}

void setupWebServer() {
  server.on("/", []() { server.send_P(200, "text/html", login_html); });
  server.on("/selectUser", handleUserSelection);
  server.on("/login", HTTP_POST, handleLogin);
  server.on("/prosumer", handleProsumer);
  server.on("/consumer", handleConsumer);
  server.on("/updatePrices", handlePriceUpdate);
  server.begin();
}

void handleUserSelection() {
  if (server.hasArg("type")) {
    String userType = server.arg("type");
    if (userType == "prosumer") {
      server.send_P(200, "text/html", prosumer_login_html);
    } else {
      currentUser = "consumer";
      server.sendHeader("Location", "/consumer");
      server.send(303);
    }
  }
}

void handleLogin() {
  if (server.hasArg("type") && server.hasArg("password")) {
    String inputPassword = server.arg("password");
    inputPassword.trim();
    
    if (strcmp(inputPassword.c_str(), settings.prosumerPass) == 0) {
      currentUser = "prosumer";
      server.sendHeader("Location", "/prosumer");
      server.send(303);
    } else {
      String errorMessage = "Wrong password. Please try again.";
      String loginPage = FPSTR(prosumer_login_html);
      loginPage.replace("Enter the password", errorMessage);
      server.send(200, "text/html", loginPage);
    }
  }
}

void handleProsumer() {
  if (currentUser != "prosumer") {
    server.sendHeader("Location", "/");
    server.send(303);
    return;
  }
  
  String html = FPSTR(prosumer_html);
  replacePlaceholders(html);
  server.send(200, "text/html", html);
}

void handleConsumer() {
  String html = FPSTR(consumer_html);
  replacePlaceholders(html);
  server.send(200, "text/html", html);
}

void handlePriceUpdate() {
  if (server.hasArg("consumer") && server.hasArg("prosumer")) {
    settings.consumerPrice = server.arg("consumer").toFloat();
    settings.prosumerPrice = server.arg("prosumer").toFloat();
    
    EEPROM.put(0, settings);
    if (EEPROM.commit()) {
      server.sendHeader("Location", "/prosumer?success=1");
    } else {
      server.sendHeader("Location", "/prosumer?error=1");
    }
    server.send(303);
  } else {
    server.send(400, "text/plain", "Missing parameters");
  }
}

void replacePlaceholders(String &html) {
  html.replace("%VOLTAGE1%", String(ina219_1.getBusVoltage_V(), 2));
  html.replace("%CURRENT1%", String(ina219_1.getCurrent_mA() / 1000.0, 2));
  html.replace("%POWER1%", String(ina219_1.getPower_mW() / 1000.0, 2));
  html.replace("%VOLTAGE2%", String(ina219_2.getBusVoltage_V(), 2));
  html.replace("%CURRENT2%", String(ina219_2.getCurrent_mA() / 1000.0, 2));
  html.replace("%POWER2%", String(ina219_2.getPower_mW() / 1000.0, 2));
  html.replace("%CONSUMERPRICE%", String(settings.consumerPrice, 2));
  html.replace("%PROSUMERPRICE%", String(settings.prosumerPrice, 2));
  html.replace("%TOTAL1%", String(total_kWh1, 4));
  html.replace("%TOTAL2%", String(total_kWh2, 4));
  html.replace("%COST1%", String(total_kWh1 * settings.consumerPrice, 2));
  html.replace("%COST2%", String(total_kWh2 * settings.prosumerPrice, 2));
}

void initializeSensors() {
  if (!ina219_1.begin() || !ina219_2.begin()) {
    display.setTextColor(TFT_RED);
    display.setCursor(10, 10);
    display.print("Sensor Error!");
    while (1);
  }
  
  // Initialize transistors and LEDs
  pinMode(BC547_1, OUTPUT); digitalWrite(BC547_1, HIGH);
  pinMode(BC547_2, OUTPUT); digitalWrite(BC547_2, HIGH);
  pinMode(BC547_3, OUTPUT); digitalWrite(BC547_3, HIGH);
  
  pinMode(GREEN_LED, OUTPUT); digitalWrite(GREEN_LED, HIGH);
  pinMode(YELLOW_LED, OUTPUT); digitalWrite(YELLOW_LED, LOW);
  pinMode(RED_LED, OUTPUT); digitalWrite(RED_LED, LOW);
  pinMode(BUILTIN_LED, OUTPUT); digitalWrite(BUILTIN_LED, LOW);
}

void updateUnitsDisplay() {
  display.setTextColor(TFT_BLACK);
  display.fillRect(260, 85, 70, 10, TFT_BLACK);
  display.fillRect(260, 195, 70, 10, TFT_BLACK);

  display.setTextColor(TFT_YELLOW);
  display.setTextSize(2);
  display.setCursor(260, 85); display.print(total_kWh1, 4);
  display.print(" ");
  display.print("kWh");
  display.setCursor(260, 195); display.print(total_kWh2, 4);
  display.print(" ");
  display.print("kWh");
}


void updateSensorData() {
  if (millis() - lastUnitUpdate >= updateInterval) {
    float hours = updateInterval / 3600000.0;
    total_kWh1 += (ina219_1.getPower_mW() / 1000000.0) * hours;
    total_kWh2 += (ina219_2.getPower_mW() / 1000000.0) * hours;
    lastUnitUpdate = millis();
    updateUnitsDisplay();
  }
}

void checkButton() {
  if (digitalRead(TRIGGER_PIN) == LOW) {
    delay(50);
    if (digitalRead(TRIGGER_PIN) == LOW) {
      wm.resetSettings();
      delay(2000);
      ESP.restart();
    }
  }
}