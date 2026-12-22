#pragma once


class Packet
{
  bool           _has_buffer  = false;
  unsigned char *buffer;
  unsigned       size;
    
  
public:
  Packet (unsigned char *b, unsigned s) 
  : buffer (b), size (s)
  {
  }
  
  bool has_buffer () { return _has_buffer; }
  void read       ();
  void clear      ();
};
