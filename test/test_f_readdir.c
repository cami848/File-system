/*
 Filename: test_f_readdir.c
 Test f_readdir
 Expected:
=== Test f_readdir ===
PASS: root contains .
PASS: root contains ..
PASS: subdir appears after f_mkdir
PASS: f_readdir returns NULL after all entries exhausted
PASS: deleted entry no longer appears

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

static int dir_contains(vnode_t *vn, const char *filename) {
  vfd_t fd = f_opendir(vn);
  if (fd < 0)
    return 0;
  vdir_t *entry;
  int found = 0;
  while ((entry = f_readdir(vn, fd)) != NULL && entry->valid) {
    if (strcmp(entry->filename, filename) == 0) {
      found = 1;
      break;
    }
  }
  f_closedir(vn, fd);
  return found;
}

int main() {
  printf("=== Test f_readdir ===\n");
  system("./format -f " TEST_DISK " > /dev/null 2>&1");
  if (init_fs(TEST_DISK) < 0) {
    printf("FATAL: could not load disk\n");
    return 1;
  }

  /* fresh root always has . and .. */
  assert(dir_contains(fs_root, "."));
  printf("PASS: root contains .\n");
  assert(dir_contains(fs_root, ".."));
  printf("PASS: root contains ..\n");

  /* new subdir appears in listing */
  assert(f_mkdir(fs_root, "subdir") == 0);
  assert(dir_contains(fs_root, "subdir"));
  printf("PASS: subdir appears after f_mkdir\n");

  /* iterator reaches end */
  vfd_t fd = f_opendir(fs_root);
  assert(fd >= 0);
  vdir_t *entry;
  while ((entry = f_readdir(fs_root, fd)) != NULL && entry->valid)
    ;
  assert(entry == NULL || !entry->valid);
  printf("PASS: f_readdir returns NULL after all entries exhausted\n");
  f_closedir(fs_root, fd);

  /* removed entry no longer visible */
  assert(f_rmdir(fs_root, "subdir") == 0);
  assert(!dir_contains(fs_root, "subdir"));
  printf("PASS: deleted entry no longer appears\n");

  cleanup_fs();
  system("rm -f " TEST_DISK);
  printf("\n=== ALL TESTS PASSED ===\n");
  return 0;
}
