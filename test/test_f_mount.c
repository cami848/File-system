/*
 Filename: test_f_mount.c
 Test f_mount
 Expected:
Formatting TEST_DISK - 1MB (2048 blocks)
Formatting MOUNT_DISK - 1MB (2048 blocks)
PASS: f_mount succeeded
PASS: mountpoint exists in tree
PASS: mounted fs root is accessible
PASS: f_mount returned EINVAL for NULL vnode
PASS: f_mount returned ENOENT for missing disk

ALL TESTS PASSED
*/

#include "fs.h"
#include "vfs.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_DISK "TEST_DISK"
#define MOUNT_DISK "MOUNT_DISK"

int main() {
  system("./format -f " TEST_DISK " ");
  system("./format -f " MOUNT_DISK " ");
  if (init_fs(TEST_DISK) < 0) {
    printf("Could not load disk\n");
    return 1;
  }

  int result = f_mount(fs_root, MOUNT_DISK, "mnt");
  assert(result == 0);
  printf("PASS: f_mount succeeded\n");

  vnode_t *mnt = find_child(fs_root, "mnt");
  assert(mnt != NULL);
  printf("PASS: mountpoint exists in tree\n");

  assert(mnt->type == TYPE_DIR);
  printf("PASS: mounted fs root is accessible\n");

  result = f_mount(NULL, MOUNT_DISK, "mnt2");
  assert(result == -1);
  assert(fs_errno == EINVAL);
  printf("PASS: f_mount returned EINVAL for NULL vnode\n");

  result = f_mount(fs_root, "nonexistent.disk", "mnt3");
  assert(result == -1);
  assert(fs_errno == ENOENT);
  printf("PASS: f_mount returned ENOENT for missing disk\n");

  cleanup_fs();
  system("rm -f " MOUNT_DISK);
  printf("\nALL TESTS PASSED\n");
  return 0;
}
