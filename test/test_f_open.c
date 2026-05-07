/*
 Filename: test_f_open.c
 Test f_open
 Expected:
Formatting TEST_DISK - 1MB (2048 blocks)
PASS: f_open succeeded in creating a new file
PASS: f_open succeeded in returning EINVAL for no parent node.
PASS: f_open succeeded in returning EINVAL for null filename
PASS: f_open succeeded in opening an existing file
PASS: f_open succeeded in returning EEXIST for calling O_CREAT on an existing
file PASS: f_open returned ENAMETOOLONG for filename > 58 chars PASS: f_open
returned ENOENT for missing file without O_CREAT PASS: f_open returned EISDIR
when filename is a directory PASS: f_open returned ENOTDIR when vnode is a file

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

  vfd_t fd;

  // O_CREAT creates a new file
  int result = f_open(fs_root, "new_file.txt", O_CREAT | O_WRONLY);
  assert(result >= 0);
  printf("PASS: f_open succeeded in creating a new file\n");

  // null vnode
  fd = f_open(NULL, "new_file.txt", O_CREAT | O_WRONLY);
  assert(fd < 0);
  assert(fs_errno == EINVAL);
  printf("PASS: f_open succeeded in returning EINVAL for no parent node.\n");

  // null filename
  fd = f_open(fs_root, NULL, O_CREAT | O_WRONLY);
  assert(fd < 0);
  assert(fs_errno == EINVAL);
  printf("PASS: f_open succeeded in returning EINVAL for null filename\n");

  // open existing file
  fd = f_open(fs_root, "new_file.txt", O_RDONLY);
  assert(fd >= 0);
  printf("PASS: f_open succeeded in opening an existing file\n");
  f_close(fs_root, fd);

  // O_CREAT on existing file
  fd = f_open(fs_root, "new_file.txt", O_CREAT | O_WRONLY);
  assert(fd < 0);
  assert(fs_errno == EEXIST);
  printf("PASS: f_open succeeded in returning EEXIST for calling O_CREAT on an existing file\n");

  // filename > 58 chars
  char long_name[60];
  memset(long_name, 'a', 59);
  long_name[59] = '\0';
  fd = f_open(fs_root, long_name, O_CREAT | O_WRONLY);
  assert(fd < 0);
  assert(fs_errno == ENAMETOOLONG);
  printf("PASS: f_open returned ENAMETOOLONG for filename > 58 chars\n");

  // file does not exist
  fd = f_open(fs_root, "ghost.txt", O_RDONLY);
  assert(fd < 0);
  assert(fs_errno == ENOENT);
  printf("PASS: f_open returned ENOENT for missing file without O_CREAT\n");

  // opening a directory as a file
  f_mkdir(fs_root, "testdir");
  fd = f_open(fs_root, "testdir", O_RDONLY);
  assert(fd < 0);
  assert(fs_errno == EISDIR);
  printf("PASS: f_open returned EISDIR when filename is a directory\n");

  // O_CREAT but vnode is a file, not a directory
  vnode_t *file_vnode = find_child(fs_root, "new_file.txt");
  assert(file_vnode != NULL);
  fd = f_open(file_vnode, "child.txt", O_CREAT | O_WRONLY);
  assert(fd < 0);
  assert(fs_errno == ENOTDIR);
  printf("PASS: f_open returned ENOTDIR when vnode is a file\n");

  cleanup_fs();
  printf("\nALL TESTS PASSED\n");
  return 0;
}
