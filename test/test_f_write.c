/*
 Filename: test_f_write.c
 Test f_write
 Expected:
=== Test f_write ===
PASS: f_write wrote 11 bytes
PASS: f_write returns EBADF for fd being NULL
PASS: f_write returns EPERM for the file not being open to write
PASS: f_write returns EINVAL for vnode being null
PASS: f_write returns EFBIG for file being too big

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

int main() {
  system("./format -f " TEST_DISK " > /dev/null 2>&1");
  if (init_fs(TEST_DISK) < 0) {
    printf("FATAL: could not load disk\n");
    return 1;
  }
  printf("=== Test f_write ===\n");

  vfd_t fd = f_open(fs_root, "test.txt", O_CREAT | O_WRONLY);
  assert(fd >= 0);

  const char *msg = "hello world";
  size_t written = f_write(fs_root, (void *)msg, strlen(msg), fd);
  assert(written == strlen(msg));
  printf("PASS: f_write wrote %zu bytes\n", written);

  // invalid fd
  written = f_write(fs_root, (void *)msg, strlen(msg), -1);
  assert(written == (size_t)-1);
  assert(fs_errno == EBADF);
  printf("PASS: f_write returns EBADF for fd being NULL\n");

  // invalid file permissions - read only
  fd = f_open(fs_root, "test.txt", O_RDONLY);
  written = f_write(fs_root, (void *)msg, strlen(msg), fd);
  assert(written == (size_t)-1);
  assert(fs_errno == EPERM);
  printf("PASS: f_write returns EPERM for the file not being open to write\n");

  // vnode is null
  fd = f_open(fs_root, "test.txt", O_WRONLY);
  written = f_write(NULL, (void *)msg, strlen(msg), fd);
  assert(written == (size_t)-1);
  assert(fs_errno == EINVAL);
  printf("PASS: f_write returns EINVAL for vnode being null\n");

  //  file too big
  char fill[BLOCK_SIZE];
  memset(fill, 'a', BLOCK_SIZE);
  f_write(fs_root, fill, BLOCK_SIZE, fd);
  written = f_write(fs_root, (void *)msg, strlen(msg), fd);
  assert(written == (size_t)-1);
  assert(fs_errno == EFBIG);
  printf("PASS: f_write returns EFBIG for file being too big\n");

  cleanup_fs();
  printf("\n=== ALL TESTS PASSED ===\n");
  return 0;

}