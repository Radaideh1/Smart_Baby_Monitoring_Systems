#include <Arduino.h>
#include <DHT.h>

// Class i made : 
#include "secrets.h"
#include "WiFiManager.h"
#include "DataManager.h"
#include "CoolixAC.h"
#include "KY038.h"

// Commands between the boards. MUST match the enum in ESP32.cpp
enum class enCommand : uint32_t {None = 0 , AC_On = 1 , AC_Off = 2};


// Variables : 

#define DHT_Type DHT11

const int DHT_PIN = 4;   // D2
const int IR_PIN  = 5;   // D1

const uint16_t serverPort = 8080;

const unsigned long SEND_INTERVAL = 3000;

const uint8_t AC_TEMPERATURE = 24;   // used every time the AC is turned on

unsigned long previousMillis = 0;


// Objects : 

WiFiManager wifiManager(My_SSID, MY_PASSWORD, ESP_serverIP, serverPort);   // Client role
DataManager dataManager;

CoolixAC ac(IR_PIN);

DHT dht(DHT_PIN, DHT_Type);

KY038 ky(A0);


// Function : 

bool Read_Data(uint32_t &AllData) {

    float temperature = dht.readTemperature();
    float humidity    = dht.readHumidity();
    uint16_t sound    = (uint16_t)ky.get_value();

    if (isnan(temperature) || isnan(humidity)) {
        Serial.println("DHT Reading Failed!");
        return false;
    }

    // Keep values inside the byte range
    if (temperature < 0)   temperature = 0;
    if (temperature > 255) temperature = 255;
    if (humidity < 0)      humidity = 0;
    if (humidity > 100)    humidity = 100;

    // Packet layout: [ sound : 16 bits | humidity : 8 bits | temperature : 8 bits ]
    uint32_t packet = 0;
    packet = dataManager.InsertData(packet, (uint8_t)temperature, 0);
    packet = dataManager.InsertData(packet, (uint8_t)humidity,    8);
    packet = dataManager.InsertData(packet, sound,                16);

    AllData = packet;

    return true;
}


void handleCommand() {

    uint32_t received;

    if (!dataManager.ReceiveData(received, wifiManager)) {
        return;
    }

    switch (static_cast<enCommand>(received)) {

        case enCommand::AC_On:
            ac.on();      // sends the full stored state: Auto mode, AC_TEMPERATURE
            Serial.print("AC -> ON (Auto, ");
            Serial.print(AC_TEMPERATURE);
            Serial.println(" C)");
            break;

        case enCommand::AC_Off:
            ac.off();
            Serial.println("AC -> OFF");
            break;

        default:
            Serial.print("Unknown command: ");
            Serial.println(received);
            break;
    }
}


// Print : 
void Print_Data(uint32_t Data) {

    uint8_t  temperature = dataManager.ExtractData(Data, 0,  0xFF);
    uint8_t  humidity    = dataManager.ExtractData(Data, 8,  0xFF);
    uint16_t sound       = dataManager.ExtractData(Data, 16, 0xFFFF);

    Serial.println("------- Sensor Data -------");

    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" C");

    Serial.print("Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");

    Serial.print("Sound: ");
    Serial.println(sound);

    Serial.println("---------------------------");
}


// Main : 
void setup() {

    Serial.begin(115200);

    dht.begin();

    ac.begin();
    // While the AC is off these only store the settings (nothing is sent).
    // ac.on() later transmits them together, like the original remote.
    ac.setMode(CoolixMode::Auto, false);   // false: keep our temperature, not the mode default
    ac.setTemp(AC_TEMPERATURE);

    wifiManager.begin();
}


void loop() {

    wifiManager.check_TCP_Connection();

    // Every loop, so a command is handled as soon as it arrives
    handleCommand();

    unsigned long now = millis();

    if (now - previousMillis >= SEND_INTERVAL) {

        previousMillis = now;

        if (wifiManager.isConnected()) {

            uint32_t Data;

            if (Read_Data(Data)) {

                Print_Data(Data);

                if (dataManager.SendData(Data, wifiManager)) {
                    Serial.print("Sent Data: ");
                    Serial.println(Data);
                }
                else {
                    Serial.println("Data transmission failed!");
                }
            }
        }
    }
}
