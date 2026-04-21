/*
 Filename: test_f_read.c
 Test f_read
 Expected:
=== Test 5: f_read ===

[f_read: basic read]
  PASS: returns correct byte count
  PASS: read back matches written data

[f_read: partial read]
  PASS: partial read returns correct count
  PASS: partial data matches

[f_read: read at EOF]
  PASS: read at EOF returns 0

[f_read: bad inputs]
  PASS: null vnode returns -1
  PASS: null vnode sets EINVAL
  PASS: null buffer returns 0
  PASS: null buffer sets EINVAL

=== Results: 9 passed, 0 failed ===
*/
#include "fs.h"
#include "vfs.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_DISK "TEST_DISK"

static int passed = 0;
static int failed = 0;

static void check(const char *name, int condition) {
  if (condition) {
    printf("  PASS: %s\n", name);
    passed++;
  } else {
    printf("  FAIL: %s\n", name);
    failed++;
  }
}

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

  printf("\n[f_read: basic read]\n");
  setup_file("test.txt", "Hello. I am a Test File.", 25);
  memset(buf, 0, sizeof(buf));
  vfd_t fd = f_open(fs_root, "test.txt", O_RDONLY);
  size_t n = f_read(fs_root, buf, 1, 25, fd);
  f_close(fs_root, fd);
  check("returns correct byte count", n == 25);
  check("read back matches written data", memcmp(buf, "Hello. I am a Test File.", 25) == 0);

  printf("\n[f_read: partial read]\n");
  memset(buf, 0, sizeof(buf));
  fd = f_open(fs_root, "test.txt", O_RDONLY);
  n = f_read(fs_root, buf, 1, 5, fd);
  f_close(fs_root, fd);
  check("partial read returns correct count", n == 5);
  check("partial data matches", memcmp(buf, "Hello", 5) == 0);

  printf("\n[f_read: read at EOF]\n");
  fd = f_open(fs_root, "test.txt", O_RDONLY);
  f_seek(fs_root, fd, 0, SEEK_END);
  n = f_read(fs_root, buf, 1, 10, fd);
  f_close(fs_root, fd);
  check("read at EOF returns 0", n == 0);

  printf("\n[f_read: bad inputs]\n");
  fd = f_open(fs_root, "test.txt", O_RDONLY);
  n = f_read(NULL, buf, 1, 10, fd);
  check("null vnode returns -1", (int)n == -1);
  check("null vnode sets EINVAL", fs_errno == EINVAL);

  n = f_read(fs_root, NULL, 1, 10, fd);
  check("null buffer returns 0", n == 0);
  check("null buffer sets EINVAL", fs_errno == EINVAL);
  f_close(fs_root, fd);
}

int main() {
  printf("=== Test 5: f_read ===\n");

  system("./format -f " TEST_DISK " > /dev/null 2>&1");

  if (init_fs(TEST_DISK) < 0) {
    printf("FATAL: could not load " TEST_DISK "\n");
    return 1;
  }

  test_f_read();

  cleanup_fs();

  printf("\n=== Results: %d passed, %d failed ===\n", passed, failed);
  return failed > 0 ? 1 : 0;
}
