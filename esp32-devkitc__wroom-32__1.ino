#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h>

// Replace this with the topic entered in the voice console.
const char *TOPIC = "jarvis-K7m2Q9v4N8p6";
const char *SSID = "EWGuest-AP";

const char ROOT_CA[] PROGMEM = R"PEM(-----BEGIN CERTIFICATE-----
MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw
TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh
cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMTUwNjA0MTEwNDM4
WhcNMzUwNjA0MTEwNDM4WjBPMQswCQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJu
ZXQgU2VjdXJpdHkgUmVzZWFyY2ggR3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBY
MTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBAK3oJHP0FDfzm54rVygc
h77ct984kIxuPOZXoHj3dcKi/vVqbvYATyjb3miGbESTtrFj/RQSa78f0uoxmyF+
0TM8ukj13Xnfs7j/EvEhmkvBioZxaUpmZmyPfjxwv60pIgbz5MDmgK7iS4+3mX6U
A5/TR5d8mUgjU+g4rk8Kb4Mu0UlXjIB0ttov0DiNewNwIRt18jA8+o+u3dpjq+sW
T8KOEUt+zwvo/7V3LvSye0rgTBIlDHCNAymg4VMk7BPZ7hm/ELNKjD+Jo2FR3qyH
B5T0Y3HsLuJvW5iB4YlcNHlsdu87kGJ55tukmi8mxdAQ4Q7e2RCOFvu396j3x+UC
B5iPNgiV5+I3lg02dZ77DnKxHZu8A/lJBdiB3QW0KtZB6awBdpUKD9jf1b0SHzUv
KBds0pjBqAlkd25HN7rOrFleaJ1/ctaJxQZBKT5ZPt0m9STJEadao0xAH0ahmbWn
OlFuhjuefXKnEgV4We0+UXgVCwOPjdAvBbI+e0ocS3MFEvzG6uBQE3xDk3SzynTn
jh8BCNAw1FtxNrQHusEwMFxIt4I7mKZ9YIqioymCzLq9gwQbooMDQaHWBfEbwrbw
qHyGO0aoSCqI3Haadr8faqU9GY/rOPNk3sgrDQoo//fb4hVC1CLQJ13hef4Y53CI
rU7m2Ys6xt0nUW7/vGT1M0NPAgMBAAGjQjBAMA4GA1UdDwEB/wQEAwIBBjAPBgNV
HRMBAf8EBTADAQH/MB0GA1UdDgQWBBR5tFnme7bl5AFzgAiIyBpY9umbbjANBgkq
hkiG9w0BAQsFAAOCAgEAVR9YqbyyqFDQDLHYGmkgJykIrGF1XIpu+ILlaS/V9lZL
ubhzEFnTIZd+50xx+7LSYK05qAvqFyFWhfFQDlnrzuBZ6brJFe+GnY+EgPbk6ZGQ
3BebYhtF8GaV0nxvwuo77x/Py9auJ/GpsMiu/X1+mvoiBOv/2X/qkSsisRcOj/KK
NFtY2PwByVS5uCbMiogziUwthDyC3+6WVwW6LLv3xLfHTjuCvjHIInNzktHCgKQ5ORAzI4JMPJ+GslWYHb4phowim57iaztXOoJwTdwJx4nLCgdNbOhdjsnvzqvHu7Ur
TkXWStAmzOVyyghqpZXjFaH3pO3JLF+l+/+sKAIuvtd7u+Nxe5AW0wdeRlN8NwdC
jNPElpzVmbUq4JUagEiuTDkHzsxHpFKVK7q4+63SM1N95R1NbdWhscdCb+ZAJzVc
oyi3B43njTOQ5yOf+1CceWxG1bQVs5ZufpsMljq4Ui0/1lvh+wjChP4kqKOJ2qxq
4RgqsahDYVvTH9w7jXbyLeiNdd8XM2w9U/t7y0Ff/9yi0GE44Za4rF2LN9d11TPA
mRGunUHBcnWEvgJBQl9nJEiU0Zsnvgc/ubhPgXRR4Xq37Z0j4r7g1SgEEzwxA57d
emyPxgcYxn/eR44/KJ4EBs+lVDR3veyJm+kXQ99b21/+jh5Xos1AnX5iItreGCc=
-----END CERTIFICATE-----)PEM";

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
enum Mode { IDLE, LISTEN, THINK, SPEAK };
Mode mode = IDLE;
String caption = "Ready";
String lastMessage = "";
unsigned long lastPoll = 0, lastFrame = 0, modeAt = 0;

