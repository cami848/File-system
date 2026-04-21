/*
 Filename: test_f_open.c
 Test f_open
 Expected:
 === Test f_open ===
PASS: f_open succeeded in creating a new file
PASS: f_open succeeded in returning EINVAL for no parent node.
PASS: f_open succeeded in returning EINVAL for null filename
PASS: f_open succeeded in opening an existing file
PASS: f_open succeeded in returning EEXIST for calling O_CREAT on an existing
file PASS: f_open returned ENAMETOOLONG for filename > 58 chars PASS: f_open
returned EINVAL for conflicting access mode flags PASS: f_open returned ENOENT
for missing file without O_CREAT PASS: f_open returned EISDIR when filename is a
directory PASS: f_open returned ENOTDIR when vnode is a file, not a directory
PASS: f_open with O_TRUNC truncated file to 0 bytes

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
  vfd_t fd;

  // O_CREAT creates a new file
  int result = creates_file(fs_root, "new_file.txt", O_CREAT | O_WRONLY);
  assert(result == 1);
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
  printf("PASS: f_open succeeded in returning EEXIST for calling O_CREAT on an "
         "existing file\n");

  // filename > 58 chars
  char long_name[60];
  memset(long_name, 'a', 59);
  long_name[59] = '\0';
  fd = f_open(fs_root, long_name, O_CREAT | O_WRONLY);
  assert(fd < 0);
  assert(fs_errno == ENAMETOOLONG);
  printf("PASS: f_open returned ENAMETOOLONG for filename > 58 chars\n");

  // O_WRONLY and O_RDWR both set
  fd = f_open(fs_root, "new_file.txt", O_WRONLY | O_RDWR);
  assert(fd < 0);
  assert(fs_errno == EINVAL);
  printf("PASS: f_open returned EINVAL for conflicting access mode flags\n");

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
  printf(
      "PASS: f_open returned ENOTDIR when vnode is a file, not a directory\n");

  // O_TRUNC clears file contents
  vfd_t wfd = f_open(fs_root, "trunc_test.txt", O_CREAT | O_WRONLY);
  assert(wfd >= 0);
  f_write(fs_root, (void *)"hello", 5, wfd);
  f_close(fs_root, wfd);
  fd = f_open(fs_root, "trunc_test.txt", O_RDWR | O_TRUNC);
  assert(fd >= 0);
  char buf[10] = {0};
  size_t n = f_read(fs_root, buf, 1, 5, fd);
  assert((int)n == 0);
  f_close(fs_root, fd);
  printf("PASS: f_open with O_TRUNC truncated file to 0 bytes\n");
}

int main() {
  printf("\n=== Test f_open ===\n");

  system("./format -f " TEST_DISK " > /dev/null 2>&1");

  if (init_fs(TEST_DISK) < 0) {
    printf("FATAL: could not load " TEST_DISK "\n");
    return 1;
  }

  test_f_open();
  printf("\n=== ALL TESTS PASSED ===\n");

  cleanup_fs();
}
