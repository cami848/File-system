/*
Name: Camille Lopez
Date: 5/03/2026
Description: This program implements a shell to work with the new file system.
*/

#include "fs.h"
#include "libparser.h"
#include "vfs.h"
#include <fcntl.h>
#include <grp.h>
#include <pwd.h>
#include <readline/history.h>
#include <readline/readline.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define ANSI_COLOR_RED "\x1b[31m"
#define ANSI_COLOR_GREEN "\x1b[32m"
#define ANSI_COLOR_YELLOW "\x1b[33m"
#define ANSI_COLOR_BLUE "\x1b[34m"
#define ANSI_COLOR_LIGHT_BLUE "\x1b[94m"
#define ANSI_COLOR_MAGENTA "\x1b[35m"
#define ANSI_COLOR_WHITE "\x1b[97m"
#define ANSI_COLOR_CYAN "\x1b[36m"
#define ANSI_COLOR_LIGHT_GREEN "\x1b[92m"
#define ANSI_COLOR_BROWN "\x1b[33m"
#define ANSI_COLOR_RESET "\x1b[0m"

// Readline-safe versions: \001...\002 hides escape bytes from cursor math
#define RL_COLOR_WHITE "\001\x1b[97m\002"
#define RL_COLOR_CYAN "\001\x1b[36m\002"
#define RL_COLOR_RESET "\001\x1b[0m\002"

/**
 * Function to free the memory in *cmd
 * @param cmd  Pointer to a struct Cmd object
 * @return void
 */
void free_cmd(struct Cmd *cmd) {
  // Frees cmd1_argv
  if (cmd->cmd1_argv) {
    for (int i = 0; cmd->cmd1_argv[i]; i++) {
      free(cmd->cmd1_argv[i]);
    }
    free(cmd->cmd1_argv);
    cmd->cmd1_argv = NULL;
  }
  // Frees cmd2_argv
  if (cmd->cmd2_argv) {
    for (int i = 0; cmd->cmd2_argv[i]; i++) {
      free(cmd->cmd2_argv[i]);
    }
    free(cmd->cmd2_argv);
    cmd->cmd2_argv = NULL;
  }
  // Frees cmd1_fds
  for (int i = 0; i < 3; i++) {
    if (cmd->cmd1_fds[i]) {
      free(cmd->cmd1_fds[i]);
      cmd->cmd1_fds[i] = NULL;
    }
  }
  // Frees cmd2_fds
  for (int i = 0; i < 3; i++) {
    if (cmd->cmd2_fds[i]) {
      free(cmd->cmd2_fds[i]);
      cmd->cmd2_fds[i] = NULL;
    }
  }
}

/**
 * Function handles redirects for first command
 * @param cmd  Pointer to a struct Cmd object
 * @return void
 */
