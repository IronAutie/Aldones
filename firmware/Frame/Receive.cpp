#include "Receive.h"
#include "TargetingPacket.h"
#include "DataPacket.h"   
#include "Lines.h"


#include <WiFiUdp.h>
extern WiFiUDP udp;


void receive ()
{
  Packet *packet = 0;

  if (! lines.commo.is_strobe ())
    return;

  int size = udp.parsePacket ();
 
  switch (size) 
  {
    case sizeof (Targeting):
      packet = &targeting_packet;
      break;

    case sizeof (Data):
      packet = &data_packet;
      break;

    default:
      return;
  } 

  packet->read (); 
 
  if (! targeting_packet.has_buffer ())
    return;

  if (! data_packet.has_buffer ())     
    return;

// TODO: PUT JUDGE CODE HERE

   lines.commo.verdict_success ();   // or verdict_failure ()

   targeting_packet.clear ();
   data_packet.clear ();
}

