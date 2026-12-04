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

// 通过挂载点目录的 path_t 也就是 {mount, dentry}计算hash
// 就可以得到所有挂载在该目录上的挂载描述符 mount
mount_t** mount_hash_table = 0;
int mount_hash_table_size = 0;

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

mount_t* vfs_kernel_mount(fs_type_t* type, int flags, const char* name, void* data) {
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

    // if (type->flags & FS_TYPE_NODEV) {
    // }

    return mnt;
}

unsigned long mount_table_hash(mount_t* mnt, dentry_t* dentry) {
    unsigned long h = (unsigned long)mnt / 5;
    h += 1;
    h += (unsigned long)dentry / 5;
    h = h + (h >> 9);
    return h & (mount_hash_table_size - 1);
}

void add_mount_to_hash_table(mount_t* mnt) {
    unsigned long hash = mount_table_hash(mnt->mnt_parent, mnt->mnt_point);

    uint32_t eflags;
    irq_save(eflags);

    mount_t** p = mount_hash_table + hash;

    mnt->hash_next = *p;

    *p = mnt;

    irq_restore(eflags);
}

void init_mount() {
    mount_kmem_cache = kmem_cache_create("mount", sizeof(mount_t), 4);
    if (0 == mount_kmem_cache) {
        panic("create mount kmem cache failed");
    }

    mount_hash_table = (mount_t**)page2va(alloc_one_page(0));
    memset(mount_hash_table, 0, PAGE_SIZE);

    mount_hash_table_size = PAGE_SIZE / sizeof(mount_t*);

    assert(mount_hash_table_size != 0);

    // mount_hash_table_size 应该是2的n次方的数
    int bit1_cnt = 0;
    for (int i = 0; i < sizeof(mount_hash_table_size) * 8; i++) {
        if (mount_hash_table_size & (1 << i)) {
            bit1_cnt++;
        }
    }
    assert(bit1_cnt == 1);
}

void mount_root() {
    fs_type_t* type = vfs_find_filesystem("ramfs");
    assert(type != NULL);

    mount_t* mnt = vfs_kernel_mount(type, 0, "ramfs", NULL);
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