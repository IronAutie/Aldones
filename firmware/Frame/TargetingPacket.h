#pragma once
#include "Packet.h"
#include "Targeting.h"



class TargetingPacket : public Packet
{
  Targeting *_t;

public:
  TargetingPacket (Targeting *t) : Packet (t->buffer, sizeof (t->buffer)) 
  {
    _t = t;
  }
};



extern TargetingPacket targeting_packet;      
