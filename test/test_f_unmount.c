/*
 Filename: test_f_unmount.c
 Test f_unmount
 Expected:
Formatting TEST_DISK - 1MB (2048 blocks)
Formatting MOUNT_DISK - 1MB (2048 blocks)
PASS: f_unmount succeeded
PASS: mountpoint children cleared
PASS: f_unmount returned ENOENT for missing mountpoint
PASS: f_unmount returned EINVAL for NULL vnode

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

  assert(f_mount(fs_root, MOUNT_DISK, "mnt") == 0);

  int result = f_unmount(fs_root, "mnt");
  assert(result == 0);
  printf("PASS: f_unmount succeeded\n");

  vnode_t *mnt_after = find_child(fs_root, "mnt");
  if (mnt_after != NULL) {
    assert(mnt_after->children == NULL);
  }
  printf("PASS: mountpoint children cleared\n");

  result = f_unmount(fs_root, "nonexistent");
  assert(result == -1);
  assert(fs_errno == ENOENT);
  printf("PASS: f_unmount returned ENOENT for missing mountpoint\n");

  result = f_unmount(NULL, "mnt");
  assert(result == -1);
  assert(fs_errno == EINVAL);
  printf("PASS: f_unmount returned EINVAL for NULL vnode\n");

  cleanup_fs();
  system("rm -f " MOUNT_DISK);
  printf("\nALL TESTS PASSED\n");
  return 0;
}