void redirection_cmd1(struct Cmd *cmd) {
  int fd;
  // stdin <
  if (cmd->cmd1_fds[0] != NULL) {
    fd = open(cmd->cmd1_fds[0], O_RDONLY);
    if (fd < 0) {
      perror(cmd->cmd1_fds[0]);
      exit(1);
    }
    dup2(fd, STDIN_FILENO);
    close(fd);
  }

  // stdout 1>
  if (cmd->cmd1_fds[1] != NULL) {
    fd = open(cmd->cmd1_fds[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
      perror(cmd->cmd1_fds[1]);
      exit(1);
    }
    dup2(fd, STDOUT_FILENO);
    close(fd);
  }
  // stderr 2>
  if (cmd->cmd1_fds[2] != NULL) {
    fd = open(cmd->cmd1_fds[2], O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
      perror(cmd->cmd1_fds[2]);
      exit(1);
    }
    dup2(fd, STDERR_FILENO);
    close(fd);
  }
}

/**
 * Function handles redirects for second command
 * @param cmd  Pointer to a struct Cmd object
 * @return void
 */
void redirection_cmd2(struct Cmd *cmd) {
  int fd;
  // stdin <
  if (cmd->cmd2_fds[0] != NULL) {
    fd = open(cmd->cmd2_fds[0], O_RDONLY);
    if (fd < 0) {
      perror(cmd->cmd2_fds[0]);
      exit(1);
    }
    dup2(fd, STDIN_FILENO);
    close(fd);
  }

  // stdout 1>
  if (cmd->cmd2_fds[1] != NULL) {
    fd = open(cmd->cmd2_fds[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
      perror(cmd->cmd2_fds[1]);
      exit(1);
    }
    dup2(fd, STDOUT_FILENO);
    close(fd);
  }
  // stderr 2>
  if (cmd->cmd2_fds[2] != NULL) {
    fd = open(cmd->cmd2_fds[2], O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
      perror(cmd->cmd2_fds[2]);
      exit(1);
    }
    dup2(fd, STDERR_FILENO);
    close(fd);
  }
}

static vnode_t *find_path(const char *path) {
  if (path[0] == '/') {
    return find(fs_root, path);
  }
  return find(fs_cwd, path);
}

static vnode_t *parent_dir(const char *path) {
  char tmp[256];
  strncpy(tmp, path, 255);
  tmp[255] = '\0';
  // finds the last /
  char *slash = strrchr(tmp, '/');
  // there is no /
  if (slash == NULL) {
    return fs_cwd;
  }
  // slash is first character
  if (slash == tmp) {
    return fs_root;
  }
  // removes everything after last slash
  *slash = '\0';
  return find_path(tmp);
}

static const char *path_name(const char *path) {
  // finds the last slash
  const char *slash = strrchr(path, '/');
  if (slash) {
    return slash + 1;
  } else
    return path;
}

static void print_mode(uint32_t mode) {
  char c;
  if ((mode & S_IFMT) == S_IFDIR) {
    c = 'd';
  } else {
    c = '-';
  }
  printf("%c", c);
  if (mode & S_IRUSR) {
    c = 'r';
  } else {
    c = '-';
  }
  printf("%c", c);
  if (mode & S_IWUSR) {
    c = 'w';
  } else {
    c = '-';
  }
  printf("%c", c);
  if (mode & S_IXUSR) {
    c = 'x';
  } else {
    c = '-';
  }
  printf("%c", c);
  if (mode & S_IRGRP) {
    c = 'r';
  } else {
    c = '-';
  }
  printf("%c", c);
  if (mode & S_IWGRP) {
    c = 'w';
  } else {
    c = '-';
  }
  printf("%c", c);
  if (mode & S_IXGRP) {
    c = 'x';
  } else {
    c = '-';
  }
  printf("%c", c);
  if (mode & S_IROTH) {
    c = 'r';
  } else {
    c = '-';
  }
  printf("%c", c);
  if (mode & S_IWOTH) {
    c = 'w';
  } else {
    c = '-';
  }
  printf("%c", c);
  if (mode & S_IXOTH) {
    c = 'x';
  } else {
    c = '-';
  }
  printf("%c", c);
}

int main(int argc, char *argv[]) {
  char hostname[100];
  char cwd[200];
  struct passwd *pw = getpwuid(geteuid());
  gethostname(hostname, sizeof(hostname) - 1);
  getcwd(cwd, sizeof(cwd) - 1);
  hostname[sizeof(hostname) - 1] = '\0';
  cwd[sizeof(cwd) - 1] = '\0';
  using_history();
  stifle_history(500);

  printf(
      ANSI_COLOR_WHITE
      "*" ANSI_COLOR_LIGHT_BLUE " " ANSI_COLOR_WHITE "C" ANSI_COLOR_LIGHT_BLUE
      "a" ANSI_COLOR_WHITE "m" ANSI_COLOR_LIGHT_BLUE "i" ANSI_COLOR_WHITE
      "l" ANSI_COLOR_LIGHT_BLUE "l" ANSI_COLOR_WHITE "e" ANSI_COLOR_LIGHT_BLUE
      "'" ANSI_COLOR_WHITE "s" ANSI_COLOR_LIGHT_BLUE " " ANSI_COLOR_WHITE
      "S" ANSI_COLOR_LIGHT_BLUE "h" ANSI_COLOR_WHITE "e" ANSI_COLOR_LIGHT_BLUE
      "l" ANSI_COLOR_WHITE "l" ANSI_COLOR_LIGHT_BLUE " " ANSI_COLOR_WHITE
      "*" ANSI_COLOR_RESET "\n");
  printf(ANSI_COLOR_WHITE " ----------------- " ANSI_COLOR_RESET "\n");

  const char *disk_name = "DISK";
  if (argc == 2) {
    disk_name = argv[1];
  };
  if (access(disk_name, F_OK) != 0) {
    fprintf(stderr, "Disk '%s' not found. Please run ./format\n", disk_name);
    return 1;
  }
  if (init_fs(disk_name) < 0) {
    return 1;
  }
  fs_cwd = fs_root;

  while (1) {
    // prints a prompt that displays the machine name,
    // the current working directory, and current user
    char prompt[512];
    struct Cmd cmd = {0};
    getcwd(cwd, sizeof(cwd) - 1);
    snprintf(prompt, sizeof(prompt),
             RL_COLOR_WHITE "%s@" RL_COLOR_CYAN "%s:" RL_COLOR_WHITE
                            "%s" RL_COLOR_CYAN " <3 " RL_COLOR_RESET,
             pw->pw_name, hostname, cwd);
    char *input = readline(prompt); // Gets user input
    if (input == NULL) {            // Check if input is NULL (Ctrl+D)
      printf("\n");
      cleanup_fs();
      break;
    }

    char *history_copy = strdup(input);
    get_command(input, &cmd);

    if (cmd.cmd1_argv[0] == NULL) { // Check if there is no command
      goto free;
    }
    if (history_copy[0] != '\0') {
      add_history(history_copy); // Saves user history
    }
    if (cmd.cmd1_fds[1] != NULL) {
      int fd[2];
      pipe(fd);

      pid_t pid = fork();
      if (pid == 0) {
        close(fd[0]);
        dup2(fd[1], STDOUT_FILENO);
        close(fd[1]);
        if (strcmp(cmd.cmd1_argv[0], "cat") == 0 && cmd.cmd1_argv[1] != NULL) {
          for (int i = 1; cmd.cmd1_argv[i] != NULL; i++) {
            vnode_t *cat_path = find_path(cmd.cmd1_argv[i]);
            if (cat_path == NULL) {
              fprintf(stderr, "cat: %s not found.\n", cmd.cmd1_argv[i]);
              continue;
            }
            if (cat_path->type == TYPE_DIR) {
              fprintf(stderr, "cat: %s is a directory.\n", cmd.cmd1_argv[i]);
              continue;
            }
            vstat_t stats;
            f_stat(cat_path, 0, &stats);
            int cfd = f_open(parent_dir(cmd.cmd1_argv[i]),
                             path_name(cmd.cmd1_argv[i]), O_RDONLY);
            char *buffer = (char *)malloc(stats.st_size + 1);
            if (buffer == NULL) {
              f_close(cat_path, cfd);
              continue;
            }
            buffer[stats.st_size] = '\0';
            f_read(cat_path, buffer, stats.st_size, 1, cfd);
            printf("%s", buffer);
            f_close(cat_path, cfd);
            free(buffer);
          }
          fflush(stdout);
          _exit(0);
        }
        if (strcmp(cmd.cmd1_argv[0], "echo") == 0) {
          for (int i = 1; cmd.cmd1_argv[i] != NULL; i++) {
            if (i > 1)
              printf(" ");
            printf("%s", cmd.cmd1_argv[i]);
          }
          printf("\n");
          fflush(stdout);
          _exit(0);
        }
        if (strcmp(cmd.cmd1_argv[0], "ls") == 0) {
          vnode_t *ls_dir = fs_cwd;
          const char *ls_flag = NULL;
          for (int i = 1; cmd.cmd1_argv[i] != NULL; i++) {
            if (cmd.cmd1_argv[i][0] == '-') {
              ls_flag = cmd.cmd1_argv[i];
            } else {
              ls_dir = find_path(cmd.cmd1_argv[i]);
              if (ls_dir == NULL) {
                fprintf(stderr, "ls: %s not found\n", cmd.cmd1_argv[i]);
                fflush(stderr);
                _exit(1);
              }
            }
          }
          vfd_t lfd = f_opendir(ls_dir);
          vdir_t *entry = f_readdir(ls_dir, lfd);
          if (ls_flag == NULL) {
            while (entry && entry->valid == 1) {
              if (strcmp(entry->filename, ".") != 0 &&
                  strcmp(entry->filename, "..") != 0) {
                if (entry->type == TYPE_DIR) {
                  printf("%s/ ", entry->filename);
                } else {
                  printf("%s ", entry->filename);
                }
              }
              vdir_t *prev = entry;
              entry = f_readdir(ls_dir, lfd);
              free(prev);
            }
            printf("\n");
          } else if (strcmp(ls_flag, "-l") == 0) {
            while (entry && entry->valid == 1) {
              if (strcmp(entry->filename, ".") == 0 ||
                  strcmp(entry->filename, "..") == 0) {
                vdir_t *prev = entry;
                entry = f_readdir(ls_dir, lfd);
                free(prev);
                continue;
              }
              inode_t inode;
              read_inode(entry->inode_num, &inode);
              time_t t = inode.mtime;
              char timebuf[32];
              strftime(timebuf, sizeof(timebuf), "%b %d %H:%M", localtime(&t));
              struct passwd *pw = getpwuid(inode.uid);
              struct group *gr = getgrgid(inode.gid);
              char uid_buf[16], gid_buf[16];
              snprintf(uid_buf, sizeof(uid_buf), "%u", inode.uid);
              snprintf(gid_buf, sizeof(gid_buf), "%u", inode.gid);
              const char *uname = pw ? pw->pw_name : uid_buf;
              const char *gname = gr ? gr->gr_name : gid_buf;
              print_mode(inode.mode);
              const char *suffix;
              if (entry->type == TYPE_DIR) {
                suffix = "/";
              } else {
                suffix = "";
              }
              printf(" %s %s %5u %s %s%s\n", uname, gname, inode.size, timebuf,
                     entry->filename, suffix);
              vdir_t *prev = entry;
              entry = f_readdir(ls_dir, lfd);
              free(prev);
            }
            printf("\n");
          } else if (strcmp(ls_flag, "-a") == 0) {
            while (entry && entry->valid == 1) {
              if (entry->type == TYPE_DIR) {
                printf("%s/ ", entry->filename);
              } else {
                printf("%s ", entry->filename);
              }
              vdir_t *prev = entry;
              entry = f_readdir(ls_dir, lfd);
              free(prev);
            }
            printf("\n");
          }
          fflush(stdout);
          f_closedir(ls_dir, lfd);
          _exit(0);
        }
        execvp(cmd.cmd1_argv[0], cmd.cmd1_argv);
        _exit(1);
      } else {
        close(fd[1]);
        waitpid(pid, NULL, 0);

        char buf[512];
        ssize_t n;
        vfd_t vfd;
        vnode_t *node;
        // handles >> (appending)
        // file exists
        if (cmd.append) {
          vnode_t *existing = find_path(cmd.cmd1_fds[1]);
          if (existing != NULL) {
            vfd = f_open(parent_dir(cmd.cmd1_fds[1]),
                         path_name(cmd.cmd1_fds[1]), O_WRONLY | O_APPEND);
            node = existing;
          } else {
            // file does not exist
            vfd = f_open(parent_dir(cmd.cmd1_fds[1]),
                         path_name(cmd.cmd1_fds[1]), O_CREAT | O_WRONLY);
            node = find_path(cmd.cmd1_fds[1]);
          }
        } else {
          // handles > (overwriting)
          vnode_t *existing = find_path(cmd.cmd1_fds[1]);
          if (existing != NULL) {
            vfd = f_open(parent_dir(cmd.cmd1_fds[1]),
                         path_name(cmd.cmd1_fds[1]), O_WRONLY | O_TRUNC);
            node = existing;
          } else {
            // file does not exist
            vfd = f_open(parent_dir(cmd.cmd1_fds[1]),
                         path_name(cmd.cmd1_fds[1]), O_CREAT | O_WRONLY);
            node = find_path(cmd.cmd1_fds[1]);
          }
        }
        while ((n = read(fd[0], buf, sizeof(buf))) > 0) {
          f_write(node, buf, n, vfd);
        }
        close(fd[0]);
        f_close(node, vfd);
      }
      goto free;
    }

    if (strcmp(cmd.cmd1_argv[0], "ls") == 0) {
      vnode_t *ls_dir = fs_cwd;
      const char *ls_flag = NULL;
      for (int i = 1; cmd.cmd1_argv[i] != NULL; i++) {
        if (cmd.cmd1_argv[i][0] == '-') {
          ls_flag = cmd.cmd1_argv[i];
        } else {
          ls_dir = find_path(cmd.cmd1_argv[i]);
          if (ls_dir == NULL) {
            fprintf(stderr, "ls: %s not found\n", cmd.cmd1_argv[i]);
            goto free;
          }
          if (ls_dir->type != TYPE_DIR) {
            fprintf(stderr, "ls: %s is not a directory\n", cmd.cmd1_argv[i]);
            goto free;
          }
        }
      }
      vfd_t fd = f_opendir(ls_dir);
      vdir_t *entry = f_readdir(ls_dir, fd);
      if (ls_flag == NULL) {
        while (entry && entry->valid == 1) {
          // skips the . and .. entries
          if ((strcmp(entry->filename, ".") == 0) ||
              (strcmp(entry->filename, "..") == 0)) {
            vdir_t *prev = entry;
            entry = f_readdir(ls_dir, fd);
            free(prev);
            continue;
          }
          if (entry->type == TYPE_DIR) {
            printf("%s/ ", entry->filename);
          } else {
            printf("%s ", entry->filename);
          }
          vdir_t *prev = entry;
          entry = f_readdir(ls_dir, fd);
          free(prev);
        }
        printf("\n");
        f_closedir(ls_dir, fd);
        goto free;
      }
      if (strcmp(ls_flag, "-l") == 0) {
        while (entry && entry->valid == 1) {
          if ((strcmp(entry->filename, ".") == 0) ||
              (strcmp(entry->filename, "..") == 0)) {
            vdir_t *prev = entry;
            entry = f_readdir(ls_dir, fd);
            free(prev);
            continue;
          }
          inode_t inode;
          read_inode(entry->inode_num, &inode);
          time_t t = inode.mtime;
          char timebuf[32];
          strftime(timebuf, sizeof(timebuf), "%b %d %H:%M", localtime(&t));
          struct passwd *pw = getpwuid(inode.uid);
          struct group *gr = getgrgid(inode.gid);
          char uid_buf[16], gid_buf[16];
          snprintf(uid_buf, sizeof(uid_buf), "%u", inode.uid);
          snprintf(gid_buf, sizeof(gid_buf), "%u", inode.gid);
          const char *uname;
          if (pw) {
            uname = pw->pw_name;
          } else {
            uname = uid_buf;
          }
          const char *gname;
          if (gr) {
            gname = gr->gr_name;
          } else {
            gname = gid_buf;
          }
          print_mode(inode.mode);
          const char *suffix;
          if (entry->type == TYPE_DIR) {
            suffix = "/";
          } else {
            suffix = "";
          }
          printf(" %s %s %5u %s %s%s\n", uname, gname, inode.size, timebuf,
                 entry->filename, suffix);
          vdir_t *prev = entry;
          entry = f_readdir(ls_dir, fd);
          free(prev);
        }
      } else if (strcmp(ls_flag, "-a") == 0) {
        while (entry && entry->valid == 1) {
          if (entry->type == TYPE_DIR) {
            printf("%s/ ", entry->filename);
          } else {
            printf("%s ", entry->filename);
          }
          vdir_t *prev = entry;
          entry = f_readdir(ls_dir, fd);
          free(prev);
        }
        printf("\n");
        f_closedir(ls_dir, fd);
        goto free;
      }
      printf("\n");
      f_closedir(ls_dir, fd);
      goto free;
    }

    if (strcmp(cmd.cmd1_argv[0], "touch") == 0) {

      if (cmd.cmd1_argv[1] == NULL) {
        fprintf(stderr, "touch: missing filename\n");
      } else {
        vnode_t *existing = find_path(cmd.cmd1_argv[1]);
        if (existing != NULL) {
          inode_t inode;
          read_inode(existing->inode, &inode);
          inode.mtime = (uint32_t)time(NULL);
          write_inode(existing->inode, &inode);
        } else {
          vnode_t *parent = parent_dir(cmd.cmd1_argv[1]);
          vfd_t fd =
              f_open(parent, path_name(cmd.cmd1_argv[1]), O_CREAT | O_WRONLY);
          if (fd < 0) {
            if (fs_errno == ENAMETOOLONG)
              fprintf(stderr, "touch: file name too long\n");
            else
              fprintf(stderr, "touch: could not create file\n");
          } else {
            f_close(parent, fd);
          }
        }
      }
      goto free;
    }
    // Retrieve information about a file or directory
    if (strcmp(cmd.cmd1_argv[0], "stat") == 0) {

      if (cmd.cmd1_argv[1] == NULL) {
        fprintf(stderr, "stat: missing filename\n");
        goto free;
      }
      vstat_t stats;

      vnode_t *target = find_path(cmd.cmd1_argv[1]);
      if (target == NULL) {
        fprintf(stderr, "stat: %s not found\n", cmd.cmd1_argv[1]);
        goto free;
      }
      if (f_stat(target, 0, &stats) < 0) {
        fprintf(stderr, "stat: could not stat file.\n");
        goto free;
      }
      printf("---- Stats ----\n");
      const char *type_str;
      if (stats.st_type == TYPE_DIR) {
        type_str = "directory";
      } else {
        type_str = "file";
      }
      printf("type: %s\n", type_str);
      printf("size: %d\n", stats.st_size);
      printf("inode: %d\n", stats.st_inode);
      printf("number of blocks: %d\n", stats.st_blocks);
      printf("perms: %o\n", stats.st_perms);
      goto free;
    }

    if (strcmp(cmd.cmd1_argv[0], "pwd") == 0) {
      print_path(fs_cwd);
      printf("\n");
      goto free;
    }

    if (strcmp(cmd.cmd1_argv[0], "mv") == 0) {

      if (cmd.cmd1_argv[1] == NULL || cmd.cmd1_argv[2] == NULL) {
        fprintf(stderr, "Usage: mv [old name] [new name]\n");
        goto free;
      } else {
        vnode_t *node = find_path(cmd.cmd1_argv[1]);
        if (node == NULL) {
          fprintf(stderr, "mv: %s not found.\n", cmd.cmd1_argv[1]);
          goto free;
        }
        vnode_t *dest = find_child(parent_dir(cmd.cmd1_argv[2]),
                                   path_name(cmd.cmd1_argv[2]));
        if (dest != NULL) {
          fprintf(stderr, "mv: %s already exists.\n", cmd.cmd1_argv[2]);
          goto free;
        }
        strncpy(node->name, path_name(cmd.cmd1_argv[2]), 254);
        node->name[254] = '\0';
        inode_t parent_inode;
        read_inode(node->parent->inode, &parent_inode);
        uint8_t buf[BLOCK_SIZE];
        int count = BLOCK_SIZE / sizeof(dir_entry_t);
        for (int b = 0; b < N_DBLOCKS; b++) {
          if (parent_inode.dblocks[b] == 0)
            break;
          memset(buf, 0, BLOCK_SIZE);
          fseek(disk, parent_inode.dblocks[b] * BLOCK_SIZE, SEEK_SET);
          fread(buf, BLOCK_SIZE, 1, disk);
          dir_entry_t *entries = (dir_entry_t *)buf;
          int found = 0;
          for (int i = 0; i < count; i++) {
            if (strcmp(entries[i].name, path_name(cmd.cmd1_argv[1])) == 0) {
              strncpy(entries[i].name, path_name(cmd.cmd1_argv[2]), 58);
              entries[i].name[58] = '\0';
              found = 1;
              break;
            }
          }
          if (found) {
            fseek(disk, parent_inode.dblocks[b] * BLOCK_SIZE, SEEK_SET);
            fwrite(buf, BLOCK_SIZE, 1, disk);
            fflush(disk);
            break;
          }
        }
        goto free;
      }
    }

    // change directory
    if (strcmp(cmd.cmd1_argv[0], "cd") == 0) {
      if (cmd.cmd1_argv[1] == NULL) {
        fs_cwd = fs_root;
        goto free;
      } else {
        if (strcmp(cmd.cmd1_argv[1], "..") == 0) {
          if (fs_cwd->parent != NULL) {
            fs_cwd = fs_cwd->parent;
          }
          goto free;
        } else if (strcmp(cmd.cmd1_argv[1], ".") == 0) {
          goto free;
        } else {
          vnode_t *next = find_path(cmd.cmd1_argv[1]);
          if (next == NULL) {
            fprintf(stderr, "cd: %s does not exist.\n", cmd.cmd1_argv[1]);
            goto free;
          }
          if (next->type != TYPE_DIR) {
            fprintf(stderr, "cd: %s is not a directory.\n", cmd.cmd1_argv[1]);
            goto free;
          }
          fs_cwd = next;
          goto free;
        }
      }
    }

    if (strcmp(cmd.cmd1_argv[0], "mkdir") == 0) {
      if (cmd.cmd1_argv[1] == NULL) {
        fprintf(stderr, "mkdir: missing directory name.\n");
        goto free;
      } else {

        if (f_mkdir(parent_dir(cmd.cmd1_argv[1]), path_name(cmd.cmd1_argv[1])) <
            0) {
          if (fs_errno == ENAMETOOLONG)
            fprintf(stderr, "mkdir: directory name too long\n");
          else
            fprintf(stderr, "mkdir: could not create directory.\n");
        }
      }
      goto free;
    }

    if (strcmp(cmd.cmd1_argv[0], "cat") == 0) {
      if (cmd.cmd1_argv[1] == NULL) {
        fprintf(stderr, "cat: missing file name.\n");
        goto free;
      }
      for (int i = 1; cmd.cmd1_argv[i] != NULL; i++) {
        vnode_t *node = find_path(cmd.cmd1_argv[i]);
        if (node == NULL) {
          fprintf(stderr, "cat: %s not found.\n", cmd.cmd1_argv[i]);
          continue;
        }
        if (node->type == TYPE_DIR) {
          fprintf(stderr, "cat: %s is a directory.\n", cmd.cmd1_argv[i]);
          continue;
        }
        vstat_t stats;
        f_stat(node, 0, &stats);
        int size = stats.st_size;

        int fd = f_open(parent_dir(cmd.cmd1_argv[i]),
                        path_name(cmd.cmd1_argv[i]), O_RDONLY);
        if (fd < 0) {
          fprintf(stderr, "cat: cannot open file.\n");
          continue;
        }
        char *buf = (char *)malloc(size + 1);
        buf[size] = '\0';
        f_read(node, buf, size, 1, fd);
        printf("%s", buf);
        f_close(node, fd);
        free(buf);
      }
      goto free;
    }

    if (strcmp(cmd.cmd1_argv[0], "rm") == 0) {
      if (cmd.cmd1_argv[1] == NULL) {
        fprintf(stderr, "rm: missing file name.\n");
        goto free;
      } else {
        vnode_t *node = find_path(cmd.cmd1_argv[1]);
        if (node == NULL) {
          fprintf(stderr, "rm: %s not found.\n", cmd.cmd1_argv[1]);
          goto free;
        }
        if (node->type == TYPE_DIR) {
          fprintf(stderr, "rm: %s is a directory. Use rmdir.\n",
                  cmd.cmd1_argv[1]);
          goto free;
        }
        if (f_remove(node, -1) < 0) {
          fprintf(stderr, "rm: Could not remove %s\n", cmd.cmd1_argv[1]);
        }
      }
      goto free;
    }

    if (strcmp(cmd.cmd1_argv[0], "rmdir") == 0) {
      if (cmd.cmd1_argv[1] == NULL) {
        fprintf(stderr, "rmdir: missing dir name.\n");
        goto free;
      } else {

        if (f_rmdir(parent_dir(cmd.cmd1_argv[1]), path_name(cmd.cmd1_argv[1])) <
            0) {
          if (fs_errno == ENOTDIR)
            fprintf(stderr, "rmdir: %s is not a directory\n", cmd.cmd1_argv[1]);
          else
            fprintf(stderr, "rmdir: Could not remove %s\n", cmd.cmd1_argv[1]);
        }
      }
      goto free;
    }

    if (strcmp(cmd.cmd1_argv[0], "echo") == 0) {
      int i = 1;
      while (cmd.cmd1_argv[i] != NULL) {
        if (i > 1) {
          printf(" "); // space between words
        }
        printf("%s", cmd.cmd1_argv[i]);
        i++;
      }
      printf("\n");
      goto free;
    }
    // changes the permissions mode of a file. Support absolute mode and
    // symbolic mode.
    if (strcmp(cmd.cmd1_argv[0], "chmod") == 0) {
      if (cmd.cmd1_argv[1] == NULL || cmd.cmd1_argv[2] == NULL) {
        fprintf(stderr, "chmod: missing arguments\n");
        fprintf(stderr, "Usage: chmod [mode] [filename].\n");
        goto free;
      }
      // symbolic mode
      if (strchr(cmd.cmd1_argv[1], '+') || strchr(cmd.cmd1_argv[1], '-') ||
          strchr(cmd.cmd1_argv[1], '=')) {
        char *op = strchr(cmd.cmd1_argv[1], '+');
        if (!op)
          op = strchr(cmd.cmd1_argv[1], '-');
        if (!op)
          op = strchr(cmd.cmd1_argv[1], '=');

        uint32_t mask = 0;
        for (char *c = cmd.cmd1_argv[1]; c < op; c++) {

          if (*c == 'u') {
            mask |= S_IRUSR | S_IWUSR | S_IXUSR;
          } else if (*c == 'g') {
            mask |= S_IRGRP | S_IWGRP | S_IXGRP;
          } else if (*c == 'o') {
            mask |= S_IROTH | S_IWOTH | S_IXOTH;
          } else if (*c == 'a') {
            mask |= S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IWGRP | S_IXGRP |
                    S_IROTH | S_IWOTH | S_IXOTH;
          }
        }
        uint32_t perm_mask = 0;
        for (char *c = op + 1; *c != '\0'; c++) {
          if (*c == 'r') {
            perm_mask |= S_IRUSR | S_IRGRP | S_IROTH;
          } else if (*c == 'w') {
            perm_mask |= S_IWUSR | S_IWGRP | S_IWOTH;
          } else if (*c == 'x') {
            perm_mask |= S_IXUSR | S_IXGRP | S_IXOTH;
          }
        }
        uint32_t final_mask = mask & perm_mask;
        vnode_t *vnode = find_path(cmd.cmd1_argv[2]);
        if (vnode == NULL) {
          fprintf(stderr, "chmod: file not found.\n");
          goto free;
        }
        inode_t inode;
        read_inode(vnode->inode, &inode);
        if (*op == '+') {
          inode.mode |= final_mask;
        } else if (*op == '-') {
          inode.mode &= ~final_mask;
        } else if (*op == '=') {
          inode.mode &= ~mask;
          inode.mode |= final_mask;
        }
        vnode->permissions = inode.mode;
        write_inode(vnode->inode, &inode);
        goto free;
      }
      // absolute mode
      else {
        vnode_t *vnode = find_path(cmd.cmd1_argv[2]);
        if (vnode == NULL) {
          fprintf(stderr, "chmod: file not found.\n");
          goto free;
        }
        inode_t inode;
        read_inode(vnode->inode, &inode);
        uint32_t old_mode = inode.mode;
        uint32_t new_mode = strtol(cmd.cmd1_argv[1], NULL, 8);
        inode.mode = (old_mode & __S_IFMT) | new_mode;
        vnode->permissions = inode.mode;
        write_inode(vnode->inode, &inode);
        goto free;
      }
    }
    
    if (strcmp(cmd.cmd1_argv[0], "mount") == 0) {
      if (cmd.cmd1_argv[1] == NULL || cmd.cmd1_argv[2] == NULL) {
        fprintf(stderr, "mount: usage: mount <sourcefile> <mountpoint>\n");
        goto free;
      }
      if (f_mount(fs_cwd, cmd.cmd1_argv[1], cmd.cmd1_argv[2]) < 0) {
        fprintf(stderr, "mount: could not mount %s\n", cmd.cmd1_argv[1]);
      }
      goto free;
    }

    if (strcmp(cmd.cmd1_argv[0], "umount") == 0) {
      if (cmd.cmd1_argv[1] == NULL) {
        fprintf(stderr, "umount: missing mountpoint\n");
        goto free;
      }
      if (f_unmount(fs_cwd, cmd.cmd1_argv[1]) < 0) {
        fprintf(stderr, "umount: could not unmount %s\n", cmd.cmd1_argv[1]);
      }
      goto free;
    }
    // Check if the first argument is "exit" to terminate the program
    if (strcmp(cmd.cmd1_argv[0], "exit") == 0) {
      free(history_copy);
      free_cmd(&cmd);
      free(input);
      cleanup_fs(); // frees allocated memory
      break;
    }

    // If there is no second command
    if (cmd.cmd2_argv == NULL) {
      pid_t pid;
      pid = fork();             // create new process
      if (pid == 0) {           /* child */
        redirection_cmd1(&cmd); // if command has re-directions
        if (execvp(cmd.cmd1_argv[0], cmd.cmd1_argv) < 0) {
          printf("%s: Command not found.\n", cmd.cmd1_argv[0]);
          exit(1);
        }

      } else { /*parent*/
        int status;
        // wait for child to exit
        waitpid(pid, &status, 0);
        if (WIFSIGNALED(status)) {
          int signal = WTERMSIG(status);
          printf("Abnormal termination: %s\n", strsignal(signal));
          if (WCOREDUMP(status)) {
            printf("core dumped\n");
          }
        }
      }
    }
  free:
    free_cmd(&cmd);
    free(history_copy);
    free(input);
  }
}