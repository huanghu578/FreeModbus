/* ----------------------- System includes --------------------------------*/

/* ----------------------- Modbus includes ----------------------------------*/
#include "port.h"
#include "mbed.h"
/* ----------------------- Variables ----------------------------------------*/

/* ----------------------- Start implementation -----------------------------*/
CriticalSectionLock  lock;
void EnterCriticalSection(void){    
    lock.enable();
}

void ExitCriticalSection(void){    
    lock.disable();
}

