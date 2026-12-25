#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>


#define TRIG_ENTRY 5
#define ECHO_ENTRY 18
#define TRIG_EXIT  19
#define ECHO_EXIT  23
#define SERVO_PIN  13
#define GREEN_LED  25
#define RED_LED    26


const char* ssid     = "VOTRE_WIFI";
const char* password = "VOTRE_MOT_DE_PASSE";

const int totalSlots  = 4;
const float DETECT_CM = 10.0;
const int ANGLE_OPEN   = 0;
const int ANGLE_CLOSED = 90;
const unsigned long CLOSE_DELAY = 2000;


Servo barrierServo;
WebServer server(80);

int availableSlots = totalSlots;
bool gateOpen = false;
unsigned long lastSeen = 0;

struct Sensor {
  int trig, echo;
  bool present;
  int count;
};

Sensor entrySensor = {TRIG_ENTRY, ECHO_ENTRY, false, 0};
Sensor exitSensor  = {TRIG_EXIT,  ECHO_EXIT,  false, 0};


float readDistance(const Sensor &s) {
  digitalWrite(s.trig, LOW);
  delayMicroseconds(2);
  digitalWrite(s.trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(s.trig, LOW);

  unsigned long duration = pulseIn(s.echo, HIGH, 30000);
  if (duration == 0) return 999;
  return duration * 0.0343 / 2;
}


bool carArrived(Sensor &s, const char* name) {
  float d = readDistance(s);
  Serial.printf("%s: %.1f cm\n", name, d);

  bool seen = d < DETECT_CM;
  if (seen == s.present) {
    s.count = 0;
    return false;
  }
  if (++s.count < 3) return false;

  s.present = seen;
  s.count = 0;
  return seen;
}


void updateLEDs() {
  digitalWrite(GREEN_LED, availableSlots > 0 ? HIGH : LOW);
  digitalWrite(RED_LED,   availableSlots > 0 ? LOW : HIGH);
}

void openGate() {
  barrierServo.write(ANGLE_OPEN);
  gateOpen = true;
  lastSeen = millis();
}

void closeGate() {
  barrierServo.write(ANGLE_CLOSED);
  gateOpen = false;
}


void handleData() {
  int occupied = totalSlots - availableSlots;

  String json = "{\"total\":" + String(totalSlots);
  json += ",\"available\":" + String(availableSlots);
  json += ",\"occupied\":" + String(occupied);
  json += ",\"gate\":\"" + String(gateOpen ? "Open" : "Closed") + "\"}";

  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}
const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>IoT Smart Parking</title>
  <style>
    body{background:#0d1117;color:#fff;font-family:sans-serif;text-align:center;padding:16px;margin:0}
    h1{color:#2dd4bf}
    .grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(140px,1fr));gap:12px;max-width:800px;margin:16px auto}
    .card{background:#161b22;border:2px solid #374151;border-radius:18px;padding:18px}
    .big{font-size:42px;font-weight:bold;margin-top:8px}
    .free{background:#14532d;border-color:#a3e635}
    .busy{background:#7f1d1d;border-color:#f87171}
  </style>
</head>
<body>
  <h1>IoT Smart Parking System</h1>
  <div class="grid">
    <div class="card">Available<div class="big" id="available">-</div></div>
    <div class="card">Occupied<div class="big" id="occupied">-</div></div>
    <div class="card">Gate<div class="big" id="gate">-</div></div>
  </div>
  <h2>Parking Layout</h2>
  <div class="grid" id="slots"></div>
  <script>
    async function update() {
      try {
        const d = await (await fetch('/data')).json();
        for (const k of ['available', 'occupied', 'gate'])
          document.getElementById(k).innerText = d[k];
        let h = '';
        for (let i = 1; i <= d.total; i++) {
          const busy = i <= d.occupied;
          h += `<div class="card ${busy ? 'busy' : 'free'}"><b>Slot ${i}</b><br>${busy ? 'Occupied' : 'Available'}</div>`;
        }
        document.getElementById('slots').innerHTML = h;
      } catch (e) {}
    }
    update();
    setInterval(update, 1000);
  </script>
</body>
</html>
)rawliteral";


void setup() {
  Serial.begin(115200);

  pinMode(TRIG_ENTRY, OUTPUT);
  pinMode(ECHO_ENTRY, INPUT);
  pinMode(TRIG_EXIT, OUTPUT);
  pinMode(ECHO_EXIT, INPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);

  barrierServo.setPeriodHertz(50);
  barrierServo.attach(SERVO_PIN, 500, 2400);
  closeGate();
  updateLEDs();

  WiFi.begin(ssid, password);
  Serial.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Dashboard: http://");
  Serial.println(WiFi.localIP());

  server.on("/", []() { server.send_P(200, "text/html", PAGE); });
  server.on("/data", handleData);
  server.begin();
}


void loop() {
  server.handleClient();
  static unsigned long t = 0;
  if (millis() - t >= 5000) {
    t = millis();
    Serial.print("ESP32 IP: ");
    Serial.println(WiFi.localIP());
  }

  if (carArrived(entrySensor, "Entree") && availableSlots > 0) {
    availableSlots--;
    openGate();
    updateLEDs();
  }
  delay(30);
  server.handleClient();


  if (carArrived(exitSensor, "Sortie") && availableSlots < totalSlots) {
    availableSlots++;
    openGate();
    updateLEDs();
  }
  delay(30);


  if (entrySensor.present || exitSensor.present) lastSeen = millis();
  if (gateOpen && millis() - lastSeen >= CLOSE_DELAY) closeGate();
}