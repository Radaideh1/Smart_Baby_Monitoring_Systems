#include "Button.h"

Button::Button(int pin):_ButtonPin(pin){

    _buttonPressStarted = 0;
    _buttonPressEnded = 0 ;
    _ButtonStatus = enButtonEvent::None;


    
}


void Button::begin(){
    pinMode(_ButtonPin,INPUT);
    _lastSD = false;
    _currentSD = false;
}


void Button::update(){

    unsigned long TimeOfPressedButton = 0 ;

   if (_measureButtonPress() == true) {

        TimeOfPressedButton = _buttonPressEnded - _buttonPressStarted;

        if ( 30 <= TimeOfPressedButton &&  TimeOfPressedButton< 800){
            _ButtonStatus = enButtonEvent::ShortPress;

        }
        else if (TimeOfPressedButton  >= 800 ){
            _ButtonStatus  = enButtonEvent::LongPress;
        }


    }

}

void Button::resutStatus(){
    _ButtonStatus = enButtonEvent::None;
}

enButtonEvent Button::getStatus(){
    return _ButtonStatus;
}



// Private Function : 

int Button::_readData(){
    return digitalRead(_ButtonPin);
}

enTrend Button::_statusOfDigit(bool data){

    _currentSD = data;

    if (_lastSD == 0 && _currentSD == 1){
        _lastSD = _currentSD;
         return enTrend::Rising;
    }
    else if (_lastSD == 1 && _currentSD == 0){
        _lastSD = _currentSD;
        return enTrend::Falling;
    }
    else {
        return enTrend::None;
    }


}

bool Button::_measureButtonPress(){

    bool data = digitalRead(_ButtonPin);
    enTrend trend = _statusOfDigit(data);

    if ( trend == enTrend::Rising){
        _buttonPressStarted = millis();
    }

    if (trend == enTrend::Falling){
        _buttonPressEnded = millis();
        return true;
    }


    return false;

}
