/*
Name: Camille Lopez
Date: 05/03/2026
Description: This program implements a virtual file system.
*/

#include "vfs.h"
#include "fs.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#define MAX_OPEN_FILES 64

typedef struct {
  int used;
  vnode_t *vnode;
  inode_t inode;
  int offset;
  int flags;
} file_desc_t;

vnode_t *fs_root = NULL;
int fs_errno = 0;
FILE *disk;
file_desc_t fd_table[MAX_OPEN_FILES];
vnode_t *fs_cwd = NULL;
mount_entry_t mounts[MAX_MOUNTS];

// read an inode from the inode table by number
void read_inode(int inode_num, inode_t *inode) {
  // prevent memory leaks
  memset(inode, 0, sizeof(inode_t));
  uint32_t block = INODE_TABLE_START + (inode_num / 4);
  uint32_t offset = (inode_num % 4) * sizeof(inode_t);
  fseek(disk, block * BLOCK_SIZE + offset, SEEK_SET);
  fread(inode, sizeof(inode_t), 1, disk);
  return;
}

// write an inode from the inode table by number
void write_inode(int inode_num, inode_t *inode) {
  uint32_t block = INODE_TABLE_START + (inode_num / 4);
  uint32_t offset = (inode_num % 4) * sizeof(inode_t);
  fseek(disk, block * BLOCK_SIZE + offset, SEEK_SET);
  fwrite(inode, sizeof(inode_t), 1, disk);
  // flush all pending data
  fflush(disk);
  return;
}

int alloc_inode() {
  uint8_t bitmap[BLOCK_SIZE];
  fseek(disk, INODE_BITMAP_BLOCK * BLOCK_SIZE, SEEK_SET);
  if (fread(bitmap, BLOCK_SIZE, 1, disk) != 1) {
    fprintf(stderr, "alloc_inode: failed to read inode bitmap.\n");
    return -1;
  }
  for (int i = 0; i < TOTAL_INODES; i++) {
    int byte = i / 8;
    int bit = 7 - (i % 8);
    // check if bit is already set
    if (!(bitmap[byte] & (1 << bit))) {
      // set bit to 1 if unused
      bitmap[byte] |= (1 << bit);
      fseek(disk, INODE_BITMAP_BLOCK * BLOCK_SIZE, SEEK_SET);
      fwrite(bitmap, BLOCK_SIZE, 1, disk);
      return i;
    }
  }
  return -1;
}

int alloc_block() {
  uint8_t bitmap[BLOCK_SIZE];
  fseek(disk, DATA_BITMAP_BLOCK * BLOCK_SIZE, SEEK_SET);
  if (fread(bitmap, BLOCK_SIZE, 1, disk) != 1) {
    fprintf(stderr, "alloc_block: failed to read data bitmap.\n");
    return -1;
  }

  superblock_t sb;
  fseek(disk, SUPERBLOCK_BLOCK * BLOCK_SIZE, SEEK_SET);
  if (fread(&sb, sizeof(superblock_t), 1, disk) != 1) {
    fprintf(stderr, "alloc_block: failed to read superblock.\n");
    return -1;
  }

  int total_data_blocks = sb.total_blocks - DATA_START;

  for (int i = 0; i < total_data_blocks; i++) {
    int byte = i / 8;
    int bit = 7 - (i % 8);
    if (!(bitmap[byte] & (1 << bit))) {
      bitmap[byte] |= (1 << bit);
      fseek(disk, DATA_BITMAP_BLOCK * BLOCK_SIZE, SEEK_SET);
      fwrite(bitmap, BLOCK_SIZE, 1, disk);
      return DATA_START + i;
    }
  }
  return -1;
}

void free_inode(int inode_num) {
  uint8_t bitmap[BLOCK_SIZE];
  fseek(disk, INODE_BITMAP_BLOCK * BLOCK_SIZE, SEEK_SET);
  fread(bitmap, BLOCK_SIZE, 1, disk);

  int byte = inode_num / 8;
  int bit = 7 - (inode_num % 8);
  bitmap[byte] &= ~(1 << bit);
  fseek(disk, INODE_BITMAP_BLOCK * BLOCK_SIZE, SEEK_SET);
  fwrite(bitmap, BLOCK_SIZE, 1, disk);
}

void free_block(int block_num) {
  block_num = block_num - DATA_START;
  uint8_t bitmap[BLOCK_SIZE];
  fseek(disk, DATA_BITMAP_BLOCK * BLOCK_SIZE, SEEK_SET);
  fread(bitmap, BLOCK_SIZE, 1, disk);

  int byte = block_num / 8;
  int bit = 7 - (block_num % 8);
  bitmap[byte] &= ~(1 << bit);
  fseek(disk, DATA_BITMAP_BLOCK * BLOCK_SIZE, SEEK_SET);
  fwrite(bitmap, BLOCK_SIZE, 1, disk);
}

