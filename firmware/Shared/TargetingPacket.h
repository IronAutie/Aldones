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


  bool is_checksum_match () override;
  bool is_magic_match    () override;
};



extern TargetingPacket targeting_packet;      
