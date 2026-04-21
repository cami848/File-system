/*
Filename: test_f_close.c
Test f_close
Expected:
=== Test f_close ===
PASS: f_close succeeded
PASS: f_close returned EBADF for invalid fd
PASS: f_close returned EINVAL for vnode is null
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
  system("./format -f " TEST_DISK " > /dev/null 2>&1");
  if (init_fs(TEST_DISK) < 0) {
    printf("FATAL: could not load disk\n");
    return 1;
  }
  printf("=== Test f_close ===\n");
  vfd_t fd = f_open(fs_root, "test.txt", O_CREAT | O_WRONLY);
  assert(fd >= 0);

  int result = f_close(fs_root, fd);
  assert(result == 0);
  printf("PASS: f_close succeeded\n");

  result = f_close(fs_root, -1);
  assert(result == -1);
  assert(fs_errno == EBADF);
  printf("PASS: f_close returned EBADF for invalid fd\n");

  result = f_close(NULL, fd);
  assert(result == -1);
  assert(fs_errno == EINVAL);
  printf("PASS: f_close returned EINVAL for vnode is null\n");

  cleanup_fs();
  printf("\n=== ALL TESTS PASSED ===\n");
  return 0;
}