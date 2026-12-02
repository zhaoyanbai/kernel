/*
 * ------------------------------------------------------------------------
 *   File Name: device.h
 *      Author: Zhao Yanbai
 *              2026-08-31 09:41:21 Monday CST
 * Description: none
 * ------------------------------------------------------------------------
 */

#pragma once

#include <types.h>
#include <list.h>


typedef struct device device_t;
typedef struct block_device block_device_t;
typedef struct character_device character_device_t;


struct device {
    const char *name;
    dev_t id;

    list_head_t list;

    enum {
        DEVICE_CLASS_NONE = 0,
        DEVICE_CLASS_BLOCK,
        DEVICE_CLASS_CHARACTER,
    } class;

    union {
        block_device_t *block_device;
        character_device_t *character_device;
    };
};


typedef struct block_device_ops block_device_ops_t;

struct block_device_ops {
    //
    int (*read)(block_device_t *bdev, uint64_t byte_offset, uint32_t byte_count, void *data);
};

struct block_device {
    device_t device;


    block_device_ops_t *ops;

    // 设备总大小
    uint64_t size;

    // 设备块大小
    // 通常为512字节
    uint32_t logical_block_size;

    void *private;
};


struct character_device {
    device_t device;
};

dev_t alloc_device_id();

int register_device(device_t *device);

dev_t device_id(device_t *device);
device_t *device_from_id(dev_t id);