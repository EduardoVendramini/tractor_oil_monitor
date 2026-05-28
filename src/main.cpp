#include <Arduino.h>
#include <TFT_eSPI.h>
#include <esp_now.h>
#include <WiFi.h>

TFT_eSPI tft = TFT_eSPI(); 

uint8_t peerAddress[] = {0x88, 0x57, 0x21, 0x2E, 0xAA, 0xEC};


typedef struct struct_message {
    float pressure; 
} struct_message;

struct_message receivedData;

esp_now_peer_info_t peerInfo;

unsigned long lastDataTime = 0;
bool hasReceivedFirstData = false;
bool isDisconnected = false;

void OnDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len) {
  memcpy(&receivedData, incomingData, sizeof(receivedData));
  
  Serial.print("Bytes recebidos: ");
  Serial.println(len);
  Serial.print("Pressao recebida: ");
  Serial.println(receivedData.pressure);

  lastDataTime = millis();
  hasReceivedFirstData = true;
  
  if (isDisconnected) {
    isDisconnected = false;
    tft.setTextColor(TFT_WHITE, TFT_BLACK); // Retorna a cor para branco
  }

  // Não usamos tft.fillScreen(TFT_BLACK) aqui para evitar flickering
  String valorStr = String(receivedData.pressure, 1) + " PSI";
  tft.drawString(valorStr, tft.width() / 2, tft.height() / 2);
}

void setup() {
  Serial.begin(115200);
  
  pinMode(15, OUTPUT);
  digitalWrite(15, HIGH);

  pinMode(38, OUTPUT);
  digitalWrite(38, HIGH);

  delay(50);
  
  WiFi.mode(WIFI_STA);
  Serial.println("=========================================");
  Serial.print("MAC Address do Lily S3 (Monitor): ");
  Serial.println(WiFi.macAddress());
  Serial.println("=========================================");

  tft.init();
  tft.setRotation(1); 
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK); 
  tft.setTextSize(3); 
  tft.setTextDatum(MC_DATUM); 
  
  // O padding faz com que o drawString apague o texto anterior desenhando um "fundo preto" 
  // do tamanho que especificarmos, sem piscar (flicker) a tela inteira.
  // 200 pixels é largo o suficiente para cobrir "999.9 PSI" na fonte tamanho 3.
  tft.setTextPadding(200); 
  
  tft.drawString("Iniciando WiFi...", tft.width() / 2, tft.height() / 2);

  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("Erro ao inicializar o ESP-NOW");
    tft.fillScreen(TFT_BLACK);
    tft.drawString("Erro ESP-NOW", tft.width() / 2, tft.height() / 2);
    return;
  }

  memcpy(peerInfo.peer_addr, peerAddress, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;
  
  if (esp_now_add_peer(&peerInfo) != ESP_OK){
    Serial.println("Falha ao adicionar o outro ESP");
    tft.fillScreen(TFT_BLACK);
    tft.drawString("Erro ao parear", tft.width() / 2, tft.height() / 2);
    return;
  }


  esp_now_register_recv_cb(OnDataRecv);
  
  tft.fillScreen(TFT_BLACK);
  tft.drawString("Aguardando", tft.width() / 2, tft.height() / 2);
}

unsigned long lastDebugTime = 0;

void loop() {
  if (millis() - lastDebugTime > 3000) {
    Serial.print("Meu MAC: ");
    Serial.print(WiFi.macAddress());
    Serial.println(" | Monitorando dados...");
    lastDebugTime = millis();
  }
  
  // Se já recebeu algo antes, verifica se passou mais de 1000ms desde a última mensagem
  if (hasReceivedFirstData && !isDisconnected) {
    if (millis() - lastDataTime > 1000) {
      isDisconnected = true;
      tft.setTextColor(TFT_RED, TFT_BLACK); // Mensagem de alerta em vermelho
      tft.drawString("Sem Sinal!", tft.width() / 2, tft.height() / 2);
    }
  }
  
  delay(10);
}
