#include <WiFi.h>           // Biblioteca WiFi
#include <PubSubClient.h>   // Biblioteca MQTT
#include <DHT.h>            // Biblioteca do DHT11

// === CONFIGURAÇÃO DA REDE WiFi ===
const char* ssid = "Rede";
const char* password = "123456789";

// === CONFIGURAÇÃO DO BROKER MQTT ===
const char* mqttServer = "broker.hivemq.com";
const int mqttPort = 1883;
const char* mqttTopic = "Najulia/temperatura";

// === SENSOR DHT11 ===
#define DHTPIN 15
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// === LED INDICADOR DE WiFi ===
#define LED_PIN 2 // LED embutido
bool isConnected = false;

// === OBJETOS WiFi e MQTT ===
WiFiClient espClient;
PubSubClient client(espClient);

// Controle de tempo de envio
unsigned long lastMsg = 0;
const long interval = 2000;

// === FUNÇÃO PARA CONECTAR AO WiFi ===
void setup_wifi() {
  Serial.println("Conectando ao WiFi...");
  WiFi.begin(ssid, password);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW); // LED apagado inicialmente

  while (WiFi.status() != WL_CONNECTED) {
    // Pisca enquanto conecta
    digitalWrite(LED_PIN, HIGH);
    delay(300);
    digitalWrite(LED_PIN, LOW);
    delay(300);
    Serial.print(".");
  }

  Serial.println("\n✅ WiFi conectado. IP: " + WiFi.localIP().toString());
  digitalWrite(LED_PIN, HIGH); // LED aceso fixo
  isConnected = true;
}

// === FUNÇÃO PARA RECONEXÃO MQTT ===
void reconnect() {
  while (!client.connected()) {
    Serial.println("Tentando conectar ao MQTT...");
    String clientId = "ESP32_" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("✅ Conectado ao Broker.");
    } else {
      Serial.print("Falha ao conectar, código: ");
      Serial.println(client.state());
      delay(5000);
    }
  }
}

// === FUNÇÃO PRINCIPAL SETUP ===
void setup() {
  Serial.begin(115200);
  dht.begin();
  setup_wifi();
  client.setServer(mqttServer, mqttPort);
}

// === LOOP PRINCIPAL ===
void loop() {
  // Verifica WiFi
  if (WiFi.status() == WL_CONNECTED && !isConnected) {
    digitalWrite(LED_PIN, HIGH); // Acende LED
    Serial.println("✅ WiFi reconectado!");
    isConnected = true;
  } else if (WiFi.status() != WL_CONNECTED && isConnected) {
    digitalWrite(LED_PIN, LOW); // Apaga LED
    Serial.println("❌ WiFi desconectado!");
    isConnected = false;
  }

  // Verifica conexão MQTT
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Publica dados a cada intervalo
  unsigned long now = millis();
  if (now - lastMsg > interval) {
    lastMsg = now;

    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if (isnan(h) || isnan(t)) {
      Serial.println("❌ Erro ao ler o DHT11");
      return;
    }

    // Cria JSON
    String payload = "{";
    payload += "\"temperatura\": " + String(t, 1) + ",";
    payload += "\"umidade\": " + String(h, 1);
    payload += "}";

    Serial.print("📤 Publicando: ");
    Serial.println(payload);

    client.publish(mqttTopic, payload.c_str());
  }
}


