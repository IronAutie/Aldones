#pragma   once
#include <Arduino.h> 


class Line
{
    bool was_raised = false;
    int  pin;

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

    bool is_rising ()
    {
      bool now   = is_raised ();
      bool rose  = now && ! was_raised;
      was_raised = now;
      return rose;
    }

    bool is_keeping ()
    {
      return was_raised && is_raised ();
    }

    bool is_strobe  ()
    {
      if (is_rising  ()) return true;
      if (is_keeping ()) return true;
      return false;
    }


    void drive_low ()
    {
      digitalWrite (pin, LOW);
      pinMode (pin, OUTPUT);
    }

    void release ()
    {
      pinMode (pin, INPUT);
    }
 

    void verdict (int pulses)
    {
      for (int i = 0; i < pulses; i++)
      {
         drive_low ();
         delay     (20);
         release   ();
         delay     (20);
      }
    }

    void verdict_success () { verdict (5); }
    void verdict_failure () { verdict (3); }
};

