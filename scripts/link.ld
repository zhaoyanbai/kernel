/*
 *--------------------------------------------------------------------------
 *   File Name: link.ld
 *
 * Description: Link All Object Files to KERNEL ...
 *
 *
 *      Author: Zhao Yanbai [zhaoyanbai@126.com]
 *
 *     Version: 1.1
 * Create Date: Mon Mar  2 12:21:03 2009
 * Last Update: Mon Mar  2 12:21:03 2009
 *
 *--------------------------------------------------------------------------
 */

 /* VMA = Virtual Memory Address */
 /* LMA = Load Memory Address */
 /* ADDR(section): 计算该节的 VMA */
 /* LOADADDR(section): 计算该节的 LMA */
 /* SIZEOF(section): 计算该节的大小 */

OUTPUT_FORMAT("elf32-i386")
ENTRY(kernel_entry)

/* 内核加载的物理地址 */
kernel_loaded_physic_addr = 0x100000;
/* 内核虚拟地址空间的起始地址 */
kernel_virtual_addr_start = 0xC0000000;
/* 内核起始地址在虚拟地址空间中的起始地址 */
kernel_begin = kernel_virtual_addr_start + kernel_loaded_physic_addr;


SECTIONS
{
    . = kernel_loaded_physic_addr;
    .unpagged_text :
    {
        *(.kernel_entry_text)
        *(.multiboot2_header)
        boot/multiboot.S.o(.text)
        *unpaged_*.o(.text)
        p_entry_vaddr = p_entry + kernel_virtual_addr_start;
    }
    eunpagged_text = .;

    . = ALIGN(0x1000);
    .unpaged_data :
    {
       *unpaged_*.o(.data .rodata*)
    }
    eunpagged_data = .;
    . = ALIGN(0x1000);
    .unpaged_bss : ALIGN(0x1000)
    {
        boot/multiboot.S.o(.bss COMMON)
        *unpaged_*.o(.bss COMMON)
    }
    eunpaged_rodata = .;

    . = ALIGN(0x1000);
    ring3_lma = .;
    .ring3 0x08000000 : AT(ring3_lma)
    {
        ring3_page_begin = .;
        *(.ring3.entry)
        *(.ring3.text)
        . = ALIGN(0x100);
        ring3_text_size = SIZEOF(.ring3);
        ring3_page_end = .;
    }
    /* 恢复LMA */
    /* 带绝对 VMA 的节写完后 . 不会自动接上，而是变成 该节VMA+SIZEOF(该节名) */
    . = ring3_lma + SIZEOF(.ring3);

    . = ALIGN(0x1000);
    ring3_data_lma = .;
    .ring3_data 0x10000000 : AT(ring3_data_lma)
    {
        *(.ring3.data)
    }
    . = ring3_data_lma + SIZEOF(.ring3_data);

    /* ap boot code */
    . = ALIGN(0x1000);
    ap_boot_lma = .;
    .ap_boot 0x1000 : AT(ap_boot_lma) {
        ap_boot_bgn = .;
        *(.ap_boot)
        ap_boot_end = .;
    }
    . = ap_boot_lma + SIZEOF(.ap_boot);


    . = ALIGN(0x1000);
    /* . = kernel_begin; */
    . += kernel_virtual_addr_start;
    .text : AT(ADDR(.text)-kernel_virtual_addr_start) ALIGN(0x1000)
    {
        code = .;
        *(.text)
        *(.sysexit) /* last */
    }
    _etext = .;

    /* 后续节的物理地址(也就是 LMA: Load Memory Address 加载内存地址)会根据 .text 节的自动计算，不用再每个都写一遍 AT 指令了 */

    .data : ALIGN(0x1000)
    {
        data = .;
        *(.data)
    }
    _edata = .;


    .bss : ALIGN(0x1000)
    {
        bss = .;
        *(.bss);
    }
    _ebss = .;

    /* end = .; */
    _end = .;
    kernel_end = .;

    bootmem_bitmap_begin = ALIGN(0x1000);
}
