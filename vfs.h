#ifndef vfs_H_
#define vfs_H_

#include <unistd.h>

typedef int vfd_t; 

typedef struct vnode {
  int vnode_number;
  char name[255];
  struct vnode *parent;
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
  int st_type; // file or directory
  int st_inode; // inode corresponding to file
  int st_perms; // permission mode of the file
  int st_size; // filesize
  int st_blocks; // number of blocks given to the file
} vstat_t;

typedef struct vdir {
  // your data structure here
} vdir_t;

vfd_t f_open(vnode_t *vn, const char *filename, int flags);
size_t f_read(vnode_t *vn, void *data, size_t size, int num, vfd_t fd);
size_t f_write(vnode_t *vn, void *data, size_t size, vfd_t fd);
int f_close(vnode_t *vn, vfd_t fd);
int f_seek(vnode_t *vn, vfd_t fd, off_t offset, int whence);
int f_stat(vnode_t *vn, vfd_t fd, vstat_t* stats);
int f_remove(vnode_t *vn, vfd_t fd);
vfd_t f_opendir(vnode_t *vn);
vdir_t* f_readdir(vnode_t *vn, vfd_t fd);
int f_closedir(vnode_t *vn, vfd_t fd); 
int f_mkdir(vnode_t *vn, const char* path); 
int f_rmdir(vnode_t *vn, const char* path); 
int f_mount(vnode_t *vn, const char* sourcefile, const char* path); 
int f_unmount(vnode_t *vn, const char* path); 

extern vnode_t* fs_root;
extern int fs_errno;

#endif