int init_fs(const char *filename) {
  disk = fopen(filename, "r+b");
  if (!disk) {
    perror("Error opening disk");
    return -1;
  }
  inode_t root_inode;
  fseek(disk, INODE_TABLE_START * BLOCK_SIZE, SEEK_SET);
  fread(&root_inode, sizeof(inode_t), 1, disk);

  fs_root = (vnode_t *)malloc(sizeof(vnode_t));
  fs_root->inode = 0;
  fs_root->vnode_number = 0;
  strncpy(fs_root->name, "/", 254);
  fs_root->type = TYPE_DIR;
  fs_root->parent = fs_root;
  fs_root->children = NULL;
  fs_root->next = NULL;
  fs_root->permissions = root_inode.mode;
  return 0;
}

int load_tree(vnode_t *parent) {
  if (parent->children != NULL) {
    return 0;
  }
  // Read parent's inode
  inode_t inode;
  memset(&inode, 0, sizeof(inode_t));
  read_inode(parent->inode, &inode);

  int count = BLOCK_SIZE / sizeof(dir_entry_t);
  vnode_t *prev = NULL;

  for (int b = 0; b < N_DBLOCKS; b++) {
    if (inode.dblocks[b] == 0)
      break;

    uint8_t buf[BLOCK_SIZE];
    memset(buf, 0, BLOCK_SIZE);
    fseek(disk, inode.dblocks[b] * BLOCK_SIZE, SEEK_SET);
    fread(buf, BLOCK_SIZE, 1, disk);
    dir_entry_t *entries = (dir_entry_t *)buf;

    for (int i = 0; i < count; i++) {
      if (entries[i].name[0] == '\0') {
        continue;
      }
      if (strcmp(entries[i].name, ".") == 0) {
        continue;
      }
      if (strcmp(entries[i].name, "..") == 0) {
        continue;
      }
      // Read the entry's node
      inode_t child_inode;
      read_inode(entries[i].inode_num, &child_inode);

      // Build vnode
      vnode_t *child = (vnode_t *)malloc(sizeof(vnode_t));
      child->vnode_number = entries[i].inode_num;
      strncpy(child->name, entries[i].name, 254);
      child->name[254] = '\0';
      child->parent = parent;
      child->permissions = child_inode.mode;
      child->type = entries[i].type;
      child->inode = entries[i].inode_num;
      child->children = NULL;
      child->next = NULL;

      // Add to parent's child list
      if (prev == NULL) {
        parent->children = child;
      } else {
        prev->next = child;
      }
      prev = child;
    }
  }
  return 0;
}

void free_vnode(vnode_t *vn) {
  if (vn == NULL) {
    return;
  }
  vnode_t *child = vn->children;
  while (child != NULL) {
    vnode_t *next = child->next;
    free_vnode(child);
    child = next;
  }
  free(vn);
}
void cleanup_fs() {
  if (disk != NULL) {
    fclose(disk);
    disk = NULL;
  }
  free_vnode(fs_root);
  fs_root = NULL;
}

// find a free fd slot
int alloc_fd() {
  for (int i = 0; i < MAX_OPEN_FILES; i++) {
    if (!fd_table[i].used) {
      return i;
    }
  }
  return -1;
}

// find a vnode child by name in the directory and return it
vnode_t *find_child(vnode_t *parent, const char *name) {
  load_tree(parent);
  vnode_t *child = parent->children;
  while (child != NULL) {
    if (strcmp(child->name, name) == 0) {
      return child;
    }
    child = child->next;
  }
  return NULL;
}

// traverses vnode tree by path
vnode_t *find(vnode_t *root, const char *path) {
  vnode_t *current = root;
  // copies path so original string does not get destroyed
  char *copy = strdup(path);
  char *token = strtok(copy, "/");

  while (token != NULL) {
    if (strcmp(token, ".") == 0) {
      // do nothing
    } else if (strcmp(token, "..") == 0) {
      if (current->parent != NULL && current->parent != current) {
        current = current->parent;
      }
    } else {
      current = find_child(current, token);
      if (current == NULL) {
        free(copy);
        return NULL;
      }
    }
    token = strtok(NULL, "/");
  }
  free(copy);
  return current;
}

// prints the pwd
void print_path(vnode_t *vn) {
  if (vn == fs_root) {
    printf("/");
    return;
  }
  print_path(vn->parent);
  if (vn->parent != fs_root) {
    printf("/");
  }
  printf("%s", vn->name);
}

