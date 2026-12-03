#pragma once
#include <Arduino.h>


enum  class enButtonEvent{None, ShortPress, LongPress};

enum class enTrend { None , Falling , Rising};

class Button{
public:

    Button(int pin);
    
    void begin();

    void update();
    void resutStatus();
    
    
    enButtonEvent getStatus();
    
    

private:

    const int _ButtonPin;

    enButtonEvent _ButtonStatus;
    
    unsigned long  _buttonPressStarted;
    unsigned long _buttonPressEnded;

    // Private Function : 
    int _readData();
    
    bool _measureButtonPress();
    
    
    bool _lastSD;
    bool _currentSD;
    enTrend _statusOfDigit(bool data);
    

};





