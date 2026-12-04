#include "WiFiManager.h"



// Server role (ESP32)
WiFiManager::WiFiManager(const char* ssid, const char* password, uint16_t serverPort)
    : SSID(ssid),
      PASSWORD(password),
      SERVERIP(nullptr),
      SERVERPORT(serverPort),
      ROLE(enWiFiRole::Server),
      server(serverPort),
      _lastReconnectAttempt(0) {
}

// Client role (ESP8266)
WiFiManager::WiFiManager(const char* ssid, const char* password, const char* serverIP, uint16_t serverPort)
    : SSID(ssid),
      PASSWORD(password),
      SERVERIP(serverIP),
      SERVERPORT(serverPort),
      ROLE(enWiFiRole::Client),
      server(serverPort),
      _lastReconnectAttempt(0) {
}


void WiFiManager::begin(){

    _connect_WiFi();

    if (ROLE == enWiFiRole::Server) {
        _start_TCP_Server();
    }
    else {
        _connect_TCP_Server();
        _lastReconnectAttempt = millis();
    }
}

void WiFiManager::check_TCP_Connection(){

    // Without WiFi there is nothing to do (the core reconnects WiFi on its own)
    if (WiFi.status() != WL_CONNECTED) {
        return;
    }

    if (ROLE == enWiFiRole::Server) {
        _accept_Client();
    }
    else {
        _reconnect_If_Needed();
    }
}

bool WiFiManager::isConnected(){
    return client.connected();
}


// Private Function : 

void WiFiManager::_connect_WiFi(){

    WiFi.mode(WIFI_STA);
    WiFi.begin(SSID, PASSWORD);

    Serial.print("Connecting to WiFi ");

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println("\nWiFi Connected!");
    Serial.println(WiFi.localIP());
}


// ---------- Server role ----------

void WiFiManager::_start_TCP_Server(){

    server.begin();

    Serial.println("TCP Server Started");

    Serial.print("Server IP: ");
    Serial.println(WiFi.localIP());

    Serial.print("Server Port: ");
    Serial.println(SERVERPORT);
}

void WiFiManager::_accept_Client(){

    // Drop dead client
    if (client && !client.connected()) {
        Serial.println("Client Disconnected!");
        client.stop();
    }

    // Accept a new client
    if (!client || !client.connected()) {

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
        WiFiClient newClient = server.accept();
#else
        WiFiClient newClient = server.available();
#endif

        if (newClient) {

            client = newClient;
            client.setNoDelay(true);

            Serial.println("Client Connected!");
            Serial.print("Client IP: ");
            Serial.println(client.remoteIP());

            Serial.print("Client Port: ");
            Serial.println(client.remotePort());
        }
    }
}


// ---------- Client role ----------

void WiFiManager::_connect_TCP_Server(){

    if (client.connect(SERVERIP, SERVERPORT)) {

        client.setNoDelay(true);

        Serial.println("Connected to server (TCP)!");
        Serial.println(client.remoteIP());
    }
    else {
        Serial.println("Connection Failed (TCP)!");
    }
}

void WiFiManager::_reconnect_If_Needed(){

    if (client.connected()) {
        return;
    }

    unsigned long now = millis();

    if (now - _lastReconnectAttempt >= RECONNECT_INTERVAL) {

        _lastReconnectAttempt = now;

        client.stop();

        Serial.println("Connecting to server with TCP...");

        _connect_TCP_Server();
    }
}
