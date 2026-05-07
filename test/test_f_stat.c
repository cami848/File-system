/*
 Filename: test_f_stat.c
 Test f_stat
 Expected:
Formatting DISK - 1MB (2048 blocks)
PASS: find found stattest.txt
PASS: f_stat succeeded
PASS: type is file
PASS: size is 11
PASS: inode is the same
PASS: blocks is 1
PASS: f_stat returned EINVAL for NULL vnode
PASS: f_stat returned EINVAL for NULL stats

ALL TESTS PASSED
*/
#include "fs.h"
#include "vfs.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_DISK "TEST_DISK"

int main() {
  system("./format -f " TEST_DISK " ");
  if (init_fs(TEST_DISK) < 0) {
    printf("Could not load disk\n");
    return 1;
  }

  // create a file
  vfd_t fd = f_open(fs_root, "stattest.txt", O_CREAT | O_WRONLY);
  assert(fd >= 0);
  const char *msg = "hello world";
  f_write(fs_root, (void *)msg, strlen(msg), fd);
  f_close(fs_root, fd);

  // find the vnode
  vnode_t *node = find(fs_root, "stattest.txt");
  assert(node != NULL);
  printf("PASS: find found stattest.txt\n");

  vstat_t stats;
  int result = f_stat(node, 0, &stats);
  assert(result == 0);
  printf("PASS: f_stat succeeded\n");

  assert(stats.st_type == TYPE_FILE);
  printf("PASS: type is file\n");

  assert(stats.st_size == (int)strlen(msg));
  printf("PASS: size is %d\n", stats.st_size);

  assert(stats.st_inode == node->inode);
  printf("PASS: inode is the same\n");

  assert(stats.st_blocks == 1);
  printf("PASS: blocks is 1\n");

  // test null vnode
  result = f_stat(NULL, 0, &stats);
  assert(result == -1);
  assert(fs_errno == EINVAL);
  printf("PASS: f_stat returned EINVAL for NULL vnode\n");

  // test null stats
  result = f_stat(node, 0, NULL);
  assert(result == -1);
  assert(fs_errno == EINVAL);
  printf("PASS: f_stat returned EINVAL for NULL stats\n");

  cleanup_fs();
  printf("\nALL TESTS PASSED\n");
  return 0;
}