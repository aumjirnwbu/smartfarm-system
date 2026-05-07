#include <WiFi.h>
#include <PubSubClient.h>

// WiFi
const char* ssid = "Wokwi-GUEST";

// MQTT
const char* mqtt_server = "broker.hivemq.com";

// Topics
#define TOPIC_SOIL   "smartfarm/plant1/soil"
#define TOPIC_CMD    "smartfarm/plant1/cmd"
#define TOPIC_STATUS "smartfarm/plant1/status"
#define TOPIC_SIM "smartfarm/plant1/sim"
#define TOPIC_CONFIG "smartfarm/plant1/config"

// Pins
#define SOIL_PIN   34
#define RELAY_PIN  25
#define LED_DRY    26
#define LED_WET    27
#define LED_PUMP   33
#define BTN_PIN    14

int thresholdHigh = 70;
int threshold = 40;
float fakeMoisture = 50.0;
int realMoisture = 0;
float drainRate = 0.2;   // % ต่อ tick
int boost = 20;          // % ที่เพิ่มตอนรด
int duration = 3;        // วินาที

WiFiClient espClient;
PubSubClient client(espClient);

// STATE
bool simMode = false;
bool forceWater = false;
bool pumpStatus = false;
bool useManual = false;   // รับค่าจากเว็บ slider


// ─────────────────────────────
void setPump(bool on) {
  pumpStatus = on;
  digitalWrite(RELAY_PIN, on ? LOW : HIGH);
  digitalWrite(LED_PUMP, on ? HIGH : LOW);

  client.publish(TOPIC_STATUS, on ? "PUMP_ON" : "PUMP_OFF");
}

// ─────────────────────────────
void updateLED(int moisture) {
  if (moisture < threshold) {
    digitalWrite(LED_DRY, HIGH);
    digitalWrite(LED_WET, LOW);
  } else {
    digitalWrite(LED_DRY, LOW);
    digitalWrite(LED_WET, HIGH);
  }
}

// ─────────────────────────────
void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }

  String t = String(topic);

  Serial.println("📩 [" + t + "] " + msg);

  if (t == TOPIC_CONFIG) {
    Serial.println("⚙️ Config: " + msg);

    // 🔹 LOW
    int iLow = msg.indexOf("\"low\":");
    if (iLow != -1) {
      int val = msg.substring(iLow + 6).toInt();
      if (val >= 0 && val <= 100) {
        threshold = val;
      }
    }

    // 🔹 DURATION
    int iDur = msg.indexOf("\"dur\":");
    if (iDur != -1) {
      int val = msg.substring(iDur + 6).toInt();
      if (val > 0 && val <= 30) {
        duration = val;
      }
    }

    // 🔹 DRAIN
    int iDrain = msg.indexOf("\"drain\":");
    if (iDrain != -1) {
      float val = msg.substring(iDrain + 8).toFloat();
      if (val >= 0 && val <= 5) {
        drainRate = val;
      }
    }

    // 🔹 HIGH
    int iHigh = msg.indexOf("\"high\":");
    if (iHigh != -1) {
      int val = msg.substring(iHigh + 7).toInt();

      if (val >= 0 && val <= 100) {
        thresholdHigh = val;
      }
    }

    // 🔹 BOOST
    int iBoost = msg.indexOf("\"boost\":");
    if (iBoost != -1) {
      int val = msg.substring(iBoost + 8).toInt();
      if (val >= 0 && val <= 100) {
        boost = val;
      }
    }

    // 🔹 MODE (manual / auto)
    int iManual = msg.indexOf("\"manual\":");
    if (iManual != -1) {
      int val = msg.substring(iManual + 9).toInt();
      useManual = (val == 1);
    }

    Serial.println("⚙️ threshold = " + String(threshold));
    Serial.println("⚙️ duration  = " + String(duration));
    Serial.println("⚙️ drain     = " + String(drainRate));
    Serial.println("⚙️ boost     = " + String(boost));
    Serial.println("⚙️ high      = " + String(thresholdHigh));
  }

  // 🔹 คำสั่งรดน้ำ
  if (t == TOPIC_CMD) {
    if (msg == "ON") {
      forceWater = true;
    }
  }

  // 🔹 รับค่าจากเว็บ (Simulator)
  static unsigned long lastUpdate = 0;

  if (t == TOPIC_SIM) {

    if (millis() - lastUpdate > 100) {
      lastUpdate = millis();

      if (msg == "DRY") {
          simMode = true;
          fakeMoisture = 10;
          Serial.println("🔄 DRY -> Moisture set to 10%");
      }
      else if (msg == "WET") {
          simMode = true;
          fakeMoisture = 90;
          Serial.println("🔄 WET -> Moisture set to 90%");
      }
      else if (msg == "RESET") {
          simMode = true;
          fakeMoisture = 50;
          Serial.println("🔄 RESET -> Moisture set to 50%");
      }
      else if (msg == "MANUAL") {
        if (!simMode) {
        fakeMoisture = realMoisture;  // sync เฉพาะครั้งแรกที่เข้า simMode
        }
        simMode = true;
      } 
      else {
          simMode = true;
          int val = msg.toInt();
          if (val >= 0 && val <= 100) {
              fakeMoisture = val;
          }
      }
      Serial.println("🌱 Moisture set to: " + String(fakeMoisture));
    }
  }
}

