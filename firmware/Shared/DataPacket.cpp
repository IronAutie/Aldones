#include <cstdint>
#include <cstring>
#include "DataPacket.h"
#include "Data.h"



DataPacket data_packet (&data);



bool DataPacket::is_checksum_match ()
{
  uint64_t h = UINT64_C(0xCBF29CE484222325);
  uint64_t c = UINT64_C(0x100000001B3);

  for (int  i = sizeof (_d->fields.checksum);
    i < size;
      i++)
  {
    uint8_t b =  buffer [i];
            h ^= b;
            h *= c;
  }

  return h == _d->fields.checksum;
}


bool DataPacket::is_magic_match ()
{
  return memcmp (_d->fields.magic, 
                  u"ALDN", 
                 sizeof (_d->fields.magic)) == 0;
}



