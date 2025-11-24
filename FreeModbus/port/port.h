#ifndef _PORT_H
#define _PORT_H

//#include <stm32f10x_conf.h>
#include <inttypes.h>
//#include "mbCanConfig.h"
//#include <rthw.h>
#include <stdint.h>
#include <assert.h>

#define INLINE
#define PR_BEGIN_EXTERN_C           extern "C" {
#define PR_END_EXTERN_C             }

typedef uint8_t                     BOOL;
typedef unsigned char               uint8_t;
typedef char                        CHAR;
typedef uint16_t                    uint16_t;
typedef int16_t                     SHORT;
typedef uint32_t                    uint32_t;
typedef int32_t                     LONG;

#ifndef TRUE
    #define TRUE                    1
#endif

#ifndef FALSE
    #define FALSE                   0
#endif

#define ENTER_CRITICAL_SECTION()    EnterCriticalSection()
#define EXIT_CRITICAL_SECTION()     ExitCriticalSection()
void EnterCriticalSection(void);
void ExitCriticalSection(void);

#endif
