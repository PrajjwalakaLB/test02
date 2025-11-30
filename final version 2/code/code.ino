#include <WiFi.h>

// ==== WiFi Credentials ====
const char *ssid = "Samsung";
const char *password = "123456789";

// ==== Relay & Device Setup ====
// Use GPIOs that are safe for output on ESP32
const int RELAY_LIGHT_PIN = 4; // Light
const int RELAY_FAN_PIN = 16;  // Fan
const int RELAY_TV_PIN = 17;   // TV
const int RELAY_DEV4_PIN = 5;  // Device 4

// 0 = OFF, 1 = ON
int lightState = 0;
int fanState = 0;
int tvState = 0;
int dev4State = 0;

WiFiServer server(80);

// ---------- helper ----------
void setDevice(int &state, int pin, int newState, const char *name)
{
  state = newState;
  if (newState == 1)
  {
    digitalWrite(pin, LOW); // active-LOW relay ON
    Serial.print(name);
    Serial.println(" ON");
  }
  else
  {
    digitalWrite(pin, HIGH); // OFF
    Serial.print(name);
    Serial.println(" OFF");
  }
}

String buildHtmlPage(); // forward declaration

// ================== SETUP ==================
void setup()
{
  Serial.begin(115200);
  delay(500);

  pinMode(RELAY_LIGHT_PIN, OUTPUT);
  pinMode(RELAY_FAN_PIN, OUTPUT);
  pinMode(RELAY_TV_PIN, OUTPUT);
  pinMode(RELAY_DEV4_PIN, OUTPUT);

  // all OFF at start
  setDevice(lightState, RELAY_LIGHT_PIN, 0, "Light");
  setDevice(fanState, RELAY_FAN_PIN, 0, "Fan");
  setDevice(tvState, RELAY_TV_PIN, 0, "TV");
  setDevice(dev4State, RELAY_DEV4_PIN, 0, "Device4");

  // Connect to WiFi
  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());

  server.begin();
  Serial.println("HTTP server started");
}

// ================== LOOP ==================
void loop()
{
  WiFiClient client = server.available();
  if (!client)
    return;

  Serial.println("Client connected");

  // Wait for data (timeout)
  unsigned long start = millis();
  while (!client.available())
  {
    if (millis() - start > 2000)
    {
      Serial.println("Client timeout, no data");
      client.stop();
      return;
    }
    delay(1);
  }

  String request = client.readStringUntil('\r');
  client.readStringUntil('\n'); // eat '\n'
  Serial.print("Request: ");
  Serial.println(request);

  String path = "";
  int firstSpace = request.indexOf(' ');
  int secondSpace = request.indexOf(' ', firstSpace + 1);
  if (firstSpace != -1 && secondSpace != -1)
  {
    path = request.substring(firstSpace + 1, secondSpace);
  }
  int qmark = path.indexOf('?');
  if (qmark != -1)
    path = path.substring(0, qmark);

  Serial.print("Path: ");
  Serial.println(path);

  // ========== Routes ==========

  // Root / index / status → we just send the page (no state change)
  if (path == "/" || path == "/index.html" || path == "/status")
  {
    // nothing, will respond with HTML below
  }
  // Light
  else if (path == "/light/on")
    setDevice(lightState, RELAY_LIGHT_PIN, 1, "Light");
  else if (path == "/light/off")
    setDevice(lightState, RELAY_LIGHT_PIN, 0, "Light");

  // Fan
  else if (path == "/fan/on")
    setDevice(fanState, RELAY_FAN_PIN, 1, "Fan");
  else if (path == "/fan/off")
    setDevice(fanState, RELAY_FAN_PIN, 0, "Fan");

  // TV
  else if (path == "/tv/on")
    setDevice(tvState, RELAY_TV_PIN, 1, "TV");
  else if (path == "/tv/off")
    setDevice(tvState, RELAY_TV_PIN, 0, "TV");

  // Device 4
  else if (path == "/device4/on")
    setDevice(dev4State, RELAY_DEV4_PIN, 1, "Device4");
  else if (path == "/device4/off")
    setDevice(dev4State, RELAY_DEV4_PIN, 0, "Device4");

  // All ON / OFF
  else if (path == "/all/on")
  {
    setDevice(lightState, RELAY_LIGHT_PIN, 1, "Light");
    setDevice(fanState, RELAY_FAN_PIN, 1, "Fan");
    setDevice(tvState, RELAY_TV_PIN, 1, "TV");
    setDevice(dev4State, RELAY_DEV4_PIN, 1, "Device4");
  }
  else if (path == "/all/off")
  {
    setDevice(lightState, RELAY_LIGHT_PIN, 0, "Light");
    setDevice(fanState, RELAY_FAN_PIN, 0, "Fan");
    setDevice(tvState, RELAY_TV_PIN, 0, "TV");
    setDevice(dev4State, RELAY_DEV4_PIN, 0, "Device4");
  }

  // ========== HTTP Response ==========
  String html = buildHtmlPage();

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html");
  client.println("Access-Control-Allow-Origin: *");
  client.println("Access-Control-Allow-Methods: GET, POST, OPTIONS");
  client.println("Access-Control-Allow-Headers: *");
  client.println("Connection: close");
  client.println();
  client.print(html);
  client.flush();
  client.stop();
}

// Very simple HTML (you’ll actually use your external HTML UI, but this keeps browser happy)
String buildHtmlPage()
{
  String s = "<!DOCTYPE html><html><head><title>ESP32 Smart Home API</title></head><body>";
  s += "<h2>ESP32 Smart Home</h2>";
  s += "<p>Light: " + String(lightState ? "ON" : "OFF") + "</p>";
  s += "<p>Fan: " + String(fanState ? "ON" : "OFF") + "</p>";
  s += "<p>TV: " + String(tvState ? "ON" : "OFF") + "</p>";
  s += "<p>Device4: " + String(dev4State ? "ON" : "OFF") + "</p>";
  s += "</body></html>";
  return s;
}
