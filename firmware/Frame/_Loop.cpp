#include "Receive.h"
#include "Transmit.h"
#include "Address.h"
#include "Lines.h"
#include "_Loop.h"
 


void _loop ()
{
    if (!address.is_me ()) return;

    if (lines.enable.is_raised ()) 
       transmit ();
    else
       receive  ();
}
 














