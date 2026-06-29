# File System Project

**Author:** Camille Lopez  
**Course:** CS355 — Operating Systems  
**Semester:** Spring 2026  
**Institution:** Bryn Mawr College

## Diligence Statement

I, Camille Lopez, wrote all code in this project myself. I received 
guidance from Claude (Anthropic's AI assistant) during the implementation 
process — specifically for debugging, understanding concepts, and code 
structure suggestions. All final code was written, understood, and reviewed 
by me. I did not copy code from any external sources without understanding 
it. Any resources consulted are cited in the References section.

---

## Project Overview

This project implements a complete Unix-like inode-based file system from 
scratch in C/C++. The system consists of three major components: a disk 
formatting utility, a Virtual File System (VFS) library compiled as a 
shared object, and an interactive shell that uses the VFS API to provide 
a user-facing interface to the file system. All changes made during a 
shell session are written to a disk image file and reloaded correctly on 
the next session.

---

## Architecture

### On-Disk Layout

The disk image is divided into fixed-size 512-byte blocks laid out as follows:
### Superblock

The superblock is the first block on disk and stores metadata about the 
entire file system including magic number for validation, block size, total 
block count, inode count, and pointers to the bitmap and inode table locations.

### Inode Table

Each inode is 128 bytes. Since the block size is 512 bytes, four inodes 
fit per block. The inode table spans 16 blocks giving a maximum of 64 
inodes. Each inode stores file type, permissions, size, timestamps, and 
up to 10 direct block pointers plus indirect block pointers for larger files.

### Directory Entries

Each directory entry (`dir_entry_t`) is 64 bytes containing a 59-character 
filename, a 4-byte inode number, and a 1-byte type field. Each 512-byte 
data block holds 8 directory entries.

### Virtual File System (VFS)

The VFS layer provides an in-memory tree of `vnode_t` structures that 
mirrors the on-disk directory hierarchy. Vnodes are loaded lazily — a 
directory's children are only read from disk when that directory is first 
opened. This avoids loading the entire file system into memory at startup.

---

## Components

### `format.c`
Standalone utility that initializes a disk image. Creates the superblock, 
zeroes the inode and data bitmaps, writes the root inode at inode 0, and 
initializes the root directory data block with `.` and `..` entries.

### `fs.h`
Defines all on-disk data structures: `superblock_t`, `inode_t`, 
`dir_entry_t`, and layout constants. This is the single source of truth 
for the physical file system format shared between `format.c` and `vfs.c`.

### `vfs.c` / `vfs.h`
Implements the VFS API compiled into `libvfs.so`. Provides all file system 
operations including file and directory creation, reading, writing, seeking, 
removal, mounting, and stat. Maintains the in-memory vnode tree and 
manages open file descriptors through a fixed-size fd table.

### `libparser.c` / `libparser.h`
Parses command line input into a `Cmd` struct containing argument arrays, 
file descriptor redirections, pipe information, background flag, and append 
flag. Supports `<`, `>`, `>>`, `2>`, `|`, and `&`.

### `shell.c`
Interactive shell that loads a disk image on startup and provides built-in 
commands implemented using the VFS API. Supports command history via 
readline, output redirection to VFS files, and falls through to `execvp` 
for non-builtin commands.

---

## How to Build

```bash
make
```

This produces:
- `libvfs.so` — shared VFS library
- `libparser.so` — shared parser library  
- `format` — disk formatting utility
- `shell` — interactive shell
- `test/test_*` — unit test binaries (one per VFS function)

---

## How to Use

### Creating a Disk

```bash
./format                    # creates DISK, 1MB
./format -s 2               # creates DISK, 2MB
./format -f mydisk          # creates mydisk, 1MB
./format -s 2 -f mydisk     # creates mydisk, 2MB
```

### Starting the Shell

```bash
./shell                     # loads DISK
./shell mydisk              # loads mydisk
```

### Example Session

```bash
$ ./format -s 1 -f DISK
Formatting DISK - 1MB (2048 blocks)

$ ./shell
* Camille's Shell *
 -----------------
user@host:/path <3 mkdir docs
user@host:/path <3 cd docs
user@host:/path <3 touch hello.txt
user@host:/path <3 echo "roses are red" > hello.txt
user@host:/path <3 cat hello.txt
roses are red
user@host:/path <3 ls
hello.txt
user@host:/path <3 stat hello.txt
---- Stats ----
type: file
size: 15
inode: 2
number of blocks: 1
perms: 100600
user@host:/path <3 cd ..
user@host:/path <3 ls
docs/
user@host:/path <3 exit
```

---

## Built-in Commands

| Command | Description |
|---------|-------------|
| `ls` | List directory contents |
| `ls -a` | List all including `.` and `..` |
| `ls -l` | Long format with permissions, size, timestamp |
| `cd <dir>` | Change directory |
| `cd ..` | Go to parent directory |
| `cd` | Go to root directory |
| `pwd` | Print working directory |
| `mkdir <name>` | Create directory |
| `rmdir <name>` | Recursively remove directory and contents |
| `touch <file>` | Create empty file |
| `cat <file>` | Display file contents |
| `cat f1 f2 > f3` | Concatenate files into f3 |
| `rm <file>` | Delete file |
| `mv <old> <new>` | Rename file or directory |
| `stat <file>` | Display file metadata |
| `chmod <mode> <file>` | Change permissions (absolute and symbolic) |
| `echo <text>` | Print text to stdout |
| `echo <text> > file` | Write text to VFS file |
| `echo <text> >> file` | Append text to VFS file |
| `mount <disk> <name>` | Mount a disk image at name |
| `umount <name>` | Unmount a mounted file system |
| `exit` | Exit shell and save file system |

---

## VFS API

```c
int    init_fs(const char *filename);
void   cleanup_fs();
vfd_t  f_open(vnode_t *vn, const char *filename, int flags);
size_t f_read(vnode_t *vn, void *data, size_t size, int num, vfd_t fd);
size_t f_write(vnode_t *vn, void *data, size_t size, vfd_t fd);
int    f_close(vnode_t *vn, vfd_t fd);
int    f_seek(vnode_t *vn, vfd_t fd, off_t offset, int whence);
int    f_stat(vnode_t *vn, vfd_t fd, vstat_t *stats);
int    f_remove(vnode_t *vn, vfd_t fd);
vfd_t  f_opendir(vnode_t *vn);
vdir_t *f_readdir(vnode_t *vn, vfd_t fd);
int    f_closedir(vnode_t *vn, vfd_t fd);
int    f_mkdir(vnode_t *vn, const char *name);
int    f_rmdir(vnode_t *vn, const char *name);
int    f_mount(vnode_t *vn, const char *sourcefile, const char *name);
int    f_unmount(vnode_t *vn, const char *name);
```

---

## Error Handling

VFS functions return -1 on error and set `fs_errno` to one of the 
following error codes mirroring the POSIX standard:

| Code | Meaning |
|------|---------|
| `EINVAL` | Invalid argument or null vnode |
| `EBADF` | Bad file descriptor |
| `ENOENT` | File or directory not found |
| `EEXIST` | File or directory already exists |
| `EISDIR` | Expected file but got directory |
| `ENOTDIR` | Expected directory but got file |
| `ENOSPC` | No space left on disk |
| `ENFILE` | Too many open files |
| `EACCES` | Permission denied |
| `EPERM` | Operation not permitted |
| `ENAMETOOLONG` | Filename too long |
| `EFBIG` | File too large |

---

## Testing

Unit tests are located in the `test/` directory. Each test formats a 
fresh disk, runs a specific set of operations, and asserts correctness 
using `assert`. Tests are self-contained and clean up after themselves.

```bash
./test/test_init_fs      # init_fs
./test/test_mkdir        # f_mkdir
./test/test_f_open       # f_open
./test/test_f_write      # f_write
./test/test_f_read       # f_read
./test/test_f_close      # f_close
./test/test_f_stat       # f_stat
./test/test_f_opendir    # f_opendir
./test/test_f_readdir    # f_readdir
./test/test_f_closedir   # f_closedir
./test/test_f_remove     # f_remove
./test/test_rmdir        # f_rmdir
./test/test_f_mount      # f_mount
./test/test_f_unmount    # f_unmount
```

Run all tests:
```bash
for i in $(find test -maxdepth 1 -name 'test_*' ! -name '*.c' -type f | sort); do echo "Running $i..."; ./$i || echo "FAILED: $i"; done
```

---

## Known Limitations

- Files are currently limited to one block (512 bytes) of data
- Maximum 64 inodes per disk
- Maximum filename length of 58 characters
- No user/group support — all files owned by root
- No symbolic links
- Mount support is basic — mounted file systems are read from disk but 
  changes may not persist across sessions

---

## References

- Tanenbaum, A. S., *Modern Operating Systems*, Chapter 4 — File Systems
- Linux Programmer's Manual — `open(2)`, `read(2)`, `write(2)`, `stat(2)`
- GNU C Library Documentation
- Claude (Anthropic) — used for debugging assistance and concept explanations