// add a dir_entry to a directory's data block
int add_dir_entry(vnode_t *parent, const char *name, int inode_num, int type) {
  inode_t parent_node;
  read_inode(parent->inode, &parent_node);

  int count = BLOCK_SIZE / sizeof(dir_entry_t);

  for (int i = 0; i < N_DBLOCKS; i++) {
    // find the block with  entry directories already in it
    if (parent_node.dblocks[i] == 0) {
      continue;
    }
    uint8_t buf[BLOCK_SIZE];
    fseek(disk, parent_node.dblocks[i] * BLOCK_SIZE, SEEK_SET);
    fread(buf, BLOCK_SIZE, 1, disk);
    dir_entry_t *entries = (dir_entry_t *)buf;
    for (int j = 0; j < count; j++) {
      if (entries[j].name[0] == '\0') {
        strncpy(entries[j].name, name, 58);
        entries[j].name[58] = '\0';

        entries[j].type = type;
        entries[j].inode_num = inode_num;

        fseek(disk, parent_node.dblocks[i] * BLOCK_SIZE, SEEK_SET);
        fwrite(buf, BLOCK_SIZE, 1, disk);
        return 0;
      }
    }
  }
  // if no space found, we need to allocate a new block
  for (int k = 0; k < N_DBLOCKS; k++) {
    if (parent_node.dblocks[k] != 0) {
      continue;
    }
    int new_block = alloc_block();
    if (new_block == -1) {
      return -1;
    }
    // Re-read parent inode to avoid stale data if concurrency is possible
    read_inode(parent->inode, &parent_node);
    parent_node.dblocks[k] = new_block;
    write_inode(parent->inode, &parent_node);

    uint8_t buf[BLOCK_SIZE] = {0};

    dir_entry_t *entries = (dir_entry_t *)buf;
    strncpy(entries[0].name, name, 58);
    entries[0].name[58] = '\0';
    entries[0].type = type;
    entries[0].inode_num = inode_num;

    fseek(disk, new_block * BLOCK_SIZE, SEEK_SET);
    fwrite(buf, BLOCK_SIZE, 1, disk);
    break;
  }
  return 0;
}

// decrements free_nodes and free_blocks in superblock
void decrement_superblock() {
  superblock_t sb;
  fseek(disk, SUPERBLOCK_BLOCK * BLOCK_SIZE, SEEK_SET);
  fread(&sb, sizeof(superblock_t), 1, disk);
  sb.free_inodes--;
  sb.free_blocks--;
  fseek(disk, SUPERBLOCK_BLOCK * BLOCK_SIZE, SEEK_SET);
  fwrite(&sb, sizeof(superblock_t), 1, disk);
  fflush(disk);
}

// increments free_nodes and free_blocks in superblock
void increment_superblock() {
  superblock_t sb;
  fseek(disk, SUPERBLOCK_BLOCK * BLOCK_SIZE, SEEK_SET);
  fread(&sb, sizeof(superblock_t), 1, disk);
  sb.free_inodes++;
  sb.free_blocks++;
  fseek(disk, SUPERBLOCK_BLOCK * BLOCK_SIZE, SEEK_SET);
  fwrite(&sb, sizeof(superblock_t), 1, disk);
  fflush(disk);
}

// appends a vnode to a parent's children list
void append_child(vnode_t *parent, vnode_t *child) {
  child->parent = parent;
  child->next = NULL;
  if (parent->children == NULL) {
    parent->children = child;
  } else {
    vnode_t *cur = parent->children;
    while (cur->next != NULL) {
      cur = cur->next;
    }
    cur->next = child;
  }
}

