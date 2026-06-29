#ifndef vfs_H_
#define vfs_H_

#include "fs.h"
#include <stdio.h>
#include <unistd.h>

typedef int vfd_t;

typedef struct vnode {
  int vnode_number;
  char name[255];
  struct vnode *parent;
  struct vnode *children;
  struct vnode *next;
  int permissions;
  int type;
  union {
    struct { // Inode FS attributes here
      int inode;
    };
    struct { // FAT FS attributes here
      int fat_ptr;
    };
  };
} vnode_t;

typedef struct vstat {
  int st_type;   // file or directory
  int st_inode;  // inode corresponding to file
  int st_perms;  // permission mode of the file
  int st_size;   // filesize
  int st_blocks; // number of blocks given to the file
} vstat_t;

typedef struct vdir {
  int inode_num;
  char filename[59];
  int type;
  int valid; // 1 =  valid entry,  0 = end of directory
} vdir_t;

// mounted file systems table
typedef struct {
  char path[255];       // where it's mounted in the tree
  vnode_t *mount_point; // vnode where it's mounted
  FILE *mount_disk;     // disk file for this fs
  vnode_t *root;        // root of mounted fs
} mount_entry_t;

#define MAX_MOUNTS 8
extern mount_entry_t mounts[MAX_MOUNTS];

extern vnode_t *fs_cwd;

int load_tree(vnode_t *parent);
int init_fs(const char *filename);
void cleanup_fs();
void read_inode(int inode_num, inode_t *inode);
void write_inode(int inode_num, inode_t *inode);
vnode_t *find_child(vnode_t *parent, const char *name);
void print_path(vnode_t *vn);
vnode_t *find(vnode_t *root, const char *path);
vfd_t f_open(vnode_t *vn, const char *filename, int flags);
size_t f_read(vnode_t *vn, void *data, size_t size, int num, vfd_t fd);
size_t f_write(vnode_t *vn, void *data, size_t size, vfd_t fd);
int f_close(vnode_t *vn, vfd_t fd);
int f_seek(vnode_t *vn, vfd_t fd, off_t offset, int whence);
int f_stat(vnode_t *vn, vfd_t fd, vstat_t *stats);
int f_remove(vnode_t *vn, vfd_t fd);
vfd_t f_opendir(vnode_t *vn);
vdir_t *f_readdir(vnode_t *vn, vfd_t fd);
int f_closedir(vnode_t *vn, vfd_t fd);
int f_mkdir(vnode_t *vn, const char *path);
int f_rmdir(vnode_t *vn, const char *path);
int f_mount(vnode_t *vn, const char *sourcefile, const char *path);
int f_unmount(vnode_t *vn, const char *path);

extern vnode_t *fs_root;
extern int fs_errno;
extern FILE *disk;

#endif
