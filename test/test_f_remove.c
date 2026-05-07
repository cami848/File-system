/*
 Filename: test_f_remove.c
 Test f_remove
 Expected:
Formatting TEST_DISK - 1MB (2048 blocks)
PASS: f_remove returns 0 for valid file removal
PASS: f_remove returns -1 for NULL vnode
PASS: f_remove returns -1 for out-of-range fd
PASS: f_remove returns -1 for directory vnode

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

  vfd_t fd = f_open(fs_root, "hello.txt", O_CREAT | O_WRONLY);
  assert(fd >= 0);
  f_close(fs_root, fd);
  vnode_t *file_node = find_child(fs_root, "hello.txt");
  assert(file_node != NULL);
  int result = f_remove(file_node, -1);
  assert(result == 0);
  assert(find_child(fs_root, "hello.txt") == NULL);
  printf("PASS: f_remove returns 0 for valid file removal\n");

  result = f_remove(NULL, -1);
  assert(result == -1);
  printf("PASS: f_remove returns -1 for NULL vnode\n");

  result = f_remove(file_node, 999);
  assert(result == -1);
  printf("PASS: f_remove returns -1 for out-of-range fd\n");

  assert(f_mkdir(fs_root, "mydir") == 0);
  vnode_t *dir_node = find_child(fs_root, "mydir");
  assert(dir_node != NULL);
  result = f_remove(dir_node, 0);
  assert(result == -1);
  printf("PASS: f_remove returns -1 for directory vnode\n");

  cleanup_fs();
  printf("\nALL TESTS PASSED\n");
  return 0;
}
