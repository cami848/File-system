#include <stdlib.h>
#include "vfs.h"

vnode_t* fs_root = NULL;
int fs_errno = 0;

vfd_t f_open(vnode_t *vn, const char *filename, int flags)
{
  return -1;
}

size_t f_read(vnode_t *vn, void *data, size_t size, int num, vfd_t fd)
{
  return -1;
}

size_t f_write(vnode_t *vn, void *data, size_t size, vfd_t fd)
{
  return -1;
}

int f_close(vnode_t *vn, vfd_t fd)
{
  return -1;
}

int f_seek(vnode_t *vn, vfd_t fd, off_t offset, int whence)
{
  return -1;
}

int f_stat(vnode_t *vn, vfd_t fd, vstat_t* stats)
{
  return -1;
}

int f_remove(vnode_t *vn, vfd_t fd)
{
  return -1;
}

vfd_t f_opendir(vnode_t *vn)
{
  return -1;
}

vdir_t* f_readdir(vnode_t *vn, vfd_t fd)
{
  return NULL;
}

int f_closedir(vnode_t *vn, int fd)
{
  return -1;
}
 
int f_mkdir(vnode_t *vn, const char* path)
{
  return -1;
}
 
int f_rmdir(vnode_t *vn, const char* path)
{
  return -1;
}
 
int f_mount(vnode_t *vn, const char* sourcefile, const char* path)
{
  return -1;
}
 
int f_unmount(vnode_t *vn, const char* path)
{
  return -1;
}
 

