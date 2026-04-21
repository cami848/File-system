/*
 Filename: test_f_read.c
 Test f_read
 Expected:
=== Test f_read ===
PASS: f_read correctly reads full filePASS: f_read correctly reads a file
partiallyPASS: f_read correctly returns EINVAL for a null vnode PASS: f_read
correctly returns EINVAL for a null data buffer PASS: f_read correctly returns
EBADF for a negative fd PASS: f_read correctly returns EBADF for a closed fd
PASS: f_read correctly returns EPERM for a write-only fd

=== ALL TESTS PASSED ===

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

static int setup_file(const char *filename, const void *data, int size) {
  vfd_t fd = f_open(fs_root, filename, O_CREAT | O_WRONLY);
  if (fd < 0)
    return -1;
  f_write(fs_root, (void *)data, size, fd);
  f_close(fs_root, fd);
  return 0;
}

static void test_f_read() {
  char buf[64];

  // reads a full file
  setup_file("test.txt", "Hello. I am a Test File.", 25);
  memset(buf, 0, sizeof(buf));
  vfd_t fd = f_open(fs_root, "test.txt", O_RDONLY);
  size_t n = f_read(fs_root, buf, 1, 25, fd);
  f_close(fs_root, fd);
  assert(n == 25);
  assert(memcmp(buf, "Hello. I am a Test File.", 25) == 0);
  printf("PASS: f_read correctly reads full file");

  // reads some of a file
  memset(buf, 0, sizeof(buf));
  fd = f_open(fs_root, "test.txt", O_RDONLY);
  n = f_read(fs_root, buf, 1, 5, fd);
  f_close(fs_root, fd);
  assert(n == 5);
  assert(memcmp(buf, "Hello", 5) == 0);
  printf("PASS: f_read correctly reads a file partially");

  // // reads end of file
  //   fd = f_open(fs_root, "test.txt", O_RDONLY);
  //   f_seek(fs_root, fd, 0, SEEK_END);
  //   n = f_read(fs_root, buf, 1, 10, fd);
  //   f_close(fs_root, fd);
  //   assert(n==0);
  //   printf("PASS: f_read correctly reads the end of a file");

  // null vnode
  fd = f_open(fs_root, "test.txt", O_RDONLY);
  n = f_read(NULL, buf, 1, 10, fd);
  f_close(fs_root, fd);
  assert((int)n == -1);
  assert(fs_errno == EINVAL);
  printf("PASS: f_read correctly returns EINVAL for a null vnode\n");

  // null data buffer
  fd = f_open(fs_root, "test.txt", O_RDONLY);
  n = f_read(fs_root, NULL, 1, 10, fd);
  f_close(fs_root, fd);
  assert((int)n == 0);
  assert(fs_errno == EINVAL);
  printf("PASS: f_read correctly returns EINVAL for a null data buffer\n");

  // EBADF: fd out of range
  n = f_read(fs_root, buf, 1, 5, -1);
  assert((int)n == -1);
  assert(fs_errno == EBADF);
  printf("PASS: f_read correctly returns EBADF for a negative fd\n");

  // fd is closed
  fd = f_open(fs_root, "test.txt", O_RDONLY);
  f_close(fs_root, fd);
  n = f_read(fs_root, buf, 1, 5, fd);
  assert((int)n == -1);
  assert(fs_errno == EBADF);
  printf("PASS: f_read correctly returns EBADF for a closed fd\n");

  // fd opened write-only, attempt to read
  fd = f_open(fs_root, "test.txt", O_WRONLY);
  n = f_read(fs_root, buf, 1, 5, fd);
  f_close(fs_root, fd);
  assert((int)n == -1);
  assert(fs_errno == EPERM);
  printf("PASS: f_read correctly returns EPERM for a write-only fd\n");
}

int main() {
  printf("=== Test f_read ===\n");

  system("./format -f " TEST_DISK " > /dev/null 2>&1");

  if (init_fs(TEST_DISK) < 0) {
    printf("FATAL: could not load " TEST_DISK "\n");
    return 1;
  }

  test_f_read();
  printf("\n=== ALL TESTS PASSED ===\n");

  cleanup_fs();
}
