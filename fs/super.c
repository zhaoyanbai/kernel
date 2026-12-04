/*
 * ------------------------------------------------------------------------
 *   File Name: super.c
 *      Author: Zhao Yanbai
 *              2024-08-30 21:38:05 Friday CST
 * Description: none
 * ------------------------------------------------------------------------
 */

#include "errno.h"
#include "fs.h"
#include "irq.h"
#include "list.h"
#include "mm.h"

LIST_HEAD(g_superblocks);

static superblock_t* alloc_super(fs_type_t* type) {
    superblock_t* s;
    s = (superblock_t*)kzalloc(sizeof(superblock_t), 0);
    if (0 == s) {
        panic("alloc superblock for %s", type->name);
        return s;
    }

    static sb_operations_t default_sb_ops;

    s->sb_ops = &default_sb_ops;
    INIT_LIST_HEAD(&s->sb_list);
    INIT_LIST_HEAD(&s->sb_instance);

    return s;
}

int set_sb_nodev(superblock_t* s, void* data) {
    s->sb_bdev = NULL;
    return 0;
}

int find_or_create_sb(fs_type_t* fs_type,                     //
                      int (*match_sb)(superblock_t*, void*),  //
                      int (*setup_sb)(superblock_t*, void*),  //
                      void* data,                             //
                      superblock_t** sb                       // OUT
) {
    int ret = 0;

    superblock_t* s = NULL;

    ENTER_CRITICAL_ZONE();
    list_head_t* pos = NULL;
    list_for_each(pos, &g_superblocks) {
        s = list_entry(pos, superblock_t, sb_list);

        if (match_sb != NULL) {
            if (match_sb(s, data) == 0) {
                // match
                *sb = s;
                return 0;
            } else {
                // not match
                continue;
            }
        }
    }
    LEAVE_CRITICAL_ZONE();

    assert(s == NULL);

    s = alloc_super(fs_type);
    if (s == NULL) {
        return ENOMEM;
    }

    if (setup_sb != NULL) {
        ret = setup_sb(s, data);
    }

    if (0 == ret) {
        *sb = s;

        ENTER_CRITICAL_ZONE();
        list_add_tail(&s->sb_list, &g_superblocks);
        LEAVE_CRITICAL_ZONE();
    }

    return ret;
}
