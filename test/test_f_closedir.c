/*
Filename: test_f_closedir.c
Test f_closedir
Expected:
Formatting TEST_DISK - 1MB (2048 blocks)
PASS: f_closedir returns 0 on valid fd
PASS: f_closedir returns EBADF for invalid fd
PASS: f_closedir returns EINVAL for NULL
PASS: f_closedir returns ENOTDIR for vnode not being a directory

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
  vfd_t fd = f_opendir(fs_root);
  assert(fd >= 0);

  assert(f_closedir(fs_root, fd) == 0);
  printf("PASS: f_closedir returns 0 on valid fd\n");

  // invalid fd
  int result = f_closedir(fs_root, -1);
  assert(result == -1);
  assert(fs_errno == EBADF);
  printf("PASS: f_closedir returns EBADF for invalid fd\n");

  // NULL vnode
  result = f_closedir(NULL, -1);
  assert(result == -1);
  assert(fs_errno == EINVAL);
  printf("PASS: f_closedir returns EINVAL for NULL\n");

  // vnode is not a directory
  fd = f_open(fs_root, "file", O_CREAT | O_WRONLY);
  result = f_closedir(fs_root, fd);
  assert(result == -1);
  assert(fs_errno == ENOTDIR);
  printf("PASS: f_closedir returns ENOTDIR for vnode not being a directory\n");

  cleanup_fs();
  printf("\nALL TESTS PASSED\n");
  return 0;
}
