/*
 Filename: test_mkdir.c
 Test mk_dir
 Expected:
-=== Test f_mkdir ===
PASS: f_mkdir created docs
PASS: docs exists in tree.
PASS: docs is a directory.
PASS: f_mkdir passed EEXIST for duplicate.
PASS: f_mkdir passed EINVAL for NULL vnode.
PASS: f_mkdir passed ENAMETOOLONG for long name.
PASS: f_mkdir returned ENOTDIR for file vnode
PASS: f_mkdir returned EINVAL for an invalid name
PASS: f_mkdir returned EINVAL for an invalid name with /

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
  printf("=== Test f_mkdir ===\n");
  system("./format -f " TEST_DISK " > /dev/null 2>&1");
  if (init_fs(TEST_DISK) < 0) {
    printf("FATAL: could not load disk\n");
    return 1;
  }

  assert(f_mkdir(fs_root, "docs") == 0);
  printf("PASS: f_mkdir created docs\n");

  vnode_t *node = find_child(fs_root, "docs");
  assert(node != NULL);
  printf("PASS: docs exists in tree.\n");

  assert(node->type == TYPE_DIR);
  printf("PASS: docs is a directory.\n");

  int result = f_mkdir(fs_root, "docs");
  assert(result == -1);
  assert(fs_errno == EEXIST);
  printf("PASS: f_mkdir passed EEXIST for duplicate.\n");

  result = f_mkdir(NULL, "docs");
  assert(result == -1);
  assert(fs_errno == EINVAL);
  printf("PASS: f_mkdir passed EINVAL for NULL vnode.\n");

  char long_name[100];
  memset(long_name, 'a', 99);
  long_name[99] = '\0';
  result = f_mkdir(fs_root, long_name);
  assert(result == -1);
  assert(fs_errno == ENAMETOOLONG);
  printf("PASS: f_mkdir passed ENAMETOOLONG for long name.\n");


  vfd_t fd = f_open(fs_root, "test.txt", O_CREAT | O_WRONLY);
  assert(fd >= 0);
  f_close(fs_root, fd);

  vnode_t *file_node = find_child(fs_root, "test.txt");
  assert(file_node != NULL);

  result = f_mkdir(file_node, "newdir");
  assert(result == -1);
  assert(fs_errno == ENOTDIR);
  printf("PASS: f_mkdir returned ENOTDIR for file vnode\n");

  result = f_mkdir(fs_root, NULL);
  assert(result == -1);
  assert(fs_errno == EINVAL);
  printf("PASS: f_mkdir returned EINVAL for an invalid name\n");

  result = f_mkdir(fs_root, "ca/mille");
  assert(result == -1);
  assert(fs_errno == EINVAL);
  printf("PASS: f_mkdir returned EINVAL for an invalid name with / \n");

  cleanup_fs();
  system("rm -f " TEST_DISK);
  printf("\n=== ALL TESTS PASSED ===\n");
  return 0;
}