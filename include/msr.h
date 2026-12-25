/*
 *--------------------------------------------------------------------------
 *   File Name: msr.h
 *
 * Description: none
 *
 *
 *      Author: Zhao Yanbai [zhaoyanbai@126.com]
 *
 *     Version:    1.0
 * Create Date: Fri Jan  2 19:54:18 2009
 * Last Update: Fri Jan  2 19:54:18 2009
 *
 *--------------------------------------------------------------------------
 */

#ifndef _MSR_H
#define _MSR_H

#include <types.h>

// bit[10][EXTD] 启用x2APIC模式
// bit[11][EN] 控制APIC和xAPIC模式的开启与关闭
// bit[12:MAXPHYADDR] 用于配置APIC寄存器组的物理基地址
//
// 关于[EN][EXTD]两个位
// 00: 禁用
// 01: 非法，会触发#GP
// 10: xAPIC模式(MMIO访问)
// 11: x2APIC模式(MSR访问)
#define MSR_IA32_APIC_BASE 0x1B

#define MSR_SYSENTER_CS 0x174
#define MSR_SYSENTER_ESP 0x175
#define MSR_SYSENTER_EIP 0x176

#define MSR_IA32_PERF_STATUS 0x198
#define MSR_IA32_PERF_CRTL 0x199

#define rdmsr(msr, lowval, highval)                                      \
    do {                                                                 \
        asm volatile("rdmsr;" : "=a"(lowval), "=d"(highval) : "c"(msr)); \
    } while (0)

#define wrmsr(msr, lowval, highval)                                   \
    do {                                                              \
        asm volatile("wrmsr;" ::"c"(msr), "a"(lowval), "d"(highval)); \
    } while (0)

static inline uint64_t read_msr(uint32_t msr) {
    uint32_t lowval = 0;
    uint32_t highval = 0;

    rdmsr(msr, lowval, highval);

    return ((uint64_t)highval << 32) | lowval;
}

static inline uint32_t read_msr32(uint32_t msr) {
    uint32_t lowval = 0;
    uint32_t highval = 0;

    rdmsr(msr, lowval, highval);

    return lowval;
}

static inline void write_msr(uint32_t msr, uint64_t value) {
    uint32_t lowval = value & 0xFFFFFFFF;
    uint32_t highval = value >> 32;

    wrmsr(msr, lowval, highval);
}

static inline void write_msr32(uint32_t msr, uint32_t value) {
    wrmsr(msr, value, 0);
}

#endif  //_MSR_H
