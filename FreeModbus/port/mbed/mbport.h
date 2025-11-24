#ifndef _MB_PORT_H
#define _MB_PORT_H
#include "port.h"
#include "mbed.h"
#ifdef __cplusplus
PR_BEGIN_EXTERN_C
#endif

/* ----------------------- Defines ------------------------------------------*/
extern EventFlags eventFlag;
extern EventFlags eventFlag_m;
/* ----------------------- Type definitions ---------------------------------*/

/*
typedef enum
{
    EV_READY            = 1<<0,         
    EV_FRAME_RECEIVED   = 1<<1,         
    EV_EXECUTE          = 1<<2,        
    EV_FRAME_SENT       = 1<<3         
} eMBEventType;
*/
#define EV_READY             1<<0         
#define EV_FRAME_RECEIVED    1<<1         
#define EV_EXECUTE           1<<2        
#define EV_FRAME_SENT        1<<3  
typedef uint32_t eMBEventType;

/*
typedef enum
{
    EV_MASTER_READY                    = 1<<0,  //Startup finished. 
    EV_MASTER_FRAME_RECEIVED           = 1<<1,  //Frame received. 
    EV_MASTER_EXECUTE                  = 1<<2,  //Execute function. 
    EV_MASTER_FRAME_SENT               = 1<<3,  //Frame sent. 
    EV_MASTER_ERROR_PROCESS            = 1<<4,  //Frame error process. 
    EV_MASTER_PROCESS_SUCESS           = 1<<5,  //Request process success. 
    EV_MASTER_ERROR_RESPOND_TIMEOUT    = 1<<6,  //Request respond timeout. 
    EV_MASTER_ERROR_RECEIVE_DATA       = 1<<7,  //Request receive data error. 
    EV_MASTER_ERROR_EXECUTE_FUNCTION   = 1<<8,  //Request execute function error. 
} eMBMasterEventType;
*/
#define EV_MASTER_READY                     1<<20  //Startup finished. 
#define EV_MASTER_FRAME_RECEIVED            1<<21  //Frame received. 
#define EV_MASTER_EXECUTE                   1<<22  //Execute function. 
#define EV_MASTER_FRAME_SENT                1<<23  //Frame sent. 
#define EV_MASTER_ERROR_PROCESS             1<<24  //Frame error process. 
#define EV_MASTER_PROCESS_SUCESS            1<<25  //Request process success. 
#define EV_MASTER_ERROR_RESPOND_TIMEOUT     1<<26  //Request respond timeout. 
#define EV_MASTER_ERROR_RECEIVE_DATA        1<<27  //Request receive data error. 
#define EV_MASTER_ERROR_EXECUTE_FUNCTION    1<<28  //Request execute function error.
typedef uint32_t eMBMasterEventType;

typedef enum
{
    EV_ERROR_RESPOND_TIMEOUT,         /*!< Slave respond timeout. */
    EV_ERROR_RECEIVE_DATA,            /*!< Receive frame data erroe. */
    EV_ERROR_EXECUTE_FUNCTION,        /*!< Execute function error. */
} eMBMasterErrorEventType;

/*! \ingroup modbus
 * \brief Parity used for characters in serial mode.
 *
 * The parity which should be applied to the characters sent over the serial
 * link. Please note that this values are actually passed to the porting
 * layer and therefore not all parity modes might be available.
 */
typedef enum
{
    MB_PAR_NONE,                
    MB_PAR_ODD,                 
    MB_PAR_EVEN                 
} eMBParity;

/* ----------------------- Supporting functions -----------------------------*/
BOOL            xMBPortEventInit( void );
BOOL            xMBPortEventPost( eMBEventType eEvent );
BOOL            xMBPortEventGet(  /*@out@ */ eMBEventType * eEvent );
BOOL            xMBMasterPortEventInit( void );
BOOL            xMBMasterPortEventPost( eMBMasterEventType eEvent );
BOOL            xMBMasterPortEventGet(  /*@out@ */ eMBMasterEventType * eEvent );
void            vMBMasterOsResInit( void );
BOOL            xMBMasterRunResTake( int32_t time );
void            vMBMasterRunResRelease( void );

/* ----------------------- Serial port functions ----------------------------*/

BOOL            xMBPortSerialInit( uint8_t ucPort, uint32_t ulBaudRate,uint8_t ucDataBits, eMBParity eParity );
void            vMBPortClose( void );
void            xMBPortSerialClose( void );
void            vMBPortSerialEnable( BOOL xRxEnable, BOOL xTxEnable );
INLINE BOOL     xMBPortSerialGetByte( CHAR * pucByte );
INLINE BOOL     xMBPortSerialPutByte( CHAR ucByte );
BOOL            xMBMasterPortSerialInit( uint8_t ucPort, uint32_t ulBaudRate,uint8_t ucDataBits, eMBParity eParity );
void            vMBMasterPortClose( void );
void            xMBMasterPortSerialClose( void );
void            vMBMasterPortSerialEnable( BOOL xRxEnable, BOOL xTxEnable );
INLINE BOOL     xMBMasterPortSerialGetByte( CHAR * pucByte );
INLINE BOOL     xMBMasterPortSerialPutByte( CHAR ucByte );

/* ----------------------- Timers functions ---------------------------------*/
BOOL            xMBPortTimersInit( uint16_t usTimeOut50us );
void            xMBPortTimersClose( void );
INLINE void     vMBPortTimersEnable( void );
INLINE void     vMBPortTimersDisable( void );
BOOL            xMBMasterPortTimersInit( uint16_t usTimeOut50us );
void            xMBMasterPortTimersClose( void );
INLINE void     vMBMasterPortTimersT35Enable( void );
INLINE void     vMBMasterPortTimersConvertDelayEnable( void );
INLINE void     vMBMasterPortTimersRespondTimeoutEnable( void );
INLINE void     vMBMasterPortTimersDisable( void );

/* ----------------- Callback for the master error process ------------------*/
void            vMBMasterErrorCBRespondTimeout( uint8_t ucDestAddress, const uint8_t* pucPDUData,uint16_t ucPDULength );
void            vMBMasterErrorCBReceiveData( uint8_t ucDestAddress, const uint8_t* pucPDUData,uint16_t ucPDULength );
void            vMBMasterErrorCBExecuteFunction( uint8_t ucDestAddress, const uint8_t* pucPDUData,uint16_t ucPDULength );
void            vMBMasterCBRequestScuuess( void );

/* ----------------------- Callback for the protocol stack ------------------*/

/*!
 * \brief Callback function for the porting layer when a new byte is
 *   available.
 *
 * Depending upon the mode this callback function is used by the RTU or
 * ASCII transmission layers. In any case a call to xMBPortSerialGetByte()
 * must immediately return a new character.
 *
 * \return <code>TRUE</code> if a event was posted to the queue because
 *   a new byte was received. The port implementation should wake up the
 *   tasks which are currently blocked on the eventqueue.
 */
extern          BOOL( *pxMBFrameCBByteReceived ) ( void );
extern          BOOL( *pxMBFrameCBTransmitterEmpty ) ( void );
extern          BOOL( *pxMBPortCBTimerExpired ) ( void );
extern          BOOL( *pxMBMasterFrameCBByteReceived ) ( void );
extern          BOOL( *pxMBMasterFrameCBTransmitterEmpty ) ( void );
extern          BOOL( *pxMBMasterPortCBTimerExpired ) ( void );

/* ----------------------- TCP port functions -------------------------------*/
BOOL            xMBTCPPortInit( uint16_t usTCPPort );
void            vMBTCPPortClose( void );
void            vMBTCPPortDisable( void );
BOOL            xMBTCPPortGetRequest( uint8_t **ppucMBTCPFrame, uint16_t * usTCPLength );
BOOL            xMBTCPPortSendResponse( const uint8_t *pucMBTCPFrame, uint16_t usTCPLength );

#ifdef __cplusplus
PR_END_EXTERN_C
#endif
#endif
