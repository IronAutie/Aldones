#pragma   once
#include <Arduino.h>
#include "Line.h"



class Lines
{
  public:
    Line commo     = Line (D7);
    Line enable    = Line (D6);
};



extern Lines lines;

