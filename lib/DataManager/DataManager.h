#pragma once

#include <Arduino.h>
#include "WiFiManager.h"



class DataManager{
public:

// Reads one packet (a number ending with '\n'). Returns false if nothing arrived.
bool ReceiveData(uint32_t &receiveData, WiFiManager &WM);

// Sends one packet. Returns false if the TCP link is down.
bool SendData(uint32_t data, WiFiManager &WM);

uint32_t ExtractData(uint32_t data, uint8_t shift, uint16_t mask);

uint32_t InsertData(uint32_t packet, uint32_t data, uint16_t shift);



private:


};
