#pragma once
#include "Packet.h"
#include "Data.h"



class DataPacket : public Packet
{
  Data *_d;

public:
  DataPacket (Data *d) : Packet (d->buffer, sizeof (d->buffer)) 
  {
    _d = d;
  }

  bool is_checksum_match () override;
  bool is_magic_match    () override;
};



extern DataPacket data_packet;      
