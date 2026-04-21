/*
 Filename: test_f_opendir.c
 Test f_opendir
 Expected:
=== Test f_opendir ===
PASS: f_opendir returns valid fd on root
PASS: f_opendir returns valid fd on subdirectory
PASS: f_opendir returns -1 for NULL vnode
PASS: f_opendir sets EINVAL for NULL vnode
PASS: f_opendir returns -1 for file vnode
PASS: f_opendir sets ENOTDIR for file vnode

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
  printf("=== Test f_opendir ===\n");
  system("./format -f " TEST_DISK " > /dev/null 2>&1");
  if (init_fs(TEST_DISK) < 0) {
    printf("FATAL: could not load disk\n");
    return 1;
  }

  /* valid directory: root */
  vfd_t fd = f_opendir(fs_root);
  assert(fd >= 0);
  printf("PASS: f_opendir returns valid fd on root\n");
  f_closedir(fs_root, fd);

  /* valid directory: subdirectory */
  assert(f_mkdir(fs_root, "docs") == 0);
  vnode_t *docs = find_child(fs_root, "docs");
  assert(docs != NULL);
  fd = f_opendir(docs);
  assert(fd >= 0);
  printf("PASS: f_opendir returns valid fd on subdirectory\n");
  f_closedir(docs, fd);

  /* NULL vnode */
  int result = f_opendir(NULL);
  assert(result == -1);
  printf("PASS: f_opendir returns -1 for NULL vnode\n");
  assert(fs_errno == EINVAL);
  printf("PASS: f_opendir sets EINVAL for NULL vnode\n");

  /* file vnode */
  vfd_t ffd = f_open(fs_root, "test.txt", O_CREAT | O_WRONLY);
  assert(ffd >= 0);
  f_close(fs_root, ffd);
  vnode_t *file_node = find_child(fs_root, "test.txt");
  assert(file_node != NULL);
  result = f_opendir(file_node);
  assert(result == -1);
  printf("PASS: f_opendir returns -1 for file vnode\n");
  assert(fs_errno == ENOTDIR);
  printf("PASS: f_opendir sets ENOTDIR for file vnode\n");

  cleanup_fs();
  system("rm -f " TEST_DISK);
  printf("\n=== ALL TESTS PASSED ===\n");
  return 0;
}
