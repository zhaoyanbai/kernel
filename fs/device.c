/*
 * ------------------------------------------------------------------------
 *   File Name: device.c
 *      Author: Zhao Yanbai
 *              2026-08-31 16:35:02 Monday CST
 * Description: none
 * ------------------------------------------------------------------------
 */


#include <device.h>
#include <system.h>
#include <irq.h>


dev_t alloc_device_id() {

    static dev_t __next_device_id = 100;

    unsigned long flags;
    irq_save(flags);
    dev_t id = __next_device_id;
    __next_device_id++;
    irq_restore(flags);
    return id;
}


static list_head_t __device_list = LIST_HEAD_INIT(__device_list);


int register_device(device_t *device) {
    int ret = 0;

    assert(device != NULL);

    device->id = alloc_device_id();

    unsigned long flags;
    irq_save(flags);
    list_add_tail(&device->list, &__device_list);
    irq_restore(flags);

    return ret;
}



dev_t device_id(device_t *device){
    assert(device != NULL);
    return device->id;
}

device_t *device_from_id(dev_t id) {
    assert(0); // TODO implement
    return NULL;
}