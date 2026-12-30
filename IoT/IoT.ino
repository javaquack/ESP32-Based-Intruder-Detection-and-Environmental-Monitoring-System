
#define BLYNK_TEMPLATE_ID "TMPL3qyCcMYmn"
#define BLYNK_TEMPLATE_NAME "IoT project"
#define BLYNK_AUTH_TOKEN "1tNd40spDqT4F4z0FpLcLerIm0BzbQOO"

#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// WiFi credentials
char ssid[] = "Marvel";
char pass[] = "potato@000";

// LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Ultrasonic sensor
const int trigPin = 5;
const int echoPin = 18;
const int threshold = 50;

// DHT11
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// Buzzer
const int buzzerPin = 25;

// Sensor variables
long duration;
float distance = -1;
float temperature = NAN;
float humidity = NAN;

bool intruderDetected = false;
bool lastIntruderState = false;
bool showDHT = false;

// Timing variables
unsigned long lastUltrasonic = 0;
unsigned long lastDHT = 0;
unsigned long lastLCD = 0;
unsigned long lastBlynk = 0;

void setup() {

  Serial.begin(115200);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);

  dht.begin();

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Intruder System");
  lcd.setCursor(0, 1);
  lcd.print("Connecting...");

  // Connect to Blynk and WiFi
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("System Ready");
}

void loop() {

  Blynk.run();

  unsigned long now = millis();

  // 1. Ultrasonic measurement every 100 ms
  if (now - lastUltrasonic >= 100) {

    lastUltrasonic = now;

    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);

    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);

    digitalWrite(trigPin, LOW);

    duration = pulseIn(echoPin, HIGH, 10000);

    if (duration == 0) {
      distance = -1;
    } else {
      distance = duration * 0.0343 / 2;
    }

    intruderDetected =
      (distance > 0 && distance < threshold);

    // Immediate buzzer control
    digitalWrite(buzzerPin,
                 intruderDetected ? HIGH : LOW);

    // Send notification only when intruder is first detected
    if (intruderDetected && !lastIntruderState) {
      Blynk.logEvent("intruder_detected",
                     "Intruder detected within 50 cm!");
    }

    lastIntruderState = intruderDetected;
  }

  // 2. DHT11 reading every 2 seconds
  if (now - lastDHT >= 2000) {

    lastDHT = now;

    temperature = dht.readTemperature();
    humidity = dht.readHumidity();
  }

  // 3. LCD update every 2 seconds
  if (now - lastLCD >= 2000) {

    lastLCD = now;

    lcd.clear();

    if (!showDHT) {

      if (intruderDetected) {

        lcd.setCursor(0, 0);
        lcd.print("INTRUDER");

        lcd.setCursor(0, 1);
        lcd.print("DETECTED!");

      } else {

        lcd.setCursor(0, 0);
        lcd.print("Status: SAFE");

        lcd.setCursor(0, 1);

        if (distance > 0) {
          lcd.print("Distance:");
          lcd.print(distance, 1);
          lcd.print("cm");
        } else {
          lcd.print("No object found");
        }
      }

    } else {

      if (!isnan(temperature) && !isnan(humidity)) {

        lcd.setCursor(0, 0);
        lcd.print("Temp: ");
        lcd.print(temperature, 1);
        lcd.print(" C");

        lcd.setCursor(0, 1);
        lcd.print("Humidity: ");
        lcd.print(humidity, 0);
        lcd.print("%");

      } else {

        lcd.setCursor(0, 0);
        lcd.print("DHT11 Error");
      }
    }

    showDHT = !showDHT;
  }

  // 4. Send sensor values to Blynk every second
  if (now - lastBlynk >= 1000) {

    lastBlynk = now;

    Blynk.virtualWrite(V0, distance);
    Blynk.virtualWrite(V3, intruderDetected ? 1 : 0);

    if (!isnan(temperature)) {
      Blynk.virtualWrite(V1, temperature);
    }

    if (!isnan(humidity)) {
      Blynk.virtualWrite(V2, humidity);
    }

    // Serial Monitor
    Serial.print("Distance: ");
    Serial.print(distance);

    Serial.print(" cm | Temperature: ");
    Serial.print(temperature);

    Serial.print(" C | Humidity: ");
    Serial.print(humidity);

    Serial.print("% | Status: ");
    Serial.println(intruderDetected ? "INTRUDER" : "SAFE");
  }
}
