/*
 Filename: test_init_fs.c
 Test init_fs
 Expected:
Formatting TEST_DISK - 1MB (2048 blocks)
PASS: fs_root is not null
PASS: fs_root is a directory
PASS: fs_root name is /
PASS: fs_root parent is itself

ALL TESTS PASSED
*/
#include "fs.h"
#include "vfs.h"
#include <assert.h>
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

  assert(fs_root != NULL);
  printf("PASS: fs_root is not null\n");

  assert(fs_root->type == TYPE_DIR);
  printf("PASS: fs_root is a directory\n");

  assert(strcmp(fs_root->name, "/") == 0);
  printf("PASS: fs_root name is /\n");

  assert(fs_root->parent == fs_root);
  printf("PASS: fs_root parent is itself\n");

  cleanup_fs();
  printf("\nALL TESTS PASSED\n");
  return 0;
}
