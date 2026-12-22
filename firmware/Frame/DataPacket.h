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
};



extern DataPacket data_packet;      
