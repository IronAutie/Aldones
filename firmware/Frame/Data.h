#pragma once


typedef
struct
{
    char16_t magic [4];
    char16_t kiai  [4];
    unsigned long long checksum;
    unsigned long long reserve; 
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
