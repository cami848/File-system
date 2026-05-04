/*
Name: Camille Lopez
Date: 5/03/2026
Description: This program  format a file with my file system design and data
structures.
*/

#include "fs.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

// write block function
void write_block(FILE *fp, uint32_t block_num, void *data) {
  fseek(fp, block_num * BLOCK_SIZE, SEEK_SET);
  fwrite(data, BLOCK_SIZE, 1, fp);
}
// set bit function
void set_bit(uint8_t *bitmap, uint32_t bit) {
  bitmap[bit / 8] |= (1 << (7 - (bit % 8)));
}

void format_disk(const char *filename, uint32_t total_blocks) {
  FILE *fp = fopen(filename, "wb");
  if (!fp) {
    perror("fopen");
    exit(1);
  }

  // zero out the disk
  uint8_t zero[BLOCK_SIZE];
  memset(zero, 0, BLOCK_SIZE);
  for (uint32_t i = 0; i < total_blocks; i++) {
    fwrite(zero, BLOCK_SIZE, 1, fp);
  }

  // superblock
  superblock_t superblock;
  memset(&superblock, 0, sizeof(superblock));
  superblock.block_size = BLOCK_SIZE;
  superblock.total_blocks = total_blocks;
  superblock.data_bitmap_start = DATA_BITMAP_BLOCK;
  superblock.inode_bitmap_start = INODE_BITMAP_BLOCK;
  superblock.inode_table_start = INODE_TABLE_START;
  superblock.num_inodes = TOTAL_INODES;
  superblock.data_start = DATA_START;
  superblock.free_inodes = TOTAL_INODES - 1;
  superblock.free_blocks = total_blocks - DATA_START - 1;
  superblock.last_write = (uint32_t)time(NULL);
  superblock.mount_count = 0;

  uint8_t sb[BLOCK_SIZE];
  memset(sb, 0, BLOCK_SIZE);
  memcpy(sb, &superblock, sizeof(superblock_t));
  write_block(fp, SUPERBLOCK_BLOCK, sb);

  // inode bitmap
  uint8_t inode_bm[BLOCK_SIZE];
  memset(inode_bm, 0, BLOCK_SIZE);
  set_bit(inode_bm, 0);
  write_block(fp, INODE_BITMAP_BLOCK, inode_bm);

  // data bitmap
  uint8_t data_bm[BLOCK_SIZE];
  memset(data_bm, 0, BLOCK_SIZE);
  set_bit(data_bm, 0);
  write_block(fp, DATA_BITMAP_BLOCK, data_bm);

  // root inode
  inode_t root;
  memset(&root, 0, sizeof(inode_t));
  root.mode = S_IFDIR | S_IRUSR | S_IWUSR | S_IXUSR;
  root.uid = 0;
  root.gid = 0;
  root.nlink = 2;
  root.size = 2 * sizeof(dir_entry_t);
  root.ctime = (uint32_t)time(NULL);
  root.atime = (uint32_t)time(NULL);
  root.mtime = (uint32_t)time(NULL);
  root.dblocks[0] = DATA_START;
  root.iblocks[0] = 0;
  root.i2block = 0;
  root.i3block = 0;
  root.deleted = 0;

  uint8_t inode_table[BLOCK_SIZE];
  memset(inode_table, 0, BLOCK_SIZE);
  memcpy(inode_table, &root, sizeof(inode_t));
  write_block(fp, INODE_TABLE_START, inode_table);

  // root data block
  dir_entry_t entries[ENTRIES_PER_BLOCK];
  memset(entries, 0, sizeof(entries));

  strncpy(entries[0].name, ".", 59);
  entries[0].type = TYPE_DIR;
  entries[0].inode_num = 0;

  strncpy(entries[1].name, "..", 59);
  entries[1].type = TYPE_DIR;
  entries[1].inode_num = 0;

  write_block(fp, DATA_START, entries);
  // close file
  fclose(fp);
}

int main(int argc, char *argv[]) {
  const char *filename = "DISK";
  uint32_t disk_size = 1; // size in MB
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "-s") == 0) {
      if (i + 1 < argc) {
        disk_size = atoi(argv[i + 1]);
        i++;
      } else {
        disk_size = 1;
        return 1;
      }
    } else if (strcmp(argv[i], "-f") == 0) {
      if (i + 1 < argc) {
        filename = argv[i + 1];
        i++;
      } else {
        filename = "DISK";
        return 1;
      }
    } else {
      fprintf(stderr, "Unknown argument: %s\n", argv[i]);
      return 1;
    }
  }

  // make sure disk size is not smaller than 1MB
  if (disk_size < 1) {
    fprintf(stderr, "Error: disk size needs to be at least 1MB\n");
    return 1;
  }

  // calculation: 1MB = 1024 * 1024
  uint32_t total_blocks = (disk_size * 1024 * 1024) / BLOCK_SIZE;

  // make sure disk has enough space for metadata
  if (total_blocks <= DATA_START + 1) {
    fprintf(stderr, "Error: disk to small for metadata\n");
    return 1;
  }

  printf("Formatting %s - %uMB (%u blocks)\n", filename, disk_size,
         total_blocks);
  format_disk(filename, total_blocks);

  // print disk
  // printf("Superblock: %u total blocks, %u free blocks, %u free inodes\n",
  //        total_blocks, total_blocks - DATA_START - 1, (uint32_t)TOTAL_INODES
  //        - 1);
  // printf("Inode table: blocks %d-%d (%d inodes)\n",
  //        INODE_TABLE_START, INODE_TABLE_START + INODE_TABLE_BLOCKS - 1,
  //        TOTAL_INODES);
  // printf("Data region: starts at block %d\n", DATA_START);

  return 0;
}
