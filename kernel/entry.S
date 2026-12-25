/*
 *--------------------------------------------------------------------------
 *   File Name: entry.S
 *
 * Description: none
 *
 *
 *      Author: Zhao Yanbai [zhaoyanbai@126.com]
 *
 *     Version:    1.0
 * Create Date: Thu Jul 09 19:56:40 2009
 * Last Update: Thu Jul 09 19:56:40 2009
 *
 *--------------------------------------------------------------------------
 */
#define ASM
#include <system.h>
#include <linkage.h>

/*
 * 陷阱门不会自动清除IF位.所以必需先关中断.
 * 这个bug我调了很久很久......
 */
#define EC_ENTRY(name)      \
    .extern    do##name;       \
    ENTRY(name)             \
    cli; /* 非常重要 */

#define EC_CALLDO(name)     \
    SAVE_REGS                \
    movw    %ss, %ax;    \
    movw    %ax, %ds;    \
    movw    %ax, %es;    \
    movw    %ax, %fs;    \
    movw    %ax, %gs;    \
    call    do##name;        \
    RESTORE_REGS;            \
    addl    $4,%esp;        \
    iret;


/*
 * 不会自动压入错误码的,调用此宏压入一个
 * 零来占据错误码的位置.以保持代码风格的
 * 一致性.
 */
#define NOERRCODE(name)     \
    EC_ENTRY(name)          \
    pushl    $0;            \
    EC_CALLDO(name)

#define ERRORCODE(name)     \
    EC_ENTRY(name)          \
    EC_CALLDO(name)


NOERRCODE    (DivideError)
NOERRCODE    (Debug)
NOERRCODE    (NMI)
NOERRCODE    (BreakPoint)
NOERRCODE    (OverFlow)
NOERRCODE    (BoundsCheck)
NOERRCODE    (InvalidOpcode)
NOERRCODE    (DeviceNotAvailable)
NOERRCODE    (DoubleFault)
NOERRCODE    (CoprocSegOverRun)
ERRORCODE    (InvalidTss)
ERRORCODE    (SegNotPresent)
ERRORCODE    (StackFault)
ERRORCODE    (GeneralProtection)
ERRORCODE    (_page_fault)
NOERRCODE    (CoprocError)






#define AP_NOERRCODE(vector, name)  \
    ENTRY(name)                     \
    cli;                            \
    pushl   $0;                     \
    pushl   $vector;                \
    jmp     _ap_exception_handler   \


#define AP_ERRORCODE(vector, name)  \
    ENTRY(name)                     \
    cli;                            \
    pushl   $vector;                \
    jmp     _ap_exception_handler   \


_ap_exception_handler:
    SAVE_REGS
    .extern ap_exception_handler
    call ap_exception_handler

    cli

1:
    hlt
    jmp     1b



AP_NOERRCODE    (0x00, APDivideError)
AP_NOERRCODE    (0x01, APDebug)
AP_NOERRCODE    (0x02, APNMI)
AP_NOERRCODE    (0x03, APBreakPoint)
AP_NOERRCODE    (0x04, APOverFlow)
AP_NOERRCODE    (0x05, APBoundsCheck)
AP_NOERRCODE    (0x06, APInvalidOpcode)
AP_NOERRCODE    (0x07, APDeviceNotAvailable)
AP_NOERRCODE    (0x08, APDoubleFault)
AP_NOERRCODE    (0x09, APCoprocSegOverRun)
AP_ERRORCODE    (0x0A, APInvalidTss)
AP_ERRORCODE    (0x0B, APSegNotPresent)
AP_ERRORCODE    (0x0C, APStackFault)
AP_ERRORCODE    (0x0D, APGeneralProtection)
AP_ERRORCODE    (0x0E, APPageFault)
AP_NOERRCODE    (0x10, APCoprocError)