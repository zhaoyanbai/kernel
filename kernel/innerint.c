/*
 *--------------------------------------------------------------------------
 *   File Name: innerint.c
 *
 * Description: none
 *
 *
 *      Author: Zhao Yanbai [zhaoyanbai@126.com]
 *
 *     Version:    1.0
 * Create Date: Mon Nov 10 15:58:46 2008
 * Last Update: Tue Feb 10 22:39:24 2009
 *     Version:    2.0
 * Last Update: Fri Jul 10 11:55:39 2009
 *
 *--------------------------------------------------------------------------
 */

#include <system.h>

#define DIE_MSG()                                                                                          \
    do {                                                                                                   \
        printk("Unsupport Now...[%s]\n", __FUNCTION__);                                                    \
        printk("EFLAGS:%08x CS:%02x EIP:%08x ERRCODE:%x\n", regs.eflags, regs.cs, regs.eip, regs.errcode); \
        cli();                                                                                             \
        hlt();                                                                                             \
    } while (0);

void doDivideError(pt_regs_t regs) {
    DIE_MSG();
}
void doDebug(pt_regs_t regs) {
    DIE_MSG();
}
void doNMI(pt_regs_t regs) {
    DIE_MSG();
}
void doBreakPoint(pt_regs_t regs) {
    DIE_MSG();
}
void doOverFlow(pt_regs_t regs) {
    DIE_MSG();
}
void doBoundsCheck(pt_regs_t regs) {
    DIE_MSG();
}
void doInvalidOpcode(pt_regs_t regs) {
    DIE_MSG();
}
void doDeviceNotAvailable(pt_regs_t regs) {
    DIE_MSG();
}
void doDoubleFault(pt_regs_t regs) {
    DIE_MSG();
}
void doCoprocSegOverRun(pt_regs_t regs) {
    DIE_MSG();
}
void doInvalidTss(pt_regs_t regs) {
    DIE_MSG();
}
void doSegNotPresent(pt_regs_t regs) {
    DIE_MSG();
}
void doStackFault(pt_regs_t regs) {
    DIE_MSG();
}
void doGeneralProtection(pt_regs_t regs) {
    DIE_MSG();
}

void do_page_fault(pt_regs_t regs) {
    void do_page_fault_handler(pt_regs_t);
    do_page_fault_handler(regs);
}

void doCoprocError(pt_regs_t regs) {
    DIE_MSG();
}

typedef struct ap_pt_regs {
    uint32_t ebx;
    uint32_t ecx;
    uint32_t edx;
    uint32_t edi;
    uint32_t esi;
    uint32_t ebp;
    uint32_t eax;
    uint16_t ds, _ds;
    uint16_t es, _es;
    uint16_t fs, _fs;
    uint16_t gs, _gs;
    uint32_t vector;
    uint32_t errcode;
    uint32_t eip;
    uint16_t cs, _cs;
    uint32_t eflags;
    uint32_t esp;
    uint16_t ss, _ss;
} __attribute__((packed)) ap_pt_regs_t;

static const char* ap_exception_names[] = {
    [0x00] = "DivideError",         // #DE
    [0x01] = "Debug",               // #DB
    [0x02] = "NMI",                 //
    [0x03] = "BreakPoint",          // #BP
    [0x04] = "OverFlow",            // #OF
    [0x05] = "BoundsCheck",         // #BR: BOUND Range Exceeded
    [0x06] = "InvalidOpcode",       // #UD
    [0x07] = "DeviceNotAvailable",  // #NM
    [0x08] = "DoubleFault",         // #DF
    [0x09] = "CoprocSegOverRun",    //
    [0x0A] = "InvalidTss",          // #TS
    [0x0B] = "SegNotPresent",       // #NP
    [0x0C] = "StackFault",          // #SS
    [0x0D] = "GeneralProtection",   // #GP
    [0x0E] = "PageFault",           // #PF
    [0x10] = "CoprocError",         // #MF: x87 FPU Floating Point Error
};

// TODO 把printk换掉
void ap_exception_handler(ap_pt_regs_t regs) {
    uint32_t vector = regs.vector;
    assert(vector < 32);
    const char* name = ap_exception_names[vector];
    assert(name != NULL);
    printk("AP Exception[%02d]: %s\n", vector, name);
    printk("EFLAGS: %08x CS:EIP: %08x:%08x ERRCODE: %08x\n", regs.eflags, regs.cs, regs.eip, regs.errcode);
}