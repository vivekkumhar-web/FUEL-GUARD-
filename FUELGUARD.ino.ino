
#define BLYNK_TEMPLATE_ID "xxxxxxxxxxxxx"
#define BLYNK_TEMPLATE_NAME "fuel guard"
#define BLYNK_AUTH_TOKEN "xxxxxxxxxxxxxxxx"

#define BLYNK_PRINT Serial

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ---------------- LCD ----------------

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ---------------- WiFi ----------------

char ssid[] = "YOUR_WIFI_NAME";
char pass[] = "YOUR_WIFI_PASSWORD";

// ---------------- Fuel Settings ----------------

// Petrol price in rupees per litre
const float FUEL_PRICE = 112.21;

// Flow sensor calibration
// Starting value based on your earlier 200 ml test
const float calibrationFactor = 295.0;

// ---------------- Pins ----------------

#define FLOW_SENSOR_PIN D5

// ---------------- Variables ----------------

volatile unsigned long pulseCount = 0;

float totalLitres = 0.0;
float totalCost = 0.0;
float flowRate = 0.0;

unsigned long lastUpdate = 0;
unsigned long lastWiFiAttempt = 0;
unsigned long lastBlynkAttempt = 0;

// ---------------- Sensor Interrupt ----------------

ICACHE_RAM_ATTR void pulseCounter() {
  pulseCount++;
}

// ---------------- Setup ----------------

void setup() {

  Serial.begin(115200);

  // Flow sensor
  pinMode(FLOW_SENSOR_PIN, INPUT_PULLUP);

  attachInterrupt(
    digitalPinToInterrupt(FLOW_SENSOR_PIN),
    pulseCounter,
    FALLING
  );

  // LCD
  Wire.begin(D2, D1);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("FUEL GUARD");

  lcd.setCursor(0, 1);
  lcd.print("Starting...");

  delay(1500);

  lcd.clear();

  // WiFi setup
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, pass);
  WiFi.setAutoReconnect(true);

  // Blynk setup
  Blynk.config(BLYNK_AUTH_TOKEN);

  Serial.println();
  Serial.println("FUEL GUARD STARTED");
  Serial.println("LCD and flow sensor ready");
}

// ---------------- Main Loop ----------------

void loop() {

  unsigned long currentTime = millis();

  // WiFi reconnect attempt every 10 seconds
  if (WiFi.status() != WL_CONNECTED &&
      currentTime - lastWiFiAttempt >= 10000) {

    lastWiFiAttempt = currentTime;

    WiFi.begin(ssid, pass);
  }

  // Blynk reconnect attempt every 5 seconds
  if (WiFi.status() == WL_CONNECTED &&
      !Blynk.connected() &&
      currentTime - lastBlynkAttempt >= 5000) {

    lastBlynkAttempt = currentTime;

    Blynk.connect(100);
  }

  // Keep Blynk connection active
  if (Blynk.connected()) {
    Blynk.run();
  }

  // Update fuel measurement every second
  if (currentTime - lastUpdate >= 1000) {

    lastUpdate = currentTime;

    // Read pulse count safely
    noInterrupts();
    unsigned long pulses = pulseCount;
    pulseCount = 0;
    interrupts();

    // Calculate flow rate in litres per minute
    flowRate = (pulses * 60.0) / calibrationFactor;

    // Calculate fuel quantity
    float litresThisSecond =
      (float)pulses / calibrationFactor;

    totalLitres += litresThisSecond;

    // Calculate cost
    totalCost = totalLitres * FUEL_PRICE;

    // ---------------- LCD Display ----------------

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("Fuel: ");
    lcd.print(totalLitres, 3);
    lcd.print(" L");

    lcd.setCursor(0, 1);
    lcd.print("Rs: ");
    lcd.print(totalCost, 2);

    // ---------------- Blynk Update ----------------

    if (Blynk.connected()) {

      Blynk.virtualWrite(V0, totalLitres);
      Blynk.virtualWrite(V1, totalCost);
    }

    // ---------------- Serial Monitor ----------------

    Serial.print("Fuel Quantity: ");
    Serial.print(totalLitres, 3);
    Serial.println(" L");

    Serial.print("Fuel Cost: Rs ");
    Serial.println(totalCost, 2);

    Serial.print("Flow Rate: ");
    Serial.print(flowRate, 3);
    Serial.println(" L/min");

    Serial.print("WiFi: ");

    if (WiFi.status() == WL_CONNECTED) {
      Serial.println("Connected");
    } else {
      Serial.println("Disconnected");
    }

    Serial.println("----------------------");
  }
}