vfd_t f_open(vnode_t *vn, const char *filename, int flags) {
  // validate vn
  if (vn == NULL) {
    fs_errno = EINVAL;
    return -1;
  }

  // filename checks
  if (filename == NULL || strlen(filename) == 0) {
    fs_errno = EINVAL;
    return -1;
  }

  if (strlen(filename) > 58) {
    fs_errno = ENAMETOOLONG;
    return -1;
  }

  for (int i = 0; filename[i] != '\0'; i++) {
    if (filename[i] == '/') {
      fs_errno = EINVAL;
      return -1;
    }
  }

  // validate flags
  int access_mode = flags & (O_RDONLY | O_WRONLY | O_RDWR);
  if (access_mode != O_RDONLY && access_mode != O_WRONLY &&
      access_mode != O_RDWR) {
    fs_errno = EINVAL;
    return -1;
  }

  // find a free fd slot
  int fd = alloc_fd();
  if (fd == -1) {
    fs_errno = ENFILE;
    return -1;
  }
  // search for the file in directory
  vnode_t *child = find_child(vn, filename);
  if (child != NULL) {
    if (flags & O_CREAT) {
      fs_errno = EEXIST;
      return -1;
    }
    if (child->type == TYPE_DIR) {
      fs_errno = EISDIR;
      return -1;
    }

    // check permissions
    inode_t inode;
    read_inode(child->inode, &inode);
    if ((access_mode == O_WRONLY || access_mode == O_RDWR) &&
        !(inode.mode & S_IWUSR)) {
      fs_errno = EACCES;
      return -1;
    }
    // read permissions
    if ((access_mode == O_RDONLY || access_mode == O_RDWR) &&
        !(inode.mode & S_IRUSR)) {
      fs_errno = EACCES;
      return -1;
    }

    // If the file already exists and is a regular file and the access mode
    // allows writing (i.e., is O_RDWR or O_WRONLY) it will be truncated to
    // length 0.
    if ((flags & O_TRUNC) &&
        (access_mode == O_WRONLY || access_mode == O_RDWR)) {
      inode.size = 0;
      write_inode(child->inode, &inode);
    }

    // fill fd slot
    fd_table[fd].used = 1;
    fd_table[fd].vnode = child;
    fd_table[fd].inode = inode;
    fd_table[fd].flags = flags;

    // O_APPEND starts at the end of the file, otherwise start at 0
    if (flags & O_APPEND) {
      fd_table[fd].offset = inode.size;
    } else {
      fd_table[fd].offset = 0;
    }
  } else {
    // file does not exist
    if (!(flags & O_CREAT)) {
      fs_errno = ENOENT;
      return -1;
    }
    if (vn->type != TYPE_DIR) {
      fs_errno = ENOTDIR;
      return -1;
    }

    // allocate inode and block for new file
    int new_inode_num = alloc_inode();
    if (new_inode_num < 0) {
      fs_errno = ENOSPC;
      return -1;
    }

    int new_block_num = alloc_block();
    if (new_block_num < 0) {
      free_inode(new_inode_num);
      fs_errno = ENOSPC;
      return -1;
    }

    // write new inode
    inode_t new_inode;
    memset(&new_inode, 0, sizeof(inode_t));
    new_inode.mode = S_IRUSR | S_IWUSR;
    new_inode.uid = (uint32_t)getuid();
    new_inode.gid = (uint32_t)getgid();
    new_inode.nlink = 1;
    new_inode.size = 0;
    new_inode.dblocks[0] = new_block_num;
    new_inode.ctime = (uint32_t)time(NULL);
    new_inode.atime = (uint32_t)time(NULL);
    new_inode.mtime = (uint32_t)time(NULL);
    write_inode(new_inode_num, &new_inode);

    // add entry to parent directory
    add_dir_entry(vn, filename, new_inode_num, TYPE_FILE);

    // update superblock
    decrement_superblock();

    // add to vnode tree
    vnode_t *new_vnode = (vnode_t *)malloc(sizeof(vnode_t));
    memset(new_vnode, 0, sizeof(vnode_t));
    new_vnode->vnode_number = new_inode_num;
    strncpy(new_vnode->name, filename, 254);
    new_vnode->name[254] = '\0';
    new_vnode->parent = vn;
    new_vnode->permissions = new_inode.mode;
    new_vnode->type = TYPE_FILE;
    new_vnode->inode = new_inode_num;
    new_vnode->children = NULL;
    new_vnode->next = NULL;

    // add to parent's child list
    append_child(vn, new_vnode);

    fd_table[fd].used = 1;
    fd_table[fd].vnode = new_vnode;
    fd_table[fd].inode = new_inode;
    fd_table[fd].flags = flags;
    fd_table[fd].offset = 0;
  }
  return fd;
}

size_t f_read(vnode_t *vn, void *data, size_t size, int num, vfd_t fd) {

  if (vn == NULL) {
    fs_errno = EINVAL;
    return -1;
  }

  if (data == NULL) {
    fs_errno = EINVAL;
    return -1;
  }

  if (fd < 0 || fd >= MAX_OPEN_FILES) {
    fs_errno = EBADF;
    return -1;
  }

  if (!fd_table[fd].used) {
    fs_errno = EBADF;
    return -1;
  }

  if (fd_table[fd].vnode->type == TYPE_DIR) {
    fs_errno = EISDIR;
    return -1;
  }

  int access_mode = fd_table[fd].flags & (O_RDONLY | O_WRONLY | O_RDWR);

  if (access_mode == O_WRONLY) {
    fs_errno = EPERM;
    return -1;
  }
  size_t total_size = size * num;
  int remaining = fd_table[fd].inode.size - fd_table[fd].offset;

  if (remaining <= 0) {
    return 0;
  }

  if ((int)total_size > remaining) {
    total_size = remaining;
  }

  // read the data in the disk
  fseek(disk, fd_table[fd].inode.dblocks[0] * BLOCK_SIZE + fd_table[fd].offset,
        SEEK_SET);
  fread(data, total_size, 1, disk);
  fd_table[fd].offset += total_size;
  fd_table[fd].inode.atime = (uint32_t)time(NULL);
  write_inode(fd_table[fd].vnode->inode, &fd_table[fd].inode);
  return total_size;
}