// ─────────────────────────────
void reconnect() {
  while (!client.connected()) {
    Serial.print("Connecting MQTT...");
    if (client.connect("wokwi-plant1")) {
      Serial.println("connected");

      client.subscribe(TOPIC_CONFIG);
      client.subscribe(TOPIC_CMD);
      client.subscribe(TOPIC_SIM); 
      
    } else {
      Serial.println("retry...");
      delay(1000);
    }
  }
}

// ─────────────────────────────
void setup() {
  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_DRY, OUTPUT);
  pinMode(LED_WET, OUTPUT);
  pinMode(LED_PUMP, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);

  setPump(false);

  WiFi.begin(ssid);
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected!");

  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

// ─────────────────────────────
int doWatering() {

  Serial.println("💧 WATERING...");
  setPump(true);

  unsigned long start = millis();

  while (millis() - start < duration * 1000) {
    client.loop();
    delay(50);
  }

  // ===== MANUAL MODE =====
  if (simMode) {

    fakeMoisture += boost;

    if (fakeMoisture > 100)
      fakeMoisture = 100;
  }

  setPump(false);
  forceWater = false;

  int currentMoisture;

  // ใช้ค่าตาม mode
  if (simMode) {
    currentMoisture = (int)fakeMoisture;
  } else {
    currentMoisture = realMoisture;
  }

  String payload =
    "{ \"moisture\": " + String(currentMoisture) +
    ", \"pump\": false }";

  client.publish(TOPIC_SOIL, payload.c_str());

  Serial.println(payload);

  return currentMoisture;
}

// ─────────────────────────────
void loop() {

  if (!client.connected())
    reconnect();

  client.loop();

  static unsigned long lastRead = 0;

  // ⏱ update ทุก 500ms
  if (millis() - lastRead > 1000) {

    lastRead = millis();

    int raw = analogRead(SOIL_PIN);
    realMoisture = map(raw, 4095, 0, 0, 100);


    client.loop();

    // ===============================
    // READ MOISTURE
    // ===============================

    int moisture;  
    

    if (simMode) {

      if (!pumpStatus) {
        fakeMoisture -= drainRate;
        if (fakeMoisture < 0) fakeMoisture = 0;
      }

      moisture = (int)fakeMoisture;

    } else {

      moisture = realMoisture;
    }

    Serial.print(" | Moisture: ");
    Serial.println(moisture);

    // ===============================
    // BUTTON
    // ===============================

    if (digitalRead(BTN_PIN) == LOW) {
      forceWater = true;
    }

    // ===============================
    // AUTO WATERING
    // ===============================

    if (!pumpStatus) {

      if (moisture <= threshold || forceWater) {

        moisture = doWatering();

        while (true) {

          // อ่านค่าใหม่ทุกครั้ง (สำคัญมาก)
          int raw = analogRead(SOIL_PIN);
          realMoisture = map(raw, 4095, 0, 0, 100);

          moisture = simMode ? (int)fakeMoisture : realMoisture;

          if (moisture >= thresholdHigh) {
            Serial.println("🛑 Reached HIGH threshold");
            break;
          }

          Serial.println("🔁 Water again...");
          delay(300);

          moisture = doWatering();
        }

        Serial.println("🛑 Reached HIGH threshold");
      }
    }

    // ===============================
    // LED
    // ===============================

    updateLED(moisture);

    // ===============================
    // MQTT JSON
    // ===============================

    String payload =
      "{ \"moisture\": " + String(moisture) +
      ", \"pump\": " + String(pumpStatus ? "true" : "false") +
      " }";

    client.publish(TOPIC_SOIL, payload.c_str());

    Serial.println(payload);
  }
}