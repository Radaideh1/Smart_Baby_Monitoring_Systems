#include <Arduino.h>
#include <LiquidCrystal_I2C.h>

// Class i made : 
#include "secrets.h"
#include "WiFiManager.h"
#include "DataManager.h"
#include "SoundController.h"
#include "Button.h"


// Enums : 
enum enSoundCases{
Non = 0 , Normal = 1  , Medium = 2, High = 3
};

enum class enMonitoringState {
    OFF , MONITORING 
};

// Commands between the boards. MUST match the enum in ESP8266.cpp
enum class enCommand : uint32_t {None = 0 , AC_On = 1 , AC_Off = 2};


// Variables : 
unsigned long lastWaitPrint = 0;
enSoundCases lastSoundCase;
enMonitoringState Moni;
enCommand AC_Status = enCommand::AC_Off;


const char* soundCases[4] = {"None", "Normal", "Suspicious", "Crying"};

const int G_pin = 12;
const int R_pin = 14;
const int B_pin = 27;


// Objects : 
WiFiManager wifiManger(My_SSID,MY_PASSWORD,8080);
DataManager dataManager;
SoundController soundController(13);
LiquidCrystal_I2C lcd(0x27, 16, 2);
Button BT1(34);
Button BT2(35);


// setup Funtion : 
void setup_lcd() {

    lcd.init();
    lcd.backlight();

    lcd.setCursor(0, 0);
    lcd.print("Everything OK");

    delay(2000);

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Waiting data...");
}
void setup_RBG(){
    pinMode(G_pin,OUTPUT);
    pinMode(R_pin,OUTPUT);
    pinMode(B_pin,OUTPUT);
}


// Function : 
enSoundCases _ChildScreamingLevel(uint16_t sound) {
    if (sound <= 50) {
        return Normal;
    }
    else if (sound <= 2500) {
        return Medium;
    }
    else {
        return High;
    }
}
void playSound(uint16_t sound){

    enSoundCases currentCase = _ChildScreamingLevel(sound);

    if (currentCase == enSoundCases::Normal && lastSoundCase != enSoundCases::Normal ){
        lastSoundCase = enSoundCases::Normal;
        
    }
    else if (currentCase == enSoundCases::Medium && lastSoundCase !=enSoundCases::Medium ){
        lastSoundCase = enSoundCases::Medium;
        soundController.PlayAlert(enSoundModes::Moderate,10000);

    }
    else if (currentCase == enSoundCases::High && lastSoundCase !=enSoundCases::High ){
        lastSoundCase = enSoundCases::High;
        soundController.PlayAlert(enSoundModes::Strong,30000);
    }

}
void Switch_Status_For_Monitoring(enMonitoringState& temp){



    if (temp == enMonitoringState::MONITORING ){
        temp = enMonitoringState::OFF;
    }
    else if (temp == enMonitoringState::OFF ){
        temp = enMonitoringState::MONITORING;
    }
}
void handleButton(){

    if  (BT1.getStatus() == enButtonEvent::ShortPress){
        BT1.resutStatus();
        Switch_Status_For_Monitoring(Moni);


        if (Moni == enMonitoringState::MONITORING){
        lcd.backlight();
        lastSoundCase = Non;     // so the next cry triggers the alert again
        }

        else if (Moni == enMonitoringState::OFF){
        soundController.StopAlert();
        lcd.clear();
        lcd.noBacklight();
        
    }

    }

}
void RBG(enCommand status){

    if (status == enCommand::AC_On){
        analogWrite(R_pin, 0);
        analogWrite(G_pin, 255);
        analogWrite(B_pin, 0);
    }
    else if (status == enCommand::AC_Off){
        analogWrite(R_pin, 255);
        analogWrite(G_pin, 0);
        analogWrite(B_pin, 0);
    }
}
void controlAC(enButtonEvent ButtonAC){

    if (ButtonAC == enButtonEvent::ShortPress){
        BT2.resutStatus();
        dataManager.SendData(static_cast<uint32_t>(enCommand::AC_On), wifiManger);
        AC_Status = enCommand::AC_On;
        RBG(AC_Status);          // once, at the moment of the press
    }
    else if (ButtonAC == enButtonEvent::LongPress){
        BT2.resutStatus();
        dataManager.SendData(static_cast<uint32_t>(enCommand::AC_Off), wifiManger);
        AC_Status = enCommand::AC_Off;
        RBG(AC_Status);          // once, at the moment of the press
    }
}



// Print : 
void DisplayDataInLED(float temperature, float humidity, enSoundCases sound) {

    lcd.setCursor(0, 0);
    lcd.print("T:");
    lcd.print(temperature);
    lcd.print("C ");

    lcd.print("| H:");
    lcd.print(humidity);
    lcd.print("% ");

    lcd.setCursor(0, 1);
    lcd.print("Sound: ");
    lcd.print(soundCases[sound]);
    lcd.print("     ");
}
void DisplayDataInSerial(float data ,float temperature, float humidity, float sound){

        Serial.print("Received: ");
        Serial.println((unsigned long)data);

        Serial.print("Temperature: ");
        Serial.println(temperature);

        Serial.print("Humidity: ");
        Serial.println(humidity);

        Serial.print("sound: ");
        Serial.println(sound);
    
}

// Main Function: 
void setup() {
    Serial.begin(115200);
    wifiManger.begin();
    soundController.begin();
    BT1.begin();
    BT2.begin();
    setup_lcd();
    lastSoundCase = Non;
    Moni = enMonitoringState::MONITORING;
    setup_RBG();
    RBG(AC_Status);

}

void loop() {

    wifiManger.check_TCP_Connection();
    soundController.Update();
    BT1.update();
    BT2.update();
    enButtonEvent ButtonAC = BT2.getStatus();

    handleButton();
    
    controlAC(ButtonAC);
    
    
    
    uint32_t data;
    
    if (dataManager.ReceiveData(data,wifiManger)) {
        // Data Collection
        uint16_t temp, humi, sound;
        temp = dataManager.ExtractData(data,0,0xFF);
        humi = dataManager.ExtractData(data,8,0XFF);
        sound = dataManager.ExtractData(data,16,0XFFFF);

        DisplayDataInSerial(data,temp,humi, sound);
        DisplayDataInLED(temp, humi, _ChildScreamingLevel(sound));
        // play sound 
        if (Moni == enMonitoringState::MONITORING){
            playSound(sound);
        }

    }
    else if (millis() - lastWaitPrint >= 500) {

        lastWaitPrint = millis();
        Serial.println("Waiting for Data...");
    }


}
