#include <WiFi.h>              
#include <PubSubClient.h>       
#include <DHT.h>             

const char* ssid = "Rede";
const char* password = "123456789";

const char* mqttServer = "broker.hivemq.com";
const int mqttPort = 1883;                    
const char* mqttTopic = "milani/temperatura";   

#define DHTPIN 15
#define DHTTYPE 11
#define LED_BUILTIN 2

DHT dht(DHTPIN, DHTTYPE);

WiFiClient espClient;              
PubSubClient client(espClient);    

unsigned long lastMsg = 0;         
const long interval = 2000;         

void setup_wifi() {
  delay(10);  
  Serial.println("Conectando ao WiFi...");
  WiFi.begin(ssid, password); 
  while (WiFi.status() != WL_CONNECTED) { 
    delay(500); Serial.print(".");
  }
  Serial.println("\n✅ WiFi conectado. IP: " + WiFi.localIP().toString());
}


void reconnect(){
  // ID Randomico
  String clientId = "Esp32_" + String(random(0xffff), HEX);
  while(!client.connected()){
    Serial.println("Tentando conectar ao MQTT...");
    if(client.connect(clientId.c_str())){ 
      Serial.println("Conectado ao Broker.");
      client.subscribe(mqttTopic, 0); 
    }else{
      Serial.println("Falha ao conectar-se... Tentando novamente em 5s...");
      Serial.print("Código da Falha: ");
      Serial.println(client.state());
      delay(5000); 
    }
  }
}

void setup() {
  Serial.begin(115200);   
  dht.begin();          
  setup_wifi();          
  client.setServer(mqttServer, mqttPort);
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  if(!client.connected()){
    reconnect();
  }

    
  if (client.connected()) digitalWrite(LED_BUILTIN, HIGH); // LED ON;
  else digitalWrite(LED_BUILTIN, LOW);
  
  client.loop();

  unsigned long now = millis();
  if(now - lastMsg > interval){
    lastMsg = now;

    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if(isnan(h) || isnan(t)){ 
      Serial.println("Erro ao ler Sensor DHT22.");
      return; 
    }

    String payload = "{";
    payload += "\"temperatura\":" + String(t,1) + ",";
    payload += "\"umidade\":" + String(h,1); 
    payload += "}";

    Serial.print("Publicando: ");
    Serial.println(payload);

    client.publish(mqttTopic, payload.c_str());
  }
}