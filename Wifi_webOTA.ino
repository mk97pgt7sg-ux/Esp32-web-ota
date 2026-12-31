#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>


// Wi-Fi / Hotspot
const char* WIFI_SSID = "iPhone 15";
const char* WIFI_PASS = "98539853";

// Web OTA Login
const char* OTA_USER = "admin";
const char* OTA_PASS = "1234";

WebServer server(80);

static const char UPDATE_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESP32 OTA</title>
</head>
<body style="font-family:sans-serif;text-align:center;padding:30px;">
  <h2>ESP32 Web OTA</h2>
  <form method="POST" action="/update" enctype="multipart/form-data">
    <input type="file" name="update" accept=".bin" required><br><br>
    <button type="submit" style="padding:10px 25px;">Upload .bin</button>
  </form>
</body>
</html>
)rawliteral";

bool isAuth() {
  if (!server.authenticate(OTA_USER, OTA_PASS)) {
    server.requestAuthentication();
    return false;
  }
  return true;
}

void setup() {
  Serial.begin(115200);
  SerialBT.begin("ESP32_BT");

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.print("Connecting WiFi");
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
    delay(400);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.print("OTA URL: http://");
    Serial.print(WiFi.localIP());
    Serial.println("/update");
    SerialBT.print("IP: http://");
    SerialBT.print(WiFi.localIP());
    SerialBT.println("/update");
  } else {
    Serial.println("\nWiFi not connected!");
  }

  server.on("/", HTTP_GET, []() {
    if (!isAuth()) return;
    server.sendHeader("Location", "/update");
    server.send(302, "text/plain", "");
  });

  server.on("/update", HTTP_GET, []() {
    if (!isAuth()) return;
    server.send(200, "text/html", UPDATE_PAGE);
  });

  server.on("/update", HTTP_POST, []() {
    if (!isAuth()) return;
    server.sendHeader("Connection", "close");
    server.send(200, "text/plain", Update.hasError() ? "FAIL" : "OK! Rebooting...");
    delay(300);
    ESP.restart();
  }, []() {
    if (!isAuth()) return;
    HTTPUpload& u = server.upload();
    if (u.status == UPLOAD_FILE_START) {
      Update.begin(UPDATE_SIZE_UNKNOWN);
    } else if (u.status == UPLOAD_FILE_WRITE) {
      Update.write(u.buf, u.currentSize);
    } else if (u.status == UPLOAD_FILE_END) {
      Update.end(true);
    }
  });

  server.begin();
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    server.handleClient();
  }
  // Serial <-> Bluetooth test bridge
  if (Serial.available()) SerialBT.write(Serial.read());
  if (SerialBT.available()) Serial.write(SerialBT.read());
}
