#pragma once


typedef
struct
{
    unsigned long long checksum;
    char16_t magic [4];
    char16_t kiai  [4];
    unsigned long long reserve; 
    unsigned char data [1024];
}
DataFields;



typedef
union 
{ 

  DataFields fields;
  unsigned char buffer [sizeof (DataFields)];
}
Data; 


extern Data data;
