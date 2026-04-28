/*
 Filename: test_rmdir.c
 Test f_rmdir
 Expected:
=== Test f_rmdir ===
PASS: f_rmdir returns 0 for empty directory
PASS: directory is gone from parent after removal
PASS: f_rmdir returns 0 for directory with files
PASS: directory with files is gone from parent after removal
PASS: f_rmdir returns 0 for directory with subdirectories
PASS: nested directory is gone from parent after removal
PASS: f_rmdir returns -1 for NULL vnode
PASS: f_rmdir returns -1 for NULL path
PASS: f_rmdir returns -1 for nonexistent path
PASS: f_rmdir returns -1 for file vnode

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
  printf("=== Test f_rmdir ===\n");
  system("./format -f " TEST_DISK " > /dev/null 2>&1");
  if (init_fs(TEST_DISK) < 0) {
    printf("FATAL: could not load disk\n");
    return 1;
  }

  assert(f_mkdir(fs_root, "empty") == 0);
  int result = f_rmdir(fs_root, "empty");
  assert(result == 0);
  printf("PASS: f_rmdir returns 0 for empty directory\n");
  assert(find_child(fs_root, "empty") == NULL);
  printf("PASS: directory is gone from parent after removal\n");

  assert(f_mkdir(fs_root, "withfiles") == 0);
  vnode_t *withfiles = find_child(fs_root, "withfiles");
  assert(withfiles != NULL);
  vfd_t fd = f_open(withfiles, "a.txt", O_CREAT | O_WRONLY);
  assert(fd >= 0);
  f_close(withfiles, fd);
  fd = f_open(withfiles, "b.txt", O_CREAT | O_WRONLY);
  assert(fd >= 0);
  f_close(withfiles, fd);
  result = f_rmdir(fs_root, "withfiles");
  assert(result == 0);
  printf("PASS: f_rmdir returns 0 for directory with files\n");
  assert(find_child(fs_root, "withfiles") == NULL);
  printf("PASS: directory with files is gone from parent after removal\n");

  assert(f_mkdir(fs_root, "outer") == 0);
  vnode_t *outer = find_child(fs_root, "outer");
  assert(outer != NULL);
  assert(f_mkdir(outer, "inner") == 0);
  result = f_rmdir(fs_root, "outer");
  assert(result == 0);
  printf("PASS: f_rmdir returns 0 for directory with subdirectories\n");
  assert(find_child(fs_root, "outer") == NULL);
  printf("PASS: nested directory is gone from parent after removal\n");

  result = f_rmdir(NULL, "anything");
  assert(result == -1);
  printf("PASS: f_rmdir returns -1 for NULL vnode\n");

  result = f_rmdir(fs_root, NULL);
  assert(result == -1);
  printf("PASS: f_rmdir returns -1 for NULL path\n");

  result = f_rmdir(fs_root, "doesnotexist");
  assert(result == -1);
  printf("PASS: f_rmdir returns -1 for nonexistent path\n");

  fd = f_open(fs_root, "file.txt", O_CREAT | O_WRONLY);
  assert(fd >= 0);
  f_close(fs_root, fd);
  vnode_t *file_node = find_child(fs_root, "file.txt");
  assert(file_node != NULL);
  result = f_rmdir(file_node, "anything");
  assert(result == -1);
  printf("PASS: f_rmdir returns -1 for file vnode\n");

  cleanup_fs();
  system("rm -f " TEST_DISK);
  printf("\n=== ALL TESTS PASSED ===\n");
  return 0;
}