void changeMode(Mode next, String text) {
  mode = next;
  caption = text;
  modeAt = millis();
}

void acceptMessage(String msg) {
  msg.trim();
  if (!msg.length() || msg == lastMessage) return;
  lastMessage = msg;
  Serial.println("Relay: " + msg);
  if (msg == "listen") changeMode(LISTEN, "Listening...");
  else if (msg == "think") changeMode(THINK, "Processing...");
  else if (msg == "idle") changeMode(IDLE, "Ready");
  else if (msg.startsWith("say:")) {
    String text = msg.substring(4);
    text.trim();
    if (text.length()) changeMode(SPEAK, text.substring(0, 42));
  }
}

void pollRelay() {
  if (WiFi.status() != WL_CONNECTED) return;
  WiFiClientSecure client;
  client.setCACert(ROOT_CA);
  HTTPClient http;
  String url = String("https://ntfy.sh/") + TOPIC
             + "/raw?poll=1&since=latest";
  http.setTimeout(5000);
  if (!http.begin(client, url)) {
    Serial.println("Relay begin failed");
    return;
  }
  int status = http.GET();
  if (status == 200) acceptMessage(http.getString());
  else Serial.printf("Relay HTTP: %d\n", status);
  http.end();
}

void drawFace() {
  unsigned long t = millis();
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextWrap(false);
  const char *names[] = {"IDLE", "LISTEN", "THINK", "SPEAK"};
  oled.setCursor(0, 0);
  oled.print("JARVIS / ");
  oled.print(names[mode]);
  oled.drawFastHLine(0, 9, 128, SSD1306_WHITE);
  int h = (t % 4200 < 140) ? 2 : (mode == THINK ? 7 : 13);
  oled.fillRoundRect(25, 22-h/2, 27, h, 3, SSD1306_WHITE);
  oled.fillRoundRect(76, 22-h/2, 27, h, 3, SSD1306_WHITE);
  if (mode == LISTEN) {    for (int i=0; i<15; i++) {
      int v = 2 + ((i*7 + t/100) % 7);
      oled.drawFastVLine(29+i*5, 39-v/2, v, SSD1306_WHITE);
    }
  } else if (mode == THINK) {
    for (int i=0; i<3; i++) {
      if ((t/260)%3 == i) oled.fillCircle(54+i*10, 40, 2, SSD1306_WHITE);
      else oled.drawCircle(54+i*10, 40, 2, SSD1306_WHITE);
    }
  } else if (mode == SPEAK) {
    int m = 2 + (t/120)%7;
    oled.fillRoundRect(48, 40-m/2, 32, m, 1, SSD1306_WHITE);
  } else {
    oled.drawLine(51, 38, 58, 41, SSD1306_WHITE);
    oled.drawFastHLine(58, 41, 12, SSD1306_WHITE);
    oled.drawLine(70, 41, 77, 38, SSD1306_WHITE);
  }
  oled.drawFastHLine(0, 46, 128, SSD1306_WHITE);
  oled.setCursor(0, 48);
  oled.print(caption.substring(0, 21));
  oled.setCursor(0, 56);
  if (caption.length() > 21) oled.print(caption.substring(21, 42));
  oled.display();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED initialization failed");
    while (true) delay(1000);
  }
  changeMode(THINK, "Connecting...");
  drawFace();
  WiFi.begin(SSID);  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis()-start < 30000) delay(250);
  if (WiFi.status() != WL_CONNECTED) {
    changeMode(IDLE, "WiFi failed");
    Serial.println("WiFi failed");
    return;
  }
  Serial.println("WIFI OK");
  configTime(0, 0, "pool.ntp.org", "time.google.com");
  start = millis();
  while (time(nullptr) < 1700000000 && millis()-start < 20000) delay(250);
  if (time(nullptr) < 1700000000) Serial.println("Clock sync pending");
  changeMode(IDLE, "Ready");
  lastPoll = millis() - 15000UL;
}

void loop() {
  unsigned long now = millis();
  if (WiFi.status() == WL_CONNECTED && now-lastPoll >= 15000UL) {
    lastPoll = now;
    pollRelay();
  }
  if (mode == SPEAK && millis()-modeAt > 10000UL) changeMode(IDLE, "Ready");
  if (millis()-lastFrame >= 80) {
    lastFrame = millis();
    drawFace();
  }
  delay(10);
}


