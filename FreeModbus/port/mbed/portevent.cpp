/* ----------------------- Modbus includes ----------------------------------*/
#include "mb.h"
#include "mbport.h"
//#include "portevent.h"
/* ----------------------- Variables ----------------------------------------*/
//static struct rt_event     xSlaveOsEvent;
EventFlags eventFlag;

/* ----------------------- Start implementation -----------------------------*/
BOOL
xMBPortEventInit( void )
{
    //rt_event_init(&xSlaveOsEvent,"slave event",RT_IPC_FLAG_PRIO);
    return TRUE;
}

BOOL
xMBPortEventPost( eMBEventType eEvent )
{
    //rt_event_send(&xSlaveOsEvent, eEvent);
    eventFlag.set(eEvent);
    return TRUE;
}

BOOL
xMBPortEventGet( eMBEventType * eEvent )
{
    /*
    rt_uint32_t recvedEvent;
    //waiting forever OS event
    rt_event_recv(&xSlaveOsEvent,
            EV_READY | EV_FRAME_RECEIVED | EV_EXECUTE | EV_FRAME_SENT,
            RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR, RT_WAITING_FOREVER,
            &recvedEvent);
    switch (recvedEvent)
    {
        case EV_READY:
            *eEvent = EV_READY;
            break;
        case EV_FRAME_RECEIVED:
            *eEvent = EV_FRAME_RECEIVED;
            break;
        case EV_EXECUTE:
            *eEvent = EV_EXECUTE;
            break;
        case EV_FRAME_SENT:
            *eEvent = EV_FRAME_SENT;
            break;
    }
    */

    * eEvent = eventFlag.wait_any(EV_READY | EV_FRAME_RECEIVED | EV_EXECUTE | EV_FRAME_SENT,true);//TODO:wait_any        
    return TRUE;
}
