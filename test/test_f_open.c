/*
 Filename: test_f_open.c
 Test f_open
 Expected:
=== Test 4:  f_open ===

[f_open: create a new file]
  PASS: new_file.txt created

[f_open: bad inputs]
  PASS: null vnode returns -1
  PASS: null vnode sets EINVAL
  PASS: null filename returns -1
  PASS: null filename sets EINVAL
[f_open: open existing file]
  PASS: open existing file returns valid fd
  PASS: O_CREAT on existing returns -1
  PASS: O_CREAT on existing sets EEXIST

=== Results: 8 passed, 0 failed ===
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

static int creates_file(vnode_t *vn, const char *filename, int flags) {
  vfd_t fd = f_open(vn, filename, flags);
  if (fd < 0) {
    return 0;
  }
  f_close(vn, fd);
  vfd_t dfd = f_opendir(vn);
  vdir_t *entry;
  int found = 0;
  while ((entry = f_readdir(vn, dfd)) != NULL && entry->valid) {
    if (strcmp(entry->filename, filename) == 0) {
      found = 1;
      break;
    }
  }
  f_closedir(vn, dfd);
  return found;
}

static void test_f_open() {
  printf("\n[f_open: create a new file]\n");
  check("new_file.txt created",
        creates_file(fs_root, "new_file.txt", O_CREAT | O_WRONLY));

  printf("\n[f_open: bad inputs]\n");
  vfd_t fd = f_open(NULL, "new_file.txt", O_CREAT | O_WRONLY);
  check("null vnode returns -1", fd < 0);
  check("null vnode sets EINVAL", fs_errno == EINVAL);

  fd = f_open(fs_root, NULL, O_CREAT | O_WRONLY);
  check("null filename returns -1", fd < 0);
  check("null filename sets EINVAL", fs_errno == EINVAL);

printf("\n[f_open: open existing file]\n");
  fd = f_open(fs_root, "new_file.txt", O_RDONLY);
  check("open existing file returns valid fd", fd >= 0);
  f_close(fs_root, fd);

  fd = f_open(fs_root, "new_file.txt", O_CREAT | O_WRONLY);
  check("O_CREAT on existing returns -1", fd < 0);
  check("O_CREAT on existing sets EEXIST", fs_errno == EEXIST);
}

int main() {
  printf("=== Test 4:  f_open ===\n");

  system("./format -f " TEST_DISK " > /dev/null 2>&1");

  if (init_fs(TEST_DISK) < 0) {
    printf("FATAL: could not load " TEST_DISK "\n");
    return 1;
  }

  test_f_open();

  cleanup_fs();

  printf("\n=== Results: %d passed, %d failed ===\n", passed, failed);
  return failed > 0 ? 1 : 0;
}
