#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <TinyGPS++.h>
#include <HardwareSerial.h>

// --- WiFi Credentials ---
const char* ssid = "ESP32-GPS-Dash";
const char* password = "password123";

// Objects
TinyGPSPlus gps;
HardwareSerial SerialGPS(2); 
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

// UBX 10Hz Command
const unsigned char ubxRate10Hz[] PROGMEM = { 0x06, 0x08, 0x06, 0x00, 100, 0x00, 0x01, 0x00, 0x01, 0x00 };

void sendUBX(const unsigned char *progmemBytes, size_t len) {
  SerialGPS.write(0xB5); SerialGPS.write(0x62);
  uint8_t a = 0, b = 0;
  while (len-- > 0) {
    uint8_t c = pgm_read_byte(progmemBytes++);
    a += c; b += a;
    SerialGPS.write(c);
  }
  SerialGPS.write(a); SerialGPS.write(b);
}

// HTML Dashboard (Stored in PROGMEM)
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <title>GPS Speedometer</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <script src="https://cdn.rawgit.com/Mikhus/canvas-gauges/master/gauge.min.js"></script>
    <style>
        body { font-family: Arial; text-align: center; background: #1a1a1a; color: white; }
        .container { margin-top: 50px; }
        .stats { font-size: 1.2rem; margin-top: 20px; color: #00ff00; }
    </style>
</head>
<body>
    <div class="container">
        <h2>GPS DASHBOARD</h2>
        <canvas id="gauge-speed"></canvas>
        <div class="stats">
            <p>Sats: <span id="sats">0</span> | Lat: <span id="lat">0</span> | Lon: <span id="lon">0</span></p>
            <p>Time: <span id="time">--:--:--</span></p>
        </div>
    </div>
    <script>
        var gauge = new RadialGauge({
            renderTo: 'gauge-speed', width: 300, height: 300, units: "Km/h",
            minValue: 0, maxValue: 180, majorTicks: ["0","20","40","60","80","100","120","140","160","180"],
            minorTicks: 2, strokeTicks: true, highlights: [{"from": 120, "to": 180, "color": "rgba(200, 50, 50, .75)"}],
            colorPlate: "#222", borderShadowWidth: 0, borders: false, needleType: "arrow", needleWidth: 2,
            needleCircleSize: 7, needleCircleOuter: true, needleCircleInner: false, animationDuration: 100, animationRule: "linear"
        }).draw();

        var gateway = `ws://${window.location.hostname}/ws`;
        var websocket = new WebSocket(gateway);
        websocket.onmessage = function(event) {
            var data = JSON.parse(event.data);
            gauge.value = data.speed;
            document.getElementById('sats').innerHTML = data.sats;
            document.getElementById('lat').innerHTML = data.lat;
            document.getElementById('lon').innerHTML = data.lon;
            document.getElementById('time').innerHTML = data.time;
        };
    </script>
</body>
</html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  
  // Start WiFi
  WiFi.softAP(ssid, password);
  Serial.println("IP Address: " + WiFi.softAPIP().toString());

  // Setup GPS
  SerialGPS.begin(9600, SERIAL_8N1, 16, 17);
  delay(500);
  SerialGPS.print("$PUBX,41,1,0003,0003,115200,0*1C\r\n");
  SerialGPS.flush();
  SerialGPS.end();
  SerialGPS.begin(115200, SERIAL_8N1, 16, 17);
  sendUBX(ubxRate10Hz, sizeof(ubxRate10Hz));

  // Web Server Routes
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", index_html);
  });
  ws.onEvent([](AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len){});
  server.addHandler(&ws);
  server.begin();
}

void loop() {
  while (SerialGPS.available() > 0) {
    gps.encode(SerialGPS.read());
  }

  static unsigned long lastWsUpdate = 0;
  if (millis() - lastWsUpdate >= 200) { // Update web every 100ms
    String json = "{";
    json += "\"speed\":" + String(gps.speed.kmph()) + ",";
    json += "\"sats\":" + String(gps.satellites.value()) + ",";
    json += "\"lat\":" + String(gps.location.lat(), 6) + ",";
    json += "\"lon\":" + String(gps.location.lng(), 6) + ",";
    json += "\"time\":\"" + String(gps.time.hour()) + ":" + String(gps.time.minute()) + ":" + String(gps.time.second()) + "\"";
    json += "}";
    
    ws.textAll(json);
    lastWsUpdate = millis();
  }
}