size_t f_write(vnode_t *vn, void *data, size_t size, vfd_t fd) {
  if (vn == NULL) {
    fs_errno = EINVAL;
    return -1;
  }

  if (fd < 0 || fd >= MAX_OPEN_FILES) {
    fs_errno = EBADF;
    return -1;
  }
  if (!fd_table[fd].used) {
    fs_errno = EBADF;
    return -1;
  }

  if (fd_table[fd].vnode->type == TYPE_DIR) {
    fs_errno = EISDIR;
    return -1;
  }

  int access_mode = fd_table[fd].flags & (O_RDONLY | O_WRONLY | O_RDWR);

  if (access_mode == O_RDONLY) {
    fs_errno = EPERM;
    return -1;
  }

  int space = BLOCK_SIZE - fd_table[fd].offset;
  if ((int)size > space) {
    size = space;
  }
  if (size == 0) {
    fs_errno = EFBIG;
    return -1;
  }
  // write the data to the disk
  fseek(disk, fd_table[fd].inode.dblocks[0] * BLOCK_SIZE + fd_table[fd].offset,
        SEEK_SET);
  fwrite(data, size, 1, disk);
  fflush(disk);

  fd_table[fd].offset += size;
  if (fd_table[fd].offset > (int)fd_table[fd].inode.size) {
    fd_table[fd].inode.size = fd_table[fd].offset;
  }
  fd_table[fd].inode.mtime = (uint32_t)time(NULL);
  fd_table[fd].inode.ctime = (uint32_t)time(NULL);
  write_inode(fd_table[fd].vnode->inode, &fd_table[fd].inode);
  fflush(disk);

  return size;
}

int f_close(vnode_t *vn, vfd_t fd) {
  // validate vn
  if (vn == NULL) {
    fs_errno = EINVAL;
    return -1;
  }

  if (fd < 0 || fd >= MAX_OPEN_FILES) {
    fs_errno = EBADF;
    return -1;
  }
  if (!fd_table[fd].used) {
    fs_errno = EBADF;
    return -1;
  }
  if (fd_table[fd].vnode->type == TYPE_DIR) {
    fs_errno = EISDIR;
    return -1;
  }
  // write inode back to disk
  write_inode(fd_table[fd].vnode->inode, &fd_table[fd].inode);

  // free the slot
  fd_table[fd].used = 0;
  return 0;
}

int f_seek(vnode_t *vn, vfd_t fd, off_t offset, int whence) {

  if (vn == NULL) {
    fs_errno = EINVAL;
    return -1;
  }

  if (fd < 0 || fd >= MAX_OPEN_FILES) {
    fs_errno = EBADF;
    return -1;
  }

  if (!fd_table[fd].used) {
    fs_errno = EBADF;
    return -1;
  }

  if (fd_table[fd].vnode->type == TYPE_DIR) {
    fs_errno = EISDIR;
    return -1;
  }

  if (whence != SEEK_SET && whence != SEEK_CUR && whence != SEEK_END) {
    fs_errno = EINVAL;
    return -1;
  }
  if (whence == SEEK_SET) {
    fd_table[fd].offset = offset;
  } else if (whence == SEEK_CUR) {
    fd_table[fd].offset = fd_table[fd].offset + offset;
  } else if (whence == SEEK_END) {
    fd_table[fd].offset = fd_table[fd].inode.size + offset;
  }
  return fd_table[fd].offset;
}

int f_stat(vnode_t *vn, vfd_t fd, vstat_t *stats) {
  // validate vn
  if (vn == NULL) {
    fs_errno = EINVAL;
    return -1;
  }

  // validate stats
  if (stats == NULL) {
    fs_errno = EINVAL;
    return -1;
  }
  inode_t inode;
  read_inode(vn->inode, &inode);

  stats->st_blocks = (inode.size + BLOCK_SIZE - 1) / BLOCK_SIZE;
  stats->st_inode = vn->inode;
  stats->st_perms = inode.mode;
  stats->st_size = inode.size;
  stats->st_type = vn->type;

  return 0;
}

