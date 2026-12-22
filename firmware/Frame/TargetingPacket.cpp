#include "TargetingPacket.h"
#include "Targeting.h"

 

TargetingPacket targeting_packet (&targeting); 
 

bool TargetingPacket::is_checksum_match () { return false; }

bool TargetingPacket::is_magic_match    () { return false; } 
