#pragma   once
#include <Arduino.h> 


class Line
{
    int pin;

public:
    Line (int p) : pin (p) {}

    bool is_raised () { return digitalRead (pin) == HIGH; }
    bool is_low    () { return digitalRead (pin) == LOW;  }

    void pull_down () { pinMode (pin, INPUT_PULLDOWN);    }

    unsigned char 
    at   (unsigned char shift)
    {
      return (is_raised () ? 1 : 0) << shift;
    }
};