int f_remove(vnode_t *vn, vfd_t fd) {

  // validate vn
  if (vn == NULL) {
    fs_errno = EINVAL;
    return -1;
  }

  // fd is not a valid file descriptor
  if (fd < -1) {
    fs_errno = EBADF;
    return -1;
  }
  if (fd >= 0 && (fd >= MAX_OPEN_FILES || !fd_table[fd].used)) {
    fs_errno = EBADF;
    return -1;
  }

  // if the vnode refers to a directory
  if (vn->type == TYPE_DIR) {
    fs_errno = EISDIR;
    return -1;
  }

  if (fd >= 0 && fd_table[fd].used) {
    f_close(vn, fd);
  }
  inode_t inode;
  read_inode(vn->inode, &inode);

  free_inode(vn->inode);

  vnode_t *parent = vn->parent;
  for (int i = 0; i < N_DBLOCKS; i++) {
    if (inode.dblocks[i] == 0) {
      break;
    }
    free_block(inode.dblocks[i]);
  }
  inode_t parent_inode;
  read_inode(parent->inode, &parent_inode);

  uint8_t buf[BLOCK_SIZE];
  int count = BLOCK_SIZE / sizeof(dir_entry_t);
  for (int b = 0; b < N_DBLOCKS; b++) {
    if (parent_inode.dblocks[b] == 0) {
      break;
    }
    memset(buf, 0, BLOCK_SIZE);
    fseek(disk, parent_inode.dblocks[b] * BLOCK_SIZE, SEEK_SET);
    fread(buf, BLOCK_SIZE, 1, disk);
    dir_entry_t *entries = (dir_entry_t *)buf;
    int found = 0;
    for (int i = 0; i < count; i++) {
      if (strcmp(entries[i].name, vn->name) == 0) {
        memset(&entries[i], 0, sizeof(dir_entry_t));
        found = 1;
        break;
      }
    }
    if (found) {
      fseek(disk, parent_inode.dblocks[b] * BLOCK_SIZE, SEEK_SET);
      fwrite(buf, BLOCK_SIZE, 1, disk);
      break;
    }
  }

  if (parent->children == vn) {
    parent->children = vn->next;
  } else {
    vnode_t *cur = parent->children;
    while (cur != NULL && cur->next != vn) {
      cur = cur->next;
    }
    if (cur != NULL) {
      cur->next = vn->next;
    }
  }

  free(vn);
  increment_superblock();
  return 0;
}
// open directories
vnode_t *dir_table[64] = {NULL};
vnode_t *dir_positions[64] = {NULL};
int dir_states[64] = {0}; // 0=., 1=.., 2=children

vfd_t f_opendir(vnode_t *vn) {
  if (vn == NULL) {
    fs_errno = EINVAL;
    return -1;
  }
  if (vn->type != TYPE_DIR) {
    fs_errno = ENOTDIR;
    return -1;
  }

  load_tree(vn);
  for (int i = 0; i < 64; i++) {
    if (dir_table[i] == NULL) {
      dir_table[i] = vn;
      dir_states[i] = 0;
      return i;
    }
  }
  fs_errno = ENFILE;
  return -1;
}

vdir_t *f_readdir(vnode_t *vn, vfd_t fd) {
  //  vnode is null
  if (vn == NULL) {
    fs_errno = EINVAL;
    return (vdir_t *)-1;
  }
  // not a directory
  if (vn->type != TYPE_DIR) {
    fs_errno = ENOTDIR;
    return (vdir_t *)-1;
  }
  // fd out of range or slot not open
  if (fd < 0 || fd >= 64 || dir_table[fd] == NULL) {
    fs_errno = EBADF;
    return (vdir_t *)-1;
  }
  vnode_t *dir = dir_table[fd];

  if (dir_states[fd] == 0) {
    vdir_t *entry = (vdir_t *)malloc(sizeof(vdir_t));
    entry->inode_num = dir->inode;
    strncpy(entry->filename, ".", 58);
    entry->filename[58] = '\0';
    entry->type = TYPE_DIR;
    entry->valid = 1;
    dir_states[fd] = 1;
    return entry;
  }
  if (dir_states[fd] == 1) {
    vnode_t *par;
    if (dir->parent) {
      par = dir->parent;
    } else {
      par = dir;
    }
    vdir_t *entry = (vdir_t *)malloc(sizeof(vdir_t));
    entry->inode_num = par->inode;
    strncpy(entry->filename, "..", 58);
    entry->filename[58] = '\0';
    entry->type = TYPE_DIR;
    entry->valid = 1;
    dir_states[fd] = 2;
    dir_positions[fd] = dir->children;
    return entry;
  }

  vnode_t *current = dir_positions[fd];
  if (current == NULL) {
    return NULL;
  }
  vdir_t *entry = (vdir_t *)malloc(sizeof(vdir_t));
  entry->inode_num = current->inode;
  strncpy(entry->filename, current->name, 58);
  entry->filename[58] = '\0';
  entry->type = current->type;
  entry->valid = 1;
  dir_positions[fd] = current->next;
  return entry;
}

int f_closedir(vnode_t *vn, int fd) {
  if (vn == NULL) {
    fs_errno = EINVAL;
    return -1;
  }
  if (vn->type != TYPE_DIR) {
    fs_errno = ENOTDIR;
    return -1;
  }
  if (fd < 0 || fd >= MAX_OPEN_FILES) {
    fs_errno = EBADF;
    return -1;
  }
  if (dir_table[fd] == NULL) {
    fs_errno = ENOTDIR;
    return -1;
  }
  dir_table[fd] = NULL;
  dir_positions[fd] = NULL;
  dir_states[fd] = 0;
  return 0;
}

