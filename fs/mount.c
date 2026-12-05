/*
 * ------------------------------------------------------------------------
 *   File Name: mount.c
 *      Author: Zhao Yanbai
 *              2024-08-30 21:40:57 Friday CST
 * Description: none
 * ------------------------------------------------------------------------
 */

#include "mount.h"

#include "irq.h"
#include "mm.h"
#include "string.h"
#include "system.h"
#include "task.h"

kmem_cache_t* mount_kmem_cache = 0;

static list_head_t g_mounts = LIST_HEAD_INIT(g_mounts);

mount_t* alloc_mount(const char* name) {
    mount_t* mnt = 0;

    mnt = (mount_t*)kmem_cache_zalloc(mount_kmem_cache, 0);

    if (0 == mnt) {
        panic("no mem alloc for mount: %s", name);
        return 0;
    }

    INIT_LIST_HEAD(&mnt->mnt_list);
    strncpy(mnt->mnt_devname, name, MAX_VFSMNT_NAME_LEN);

    assert(mnt->hash_next == 0);

    return mnt;
}

mount_t* vfs_create_mount(fs_type_t* type, int flags, const char* name, void* data) {
    int ret = 0;
    mount_t* mnt = 0;

    assert(0 != type);

    mnt = alloc_mount(name);

    ret = type->mount(type, flags, name, data, &mnt->mnt_root);

    assert(ret == 0);

    mnt->mnt_sb = mnt->mnt_root->d_sb;

    assert(mnt->mnt_sb != 0);
    assert(mnt->mnt_root != 0);

    mnt->mnt_point = mnt->mnt_root;
    mnt->mnt_parent = mnt;

    list_add(&mnt->mnt_list, &g_mounts);

    return mnt;
}

void init_mount() {
    mount_kmem_cache = kmem_cache_create("mount", sizeof(mount_t), 4);
    if (0 == mount_kmem_cache) {
        panic("create mount kmem cache failed");
    }
}

void mount_root() {
    fs_type_t* type = vfs_find_filesystem("ramfs");
    assert(type != NULL);

    mount_t* mnt = vfs_create_mount(type, 0, "ramfs", NULL);
    assert(mnt != NULL);

    assert(mnt->mnt_root != NULL);

    current->root.mnt = mnt;
    current->root.dentry = mnt->mnt_root;
    current->pwd.mnt = mnt;
    current->pwd.dentry = mnt->mnt_root;
}

// 1. 分配或找到一个superblock
// 2. 调用具体文件系统的 init_sb 回调函数初始化 superblock
// 3. 返回 superblock 的 root dentry

int mount_nodev(fs_type_t* fs_type, int flags, void* data, init_sb_cb_t init_sb, dentry_t** dentry) {
    int ret = 0;

    assert(fs_type != NULL);
    assert(init_sb != NULL);

    superblock_t* sb = 0;

    ret = find_or_create_sb(fs_type, NULL, set_sb_nodev, NULL, &sb);
    if (0 != ret) {
        return ret;
    }

    assert(sb != NULL);

    ret = init_sb(sb, data);
    if (0 != ret) {
        return ret;
    }

    *dentry = sb->sb_root;

    return ret;
}

int mount_bdev(fs_type_t* type, int flags, block_device_t* bdev, dentry_t** dentry) {
    int ret = 0;

    return ret;
}