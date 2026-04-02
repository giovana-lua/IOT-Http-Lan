

// bibliotecas
#include <WiFi.h>
#include <WebServer.h>

//wifi
const char* ssid = "IoT-B08";
const char* password = "12345678";

// Login HTTP
const char* http_user = "admin";
const char* http_pass = "1234";

//Servidor
WebServer server(80);

//LED
const int LED_PIN = 2;
bool ledState = false;

// DHT (dados recebidos do outro esp)
float temperatura = 0;
float umidade = 0;

//Estado wifi
bool wifiConnected = false;


// ===============================
// Autenticação
// ===============================
bool isAuthenticated() {

  if(!server.authenticate(http_user, http_pass)){
    server.requestAuthentication();
    return false;
  }
  return true;
}

//-------------------------
//HTML
//-------------------------

String builPage() {

  String html = "<!DOCTYPE html><html><head>";
  html += "<meta charset= 'utf-8'>";
  html += "<meta name= 'viewport' content= 'width=device-width'>";
  html += "<title>ESP32 Dashboard</title>";

  html += "<style>";
  html += "body{font-family:sans-serif;text-aling:center;padding:40px;background:#f4f4f4}";
  html += "button{padding:15px 32px;font-size:18px;border:none;border-radius:8px;margin:8px}";
  html += ".on{background:#009d00;color:#fff}";
  html += ".off{background:#F4320B;color:#fff}";
  html += "</style>";

  html += "</head><body>";

  html += "<h1>Controle de led</h1>";

  html +="<p>Status: <strong>";
  html += (ledState ? "LIGADO" : "DESLIGADO");
  html += "<strong><p>";

  html += "<a href='/on'><button class='on'>LIGAR</button></a>";
  html += "<a href='/off'><button class='off'>DESLIGAR</button></a>";

  html += "<hr>";

  html += "<h2>Sensor DHT11</h2>";
  
  html += "<p>Temperatura: ";
  html += String(temperatura);
  html += "°C<p>";

  html +="<p>Umidade: ";
  html += String(umidade);
  html += "%</p>";

  html +="</body><html>";

  return html;

}
//-----------------------
//wifi
//-----------------------
bool connectWiFi() {
  Serial.println("\n[WiFi] Resetando interface....");

  WiFi.disconnect(true);
  delay(1000);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  Serial.println("[WiFi] Conectando...");
  Serial.print("[WiFi] SSID: ");
  Serial.println(ssid);

  int tentativas = 0;

  while (WiFi.status() != WL_CONNECTED && tentativas < 20) {
    delay(500);
    Serial.print(".");
    tentativas ++;
  }

  if(WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[WiFi] Conectado!");
    Serial.print("[WiFi] Ip:");
    Serial.println(WiFi.localIP());

    return true;

  }else {
    Serial.println("\n[WiFi] Falha na conexão.");
    return false;
  }
}

void setupRoutes() {
//Pagina principal
server.on("/", []() {

  if(!isAuthenticated()) return;

  server.send(200, "text/html", builPage());

});

// Ligar LED
server.on("/on", []() {

  if(!isAuthenticated()) return;

  ledState = true;
  digitalWrite(LED_PIN, HIGH);

  Serial.println("[LED] Ligado");
  server.sendHeader("Location", "/");
  server.send(303);

});

//Desligar led
server.on("/off", []() {
  
  if(!isAuthenticated()) return;

  ledState = false;
  digitalWrite(LED_PIN, LOW);

  Serial.print("[LED] Desligado");
  server.sendHeader("Location", "/");
  server.send(303);

});


//Receber dados do esp dht
 server.on("/update", []() {

///sem autenticação

if(server.hasArg("temp")) {
  temperatura = server.arg("temp").toFloat();
}

if (server.hasArg("hum")) {
  temperatura = server.arg("hum").toFloat();
}

Serial.println("[DHT] Dados recebidos:");
Serial.print("Temp: ");
Serial.println(temperatura);
Serial.print("Umidade: ");
Serial.println(umidade);

server.send(200, "text/plain", "OK");
 });
}
//Setup

void setup() {
  
  Serial.begin(9600);
  delay(1000);

  Serial.println("\n [BOOT] Inicializando ESP32...");

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  wifiConnected = connectWiFi();

  setupRoutes();

  if(wifiConnected) {
    server.begin();
    
  }else{
    Serial.println("[HTTP] Servidor NÃO iniciado (sem wifi)");
  }

}

// LOOP
void loop() {
  
  if(WiFi.status() != WL_CONNECTED) {
    if(wifiConnected) {
      Serial.println("[WIFI] Conexão perdida!");
      wifiConnected = false;
    }

    delay(2000);
    wifiConnected = connectWiFi();

    if(wifiConnected) {
      server.begin();
      Serial.println("[HTTP] Servidor reiniciado!");

    }
    return;
  }
  server.handleClient();

}