int f_mkdir(vnode_t *vn, const char *path) {
  if (vn == NULL) {
    fs_errno = EINVAL;
    return -1;
  }
  if (vn->type != TYPE_DIR) {
    fs_errno = ENOTDIR;
    return -1;
  }
  if (path == NULL || path[0] == '\0') {
    fs_errno = EINVAL;
    return -1;
  }
  for (int i = 0; path[i] != '\0'; i++) {
    if (path[i] == '/') {
      fs_errno = EINVAL;
      return -1;
    }
  }
  if (strlen(path) > 58) {
    fs_errno = ENAMETOOLONG;
    return -1;
  }
  if (find_child(vn, path) != NULL) {
    fs_errno = EEXIST;
    return -1;
  }

  int new_inode_num = alloc_inode();
  if (new_inode_num < 0) {
    fs_errno = ENOSPC;
    return -1;
  }
  int new_block_num = alloc_block();
  if (new_block_num < 0) {
    free_inode(new_inode_num);
    fs_errno = ENOSPC;
    return -1;
  }

  inode_t new_inode;
  memset(&new_inode, 0, sizeof(inode_t));
  new_inode.mode = S_IRUSR | S_IWUSR | S_IXUSR;
  new_inode.uid = (uint32_t)getuid();
  new_inode.gid = (uint32_t)getgid();
  new_inode.nlink = 2;
  new_inode.size = 2 * sizeof(dir_entry_t);
  new_inode.dblocks[0] = new_block_num;
  new_inode.ctime = (uint32_t)time(NULL);
  new_inode.atime = (uint32_t)time(NULL);
  new_inode.mtime = (uint32_t)time(NULL);
  write_inode(new_inode_num, &new_inode);

  dir_entry_t entries[ENTRIES_PER_BLOCK];
  memset(entries, 0, sizeof(entries));
  strncpy(entries[0].name, ".", 59);
  entries[0].type = TYPE_DIR;
  entries[0].inode_num = new_inode_num;
  strncpy(entries[1].name, "..", 59);
  entries[1].type = TYPE_DIR;
  entries[1].inode_num = vn->inode;
  fseek(disk, new_block_num * BLOCK_SIZE, SEEK_SET);
  fwrite(entries, BLOCK_SIZE, 1, disk);

  if (add_dir_entry(vn, path, new_inode_num, TYPE_DIR) < 0) {
    fs_errno = ENOSPC;
    return -1;
  }

  decrement_superblock();

  vnode_t *new_vnode = (vnode_t *)malloc(sizeof(vnode_t));
  memset(new_vnode, 0, sizeof(vnode_t));
  new_vnode->vnode_number = new_inode_num;
  strncpy(new_vnode->name, path, 254);
  new_vnode->name[254] = '\0';
  new_vnode->parent = vn;
  new_vnode->permissions = new_inode.mode;
  new_vnode->type = TYPE_DIR;
  new_vnode->inode = new_inode_num;
  new_vnode->children = NULL;
  new_vnode->next = NULL;

  append_child(vn, new_vnode);

  return 0;
}

int f_rmdir(vnode_t *vn, const char *path) {
  // validate vn
  if (vn == NULL) {
    fs_errno = EINVAL;
    return -1;
  }

  // if the vnode refers to a file
  if (vn->type != TYPE_DIR) {
    fs_errno = ENOTDIR;
    return -1;
  }

  if (path == NULL) {
    fs_errno = ENOENT;
    return -1;
  }

  vnode_t *directory = find_child(vn, path);
  if (directory == NULL) {
    fs_errno = ENOENT;
    return -1;
  }
  if (directory->type != TYPE_DIR) {
    fs_errno = ENOTDIR;
    return -1;
  }
  load_tree(directory);
  vnode_t *cur = directory->children;
  while (cur != NULL) {
    vnode_t *next = cur->next;
    if (cur->type == TYPE_FILE) {
      f_remove(cur, -1);
    } else if (cur->type == TYPE_DIR) {
      f_rmdir(directory, cur->name);
    }
    cur = next;
  }

  inode_t inode;
  read_inode(directory->inode, &inode);

  free_inode(directory->inode);

  for (int i = 0; i < N_DBLOCKS; i++) {
    if (inode.dblocks[i] == 0) {
      break;
    }
    free_block(inode.dblocks[i]);
  }
  inode_t parent_inode;
  read_inode(vn->inode, &parent_inode);

  uint8_t buf[BLOCK_SIZE];
  int count = BLOCK_SIZE / sizeof(dir_entry_t);
  for (int b = 0; b < N_DBLOCKS; b++) {
    if (parent_inode.dblocks[b] == 0) {
      break;
    }
    memset(buf, 0, BLOCK_SIZE);
    fseek(disk, parent_inode.dblocks[b] * BLOCK_SIZE, SEEK_SET);
    fread(buf, BLOCK_SIZE, 1, disk);
    dir_entry_t *entries = (dir_entry_t *)buf;
    int found = 0;
    for (int i = 0; i < count; i++) {
      if (strcmp(entries[i].name, directory->name) == 0) {
        memset(&entries[i], 0, sizeof(dir_entry_t));
        found = 1;
        break;
      }
    }
    if (found) {
      fseek(disk, parent_inode.dblocks[b] * BLOCK_SIZE, SEEK_SET);
      fwrite(buf, BLOCK_SIZE, 1, disk);
      break;
    }
  }

  if (vn->children == directory) {
    vn->children = directory->next;
  } else {
    vnode_t *cur = vn->children;
    while (cur != NULL && cur->next != directory) {
      cur = cur->next;
    }
    if (cur != NULL) {
      cur->next = directory->next;
    }
  }
  free(directory);
  increment_superblock();
  return 0;
}

int f_mount(vnode_t *vn, const char *sourcefile, const char *path) {
  if (vn == NULL) {
    fs_errno = EINVAL;
    return -1;
  }
  if (vn->type != TYPE_DIR) {
    fs_errno = ENOTDIR;
    return -1;
  }
  if (path == NULL || strlen(path) > 58) {
    fs_errno = ENAMETOOLONG;
    return -1;
  }
  if (sourcefile == NULL || access(sourcefile, F_OK) != 0) {
    fs_errno = ENOENT;
    return -1;
  }

  // find free mount slot
  int slot = -1;
  for (int i = 0; i < MAX_MOUNTS; i++) {
    if (mounts[i].mount_disk == NULL) {
      slot = i;
      break;
    }
  }
  if (slot == -1) {
    fs_errno = ENFILE;
    return -1;
  }

  // open the disk
  FILE *mdisk = fopen(sourcefile, "r+b");
  if (!mdisk) {
    fs_errno = ENOENT;
    return -1;
  }

  // validate magic number
  superblock_t sb;
  fseek(mdisk, SUPERBLOCK_BLOCK * BLOCK_SIZE, SEEK_SET);
  fread(&sb, sizeof(superblock_t), 1, mdisk);
  
  // create mount point directory if it doesn't exist
  vnode_t *mount_vn = find_child(vn, path);
  if (mount_vn == NULL) {
    f_mkdir(vn, path);
    mount_vn = find_child(vn, path);
  }

  // save current disk, switch to mounted disk temporarily
  FILE *saved_disk = disk;
  disk = mdisk;

  // read root inode of mounted fs
  inode_t root_inode;
  fseek(mdisk, INODE_TABLE_START * BLOCK_SIZE, SEEK_SET);
  fread(&root_inode, sizeof(inode_t), 1, mdisk);

  // build root vnode for mounted fs
  vnode_t *mroot = (vnode_t *)malloc(sizeof(vnode_t));
  memset(mroot, 0, sizeof(vnode_t));
  mroot->inode = 0;
  mroot->vnode_number = 0;
  strncpy(mroot->name, path, 254);
  mroot->type = TYPE_DIR;
  mroot->parent = vn;
  mroot->children = NULL;
  mroot->next = NULL;
  mroot->permissions = root_inode.mode;

  // restore disk
  disk = saved_disk;

  // store mount entry
  mounts[slot].mount_disk = mdisk;
  mounts[slot].mount_point = mount_vn;
  mounts[slot].root = mroot;
  strncpy(mounts[slot].path, path, 254);

  // replace mount point children with mounted fs root
  mount_vn->children = mroot->children;

  fflush(mdisk);
  return 0;
}

int f_unmount(vnode_t *vn, const char *path) {
  if (vn == NULL) {
    fs_errno = EINVAL;
    return -1;
  }
  if (vn->type != TYPE_DIR) {
    fs_errno = ENOTDIR;
    return -1;
  }
  if (path == NULL) {
    fs_errno = EINVAL;
    return -1;
  }

  // find the mount
  int slot = -1;
  for (int i = 0; i < MAX_MOUNTS; i++) {
    if (mounts[i].mount_disk != NULL && strcmp(mounts[i].path, path) == 0) {
      slot = i;
      break;
    }
  }
  if (slot == -1) {
    fs_errno = ENOENT;
    return -1;
  }

  // close the mounted disk
  fflush(mounts[slot].mount_disk);
  fclose(mounts[slot].mount_disk);
  mounts[slot].mount_disk = NULL;

  // restore mount point
  mounts[slot].mount_point->children = NULL;

  // free mounted root vnode
  free_vnode(mounts[slot].root);
  mounts[slot].root = NULL;
  mounts[slot].mount_point = NULL;
  memset(mounts[slot].path, 0, 255);

  return 0;
}
