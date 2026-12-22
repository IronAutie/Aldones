#pragma once


class Packet
{
  bool           _has_buffer  = false;


protected:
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

  virtual bool is_checksum_match () = 0;
  virtual bool is_magic_match    () = 0;
};
