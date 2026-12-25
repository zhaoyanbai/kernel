/*
 *--------------------------------------------------------------------------
 *   File Name: setup.c
 *
 * Description: none
 *
 *
 *      Author: Zhao Yanbai [zhaoyanbai@126.com]
 *
 *     Version:    1.0
 * Create Date: Wed Mar  4 20:34:36 2009
 * Last Update: Wed Mar  4 20:34:36 2009
 *
 *--------------------------------------------------------------------------
 */
#include <bits.h>
#include <printk.h>
#include <string.h>
#include <system.h>
#include <vt.h>
#include <hpet.h>
#include <cpuid.h>
#include <page.h>

extern void init_mm();
extern void init_buffer();
extern void setup_gdt();
extern void setup_idt();
extern void setup_gate();
void setup_i8254(uint16_t hz);
extern void detect_cpu();
extern void setup_sysc();
extern void setup_pci();
extern void set_tss();
extern void setup_tasks();
extern void setup_irqs();
extern void ide_init();
extern void setup_fs();
extern void setup_ext2();

extern void reboot();

#define VERSION "0.3.1"
const char* version = "KERNEL v" VERSION " @" BUILDER " [" __DATE__ " " __TIME__ "]";

void prepare_ap_code(paddr_t paddr) {
    extern char ap_boot_lma[];
    extern char ap_boot_bgn[];
    extern char ap_boot_end[];

    printk("ap_boot_lma: %08x, ap_boot_bgn: %08x, ap_boot_end: %08x\n", ap_boot_lma, ap_boot_bgn, ap_boot_end);

    int size = ap_boot_end - ap_boot_bgn;
    memcpy((void*)pa2va(paddr), (void*)pa2va(ap_boot_lma), size);
}

void wait_ap_boot() {
    assert(system.cpu_count >= 1);
    if (system.cpu_count == 1) {
        printk("only one CPU, no need to wait AP boot\n");
        return;
    }

    printk("prepare AP code\n");
    paddr_t ap_code_addr = 0x1000;
    prepare_ap_code(ap_code_addr);

    printk("wakeup AP\n");
    extern void wakeup_ap(paddr_t paddr);
    extern bool ap_ready();

    // wakeup_ap之后 ap_ready 循环结束之前不要再调用printk，因为AP也可能用。
    wakeup_ap(ap_code_addr);
    while (!ap_ready()) {
        asm volatile("pause");
    }

    printk("AP ready\n");
}

void get_bsp_apic_id() {
    cpuid_regs_t r;
    r = cpuid(1);
    int core_cnt = ((r.ebx & 0x00FF0000) >> 16);
    printk(" x %d cores\n", core_cnt);
    system.bsp_apic_id = ((r.ebx >> 24) & 0xFF);
    printk("BSP APIC ID: %u\n", system.bsp_apic_id);
}

void setup_kernel() {
    printk("sysenter esp mode: fixed to &tss.esp0\n");

    init_mm();

    set_printk(_printk);

    void init_vt();
    init_vt();

    init_buffer();

    void init_mount();
    init_mount();

    // printk("kernel: %08x - %08x\n", system.kernel_begin, system.kernel_end);
    boot_delay(DEFAULT_BOOT_DELAY_TICKS);

    setup_sysc();
    boot_delay(DEFAULT_BOOT_DELAY_TICKS);

    setup_fs();

    setup_tasks();
    boot_delay(DEFAULT_BOOT_DELAY_TICKS);

    void mount_root();
    mount_root();

    setup_pci();
    boot_delay(DEFAULT_BOOT_DELAY_TICKS);

    detect_cpu();
    boot_delay(DEFAULT_BOOT_DELAY_TICKS);

    print_kernel_version(version);
    boot_delay(DEFAULT_BOOT_DELAY_TICKS);

    boot_delay(DEFAULT_BOOT_DELAY_TICKS);

    setup_i8254(100);
    setup_irqs();

    get_bsp_apic_id();

#if 1
    void init_acpi();
    init_acpi();
#endif
#if 1
    void init_apic();
    init_apic();
#endif

#if 1
    hpet_init();
#endif

    // ap 启动需要用到 tsc 来校准
    // hpet_init先校准出tsc_khz，ap再用tsc校准Local APIC Timer
    wait_ap_boot();

    hpet_init_timer0(101);

    void init_ahci();
    init_ahci();

    void dump_fixmap();
    dump_fixmap();

    uint32_t read_cr4();
    uint32_t cr4 = read_cr4();
    printk("CR4: %08x\n", cr4);
}
