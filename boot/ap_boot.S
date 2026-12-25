/*
 * ------------------------------------------------------------------------
 *   File Name: ap_boot.S
 *      Author: Zhao Yanbai
 *              2026-01-04 08:18:07 Sunday CST
 * Description: none
 * ------------------------------------------------------------------------
 */

# 只写"ax"不写"awx"也没事，因为这段代码会被复制到低端内存以实模式运行
# 1. 实模式是没有分页写保护
# 2. 内核把低端内存也映射成了可写
.section .ap_boot, "ax", @progbits
.code16
.align 0x1000
ap_real_mode_entry:
    cli

    wbinvd # 将CPU缓存写回主内存并使缓存失效

    xorl    %ebx, %ebx

    movw    %bx, %ds
    movw    %bx, %es
    movw    %bx, %ss

    xorb    %al, %al
    lock xchgb %al, ap_lock
    cmpb    $0x00, %al
    jne     1f # 段内短跳


2:
    # 如果没拿到锁, 则代表是第2个及以后的AP, 对这些AP直接hlt, 不再需要
    cli

    nop
    nop

    hlt
    jmp 2b # 防止hlt被 NMI/SMI 唤醒

    # 如果拿到锁, 则代表是第一个AP, 继续执行
1:
    # 将sp指向本页的末尾的位置
    movl    $(ap_real_mode_entry+0x1000), %esp

    lgdt    ap_boot_gdtr

    # enable PE
    movl    %cr0,%eax
    orl     $0x00000001,%eax
    movl    %eax,%cr0

    # 清空指令流水线
    jmp     .flush
.flush:

    # ljmpl 的前后两个l都很重要
    ljmpl   $0x08, $ap_code32_entry

.code32
.align 32
ap_code32_entry:
    cli
    nop
    nop

    # 数据段寄存器需要调整成GDT的描述符的选择子
    movl    $0x10, %eax
    movw    %ax, %ds
    movw    %ax, %es
    movw    %ax, %ss
    movw    %ax, %fs
    movw    %ax, %gs


    # 算出保护模式的esp值
    addl    %ebx, %esp

    # 加载一个跳板页目录, 为真正切换到内核地址空间做准备
    .extern ap_pre_pgd
    leal    ap_pre_pgd, %eax
    movl    %eax, %cr3

    # 开启分页
    movl    %cr0, %eax
    orl     $0x80000000, %eax
    movl    %eax, %cr0

    leal    ap_code32_real_entry, %eax
    jmp     *%eax


.align 32
ap_boot_gdtr:
    ap_boot_gdtr_limit: .word ap_boot_gdt_end - ap_boot_gdt - 1
    ap_boot_gdtr_base:  .long ap_boot_gdt

.align 32
#.global ap_boot_gdt
ap_boot_gdt:
ap_boot_empty:   .long    0x00000000, 0x00000000
ap_boot_code:    .long    0x0000FFFF, 0x00CF9B00
ap_boot_data:    .long    0x0000FFFF, 0x00CF9300
ap_boot_tss:     .long    0x00000000, 0x00000000
ap_boot_gdt_end:

ap_lock:
    .byte 1


# 虽然下面的代码也会被复制到小于1MB的内存
# 但是它不会在那里被执行, 而是会在大于1MB的物理内存(也就是在它原来的位置), 并且是内核的地址空间执行
# 也就是说他们在内核的原来的地址执行
# 当然也可以把它搬到ap_boot_end之后, 这样它就不会被复制到小于1MB的内存里了
.section .text, "ax", @progbits
.align 32
.code32
ap_code32_real_entry:

    nop
    nop

    # 把栈指针调整到内核的地址空间
    addl    $kernel_virtual_addr_start, %esp

    # 到这里我们就可以切到BSP一样cr3了
    # 为什么在开启分页前无法直接加载BSP的cr3?
    # 因为BSP把小于内核地址空间的映射都清0了, 如果直接加载, 分页后的第一行指令就无法执行

    .extern init_pgd
    leal    init_pgd, %eax
    subl    $kernel_virtual_addr_start, %eax # 算出物理地址
    movl    %eax, %cr3

    # 加载AP的内核栈顶到esp
    .extern ap_get_kernel_esp
    call    ap_get_kernel_esp
    movl    %eax, %esp

    # 进入内核ap代码
    .extern ap_kernel_entry
    leal    ap_kernel_entry, %eax
    jmp    *%eax

    nop
    nop
    hlt


.align 32
.global ap_gdtr
.global ap_gdtr_base
ap_gdtr:
    ap_gdtr_limit: .word ap_gdt_end - ap_gdt - 1
    ap_gdtr_base:  .long ap_gdt # 在BSP复制代码后会动态调整


# 此处定义8个GDT项, 参考ap.c里的AP_GDT_CNT
.align 32
.global ap_gdt
ap_gdt:
empty:      .long    0x00000000, 0x00000000
ap_code:    .long    0x0000FFFF, 0x00CF9B00
ap_data:    .long    0x0000FFFF, 0x00CF9300
ap_tss:     .long    0x00000000, 0x00000000
pad0:       .long    0x00000000, 0x00000000
pad1:       .long    0x00000000, 0x00000000
pad2:       .long    0x00000000, 0x00000000
pad3:       .long    0x00000000, 0x00000000
ap_gdt_end:
