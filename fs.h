#pragma once
#include <stdint.h>

#define BLOCK_SIZE 512
#define N_DBLOCKS 10
#define N_IBLOCKS 4

#define SUPERBLOCK_BLOCK 0
#define INODE_BITMAP_BLOCK 1
#define DATA_BITMAP_BLOCK 2
#define INODE_TABLE_START 3
#define INODE_TABLE_BLOCKS 16
#define DATA_START 19
#define TOTAL_INODES 64

#define TYPE_DIR 1
#define TYPE_FILE 2

#define ENTRIES_PER_BLOCK (BLOCK_SIZE/ sizeof(dir_entry_t))

typedef struct {
  uint32_t block_size;
  uint32_t inode_bitmap_start;
  uint32_t data_bitmap_start;
  uint32_t inode_table_start;
  uint32_t num_inodes;
  uint32_t data_start;
  uint32_t free_inodes;
  uint32_t free_blocks;
  uint32_t log_start;
  uint32_t last_dump;
  uint32_t last_write;
  uint32_t total_blocks;
  uint32_t mount_count;
} superblock_t;

typedef struct {
  uint32_t mode;               /* file type and permission */
  uint32_t next_inode;         /* index of next free inode */
  uint32_t nlink;              /* number of links to this file */
  uint32_t size;               /* number of bytes in file */
  uint32_t uid;                /* owner’s user ID */
  uint32_t gid;                /* owner’s group ID */
  uint32_t ctime;              /* change time */
  uint32_t mtime;              /* modification time */
  uint32_t atime;              /* access time */
  uint32_t dblocks[N_DBLOCKS]; /* pointers to data blocks */
  uint32_t iblocks[N_IBLOCKS]; /* pointers to indirect blocks */
  uint32_t i2block;            /* pointer to doubly indirect block */
  uint32_t i3block;            /* pointer to triply indirect block */
  uint8_t deleted;             /* 1 if file has been deleted */
  uint8_t padding[27];         /* padding to get to 128 bytes */
} inode_t;

typedef struct {
  uint32_t inode_num;
  char name[59];
  uint8_t type;
} dir_entry_t;