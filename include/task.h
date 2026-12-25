/*
 *--------------------------------------------------------------------------
 *   File Name: task.h
 *
 *      Author: Zhao Yanbai [zhaoyanbai@126.com]
 *              Thu Dec 31 16:54:48 2009
 *
 * Description: none
 *
 *--------------------------------------------------------------------------
 */

#ifndef _TASK_H
#define _TASK_H

#define TASK_SIZE 4096

#ifndef ASM
#include <fs.h>
#include <list.h>
#include <mm.h>
#include <page.h>
#include <processor.h>
#include <system.h>
#include <types.h>
#include <vfs.h>
// #include <wait.h>

enum {
    TASK_UNUSED,
    TASK_RUN,
    TASK_READY,
    TASK_WAIT,
    TASK_INITING,
    TASK_EXITING,
    TASK_END,
};

#define TASK_NAME_SIZE 32

#define TASK_MAGIC 0xAABBCCDD11223344

// 每个时间片（quantum）包含的时钟滴答数；任务连续运行的上限
#define TASK_TICKS_PER_QUANTUM 3

#define NR_TASK_OPEN_CNT 32
typedef struct task_files {
    // 暂时先不用bitmap，直接线性搜索
    file_t* fds[NR_TASK_OPEN_CNT];
} task_files_t;

typedef union task_union {
    struct {
        uint32_t esp0; /* kernel stack */

        /* for context switch */
        uint32_t esp;
        uint32_t eip;

        // [0, 100)
        // 0 最高 99 最低
        int priority;

        pid_t pid;
        pid_t ppid;

        volatile unsigned int state;
        const char* reason;

        long exit_code;
        uint32_t cr3;

        long tty;

        char name[TASK_NAME_SIZE];

        task_files_t files;

        path_t root;
        path_t pwd;

        vma_t* vma_list;

        list_head_t list;        // 所有进程串成一个链表
        list_head_t ready_list;  // 就绪队列
        list_head_t waitq_list;

        int ticks_left;  // 时间片剩余

        // 仅用于统计
        uint64_t st_ticks;
        uint64_t st_last_exec_tsc;  // 上次被调度上CPU执行的TSC时间
        uint64_t st_runtime_tsc;    // 总的运行时间TSC时间
        uint32_t sched_cnt;         // 被调度换上CPU的次数
        uint32_t sched_keep_cnt;    // 时间片到了，但是没有被换出，又重新执行的次数

        uint64_t magic;  // 栈溢出标志
    };

    unsigned char stack[TASK_SIZE];
} task_t;

task_t* alloc_task();

static inline task_t* get_current() {
    task_t* tsk;
    asm volatile("andl %%esp, %0;" : "=r"(tsk) : "0"(~(TASK_SIZE - 1)) : "memory");
    return tsk;
}

#define current get_current()

static inline pid_t sysc_getpid() {
    return current->pid;
}

#define ROOT_TSK_PID (0)

// #define TASK_INIT_WEIGHT 0

#define get_tsk_from_list(p) list_entry((p), Task, list)
#define del_tsk_from_list(tsk) list_del((&tsk->list))

void task_set_ready(task_t* t);
void task_set_wait();  // 只有当前进程可以调用

void task_init_lists(task_t* t);
void task_init_stats(task_t* t);

#endif  // ASM

#endif  //_TASK_H
