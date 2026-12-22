#include <WiFiUdp.h>
#include "Packet.h"



WiFiUDP  udp;     



void Packet::read () 
{
  udp.read (buffer, size);
  _has_buffer = true;
}



void Packet::clear ()
{
  memset (buffer, 0, size);
}


