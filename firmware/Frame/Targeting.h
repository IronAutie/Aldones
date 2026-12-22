#pragma once


     
typedef   
struct
{
  unsigned char from     : 3;
  unsigned char to       : 3;
  unsigned char wildcard : 2;
}
Target;


typedef
struct
{
  Target X;
  Target Y;
  Target Z;
  Target Stack;
}
Targets;



typedef
union 
{ 

  Targets  targets;
  unsigned char buffer [sizeof (Targets)];
}
Targeting; 



extern Targeting targeting;
