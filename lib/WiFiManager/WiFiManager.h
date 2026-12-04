#pragma once

#ifdef ESP32
    #include <WiFi.h>
#elif defined(ESP8266)
    #include <ESP8266WiFi.h>
#else
    #error "Unsupported board"
#endif


// Which side of the TCP link this board is on
enum class enWiFiRole { Server, Client };


class DataManager;

class WiFiManager {
friend class DataManager;
public:
    // Server role (ESP32): waits for the sensor board to connect
    WiFiManager(const char* ssid, const char* password, uint16_t serverPort);

    // Client role (ESP8266): connects to the server at serverIP:serverPort
    WiFiManager(const char* ssid, const char* password, const char* serverIP, uint16_t serverPort);

    void begin();

    // Call every loop(): keeps the TCP link alive for both roles
    void check_TCP_Connection();

    // true while the TCP link to the other board is up
    bool isConnected();

private:

    const char* SSID;
    const char* PASSWORD;
    const char* SERVERIP;          // only used in Client role
    const uint16_t SERVERPORT;
    const enWiFiRole ROLE;

    WiFiServer server;             // only used in Server role
    WiFiClient client;

    unsigned long _lastReconnectAttempt;
    static const unsigned long RECONNECT_INTERVAL = 2000;


// Private Function : 

    void _connect_WiFi();

    // Server role
    void _start_TCP_Server();
    void _accept_Client();

    // Client role
    void _connect_TCP_Server();
    void _reconnect_If_Needed();
};
