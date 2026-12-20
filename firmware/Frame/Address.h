#pragma once
#include <Arduino.h>


#include "Line.h"


class Address
{
public:
  bool is_me()
  {
    return me_is_at () == ME;
  }
 
  
private:
  const unsigned char ME = 0x00;

  Line address_0 = Line (D0);
  Line address_1 = Line (D2);
  Line address_2 = Line (D3);
  Line address_3 = Line (D4);
  Line address_4 = Line (D5);

  unsigned char 
  me_is_at ()
  {
    return   address_0.at (0) 
           + address_1.at (1)
           + address_2.at (2)
           + address_3.at (3) 
           + address_4.at (4);
  }
};


extern Address address;
