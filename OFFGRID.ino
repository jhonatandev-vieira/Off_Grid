#include <WiFi.h>
#include <WebServer.h>
#include <esp_now.h>
#include <LittleFS.h>

/* ================= CONFIG ================= */
#define DEVICE_NAME "OFFGRID_A"
#define WIFI_CHANNEL 1
#define LED_PIN 2

// MAC DO OUTRO ESP32
uint8_t PEER_MAC[6] = { 0xF0, 0x24, 0xF9, 0x59, 0xB3, 0x88 };

/* ================= STRUCT ================= */
typedef struct {
  char text[250];
} ChatMessage;

/* ================= VARIÁVEIS ================= */
WebServer server(80);
String lastMessage = "";

/* ================= ESP-NOW RX ================= */
void onReceive(const esp_now_recv_info *info, const uint8_t *data, int len) {
  ChatMessage msg;
  memcpy(&msg, data, sizeof(msg));

  lastMessage = String(msg.text);

  Serial.print("Recebido: ");
  Serial.println(lastMessage);

  digitalWrite(LED_PIN, HIGH);
  delay(50);
  digitalWrite(LED_PIN, LOW);
}

/* ================= HTTP ================= */
void handleSend() {
  if (!server.hasArg("msg")) {
    server.send(400, "text/plain", "NO_MSG");
    return;
  }

  ChatMessage out;
  server.arg("msg").toCharArray(out.text, sizeof(out.text));

  esp_now_send(PEER_MAC, (uint8_t*)&out, sizeof(out));
  server.send(200, "text/plain", "OK");
}

void handleRecv() {
  server.send(200, "text/plain", lastMessage);
}

/* ================= SETUP ================= */
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);

  /* ===== LittleFS ===== */
  if (!LittleFS.begin(true)) {
    Serial.println("Erro ao montar LittleFS");
    return;
  }

  /* ===== WiFi ===== */
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(DEVICE_NAME, "12345678", WIFI_CHANNEL);

  Serial.print("IP AP: ");
  Serial.println(WiFi.softAPIP());

  /* ===== ESP-NOW ===== */
  if (esp_now_init() != ESP_OK) {
    Serial.println("Erro ao iniciar ESP-NOW");
    return;
  }

  esp_now_register_recv_cb(onReceive);

  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, PEER_MAC, 6);
  peerInfo.channel = WIFI_CHANNEL;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Erro ao adicionar peer");
    return;
  }

  /* ===== ROTAS WEB ===== */

  // ROOT → index.html
  server.on("/", HTTP_GET, []() {
    File file = LittleFS.open("/index.html", "r");
    if (!file) {
      server.send(404, "text/plain", "index.html nao encontrado");
      return;
    }
    server.streamFile(file, "text/html");
    file.close();
  });

  // CHAT PAGE
  server.on("/chat.html", HTTP_GET, []() {
    File file = LittleFS.open("/chat.html", "r");
    server.streamFile(file, "text/html");
    file.close();
  });

  // CSS e JS (MINÚSCULO)
  server.serveStatic("/css", LittleFS, "/css");
  server.serveStatic("/js", LittleFS, "/js");

  // API
  server.on("/send", HTTP_POST, handleSend);
  server.on("/recv", HTTP_GET, handleRecv);

  server.begin();
  Serial.println("Servidor HTTP iniciado");
}

/* ================= LOOP ================= */
void loop() {
  server.handleClient();
}
