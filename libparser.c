/*
Name: Camille Lopez
Date: 02/1/2026
Description: This program implements a function that parses command line input.
*/

#include "libparser.h"
#include <cstring>

#define MAX_ARGS 64

/**
 * Function to parse command line input
 * @param line  Pointer to the command line input
 * @param cmdline  Pointer to a strcut Cmd object
 * @return void
 */
void get_command(char *line, struct Cmd *cmdline) {
  char *cmd1;
  char *cmd2;
  char *pipe;
  char *token;

  // Initialize to NULL
  cmdline->cmd1_argv = NULL;
  cmdline->cmd2_argv = NULL;
  cmdline->bg = 0;
  cmdline->append = 0;

  for (int i = 0; i < 3; i++) {
    cmdline->cmd1_fds[i] = NULL;
    cmdline->cmd2_fds[i] = NULL;
  }

  cmdline->cmd1_argv = (char **)malloc(sizeof(char *) * MAX_ARGS);

  // Command is split into two parts if there is a pipe
  pipe = strchr(line, '|');
  cmd1 = line;
  cmd2 = NULL;
  if (pipe) {
    *pipe = '\0';
    cmd2 = pipe + 1;
  }
  int argc = 0;
  // Tokenizes the first part of the command
  token = strtok(cmd1, " \t\n");
  while (token && argc < MAX_ARGS - 1) {
    if (strcmp(token, "<") == 0) {
      token = strtok(NULL, " \t\n");
      cmdline->cmd1_fds[0] = strdup(token);
      token = strtok(NULL, " \t\n");
      continue;
    } else if (strcmp(token, ">>") == 0) {
      token = strtok(NULL, " \t\n");
      cmdline->cmd1_fds[1] = strdup(token);
      cmdline->append = 1;
      token = strtok(NULL, " \t\n");
      continue;
    } else if (strcmp(token, ">") == 0 || strcmp(token, "1>") == 0) {
      token = strtok(NULL, " \t\n");
      cmdline->cmd1_fds[1] = strdup(token);
      token = strtok(NULL, " \t\n");
      continue;
    } else if (strcmp(token, "2>") == 0) {
      token = strtok(NULL, " \t\n");
      cmdline->cmd1_fds[2] = strdup(token);
      token = strtok(NULL, " \t\n");
      continue;
    } else if (strcmp(token, "&") == 0) {
      cmdline->bg = 1;
      token = strtok(NULL, " \t\n");
      continue;
    } else {
      cmdline->cmd1_argv[argc++] = strdup(token);
      token = strtok(NULL, " \t\n");
    }
  }
  if (argc > 0 && strcmp(cmdline->cmd1_argv[argc - 1], "&") == 0) {
    free(cmdline->cmd1_argv[argc - 1]);
    cmdline->cmd1_argv[argc - 1] = NULL;
  }
  cmdline->cmd1_argv[argc] = NULL;

  // Tokenizes the second part of the command
  if (cmd2) {
    cmdline->cmd2_argv = (char **)malloc(sizeof(char *) * MAX_ARGS);
    argc = 0;
    token = strtok(cmd2, " \t\n");
    while (token && argc < MAX_ARGS - 1) {

      if (strcmp(token, "<") == 0) {
        token = strtok(NULL, " \t\n");
        cmdline->cmd2_fds[0] = strdup(token);
        token = strtok(NULL, " \t\n");
        continue;
      } else if (strcmp(token, ">") == 0 || strcmp(token, "1>") == 0) {
        token = strtok(NULL, " \t\n");
        cmdline->cmd2_fds[1] = strdup(token);
        token = strtok(NULL, " \t\n");
        continue;
      } else if (strcmp(token, "2>") == 0) {
        token = strtok(NULL, " \t\n");
        cmdline->cmd2_fds[2] = strdup(token);
        token = strtok(NULL, " \t\n");
        continue;
      } else {
        cmdline->cmd2_argv[argc++] = strdup(token);
      }
      token = strtok(NULL, " \t\n");
    }
    if (argc > 0 && strcmp(cmdline->cmd2_argv[argc - 1], "&") == 0) {
      free(cmdline->cmd2_argv[argc - 1]);
      cmdline->cmd2_argv[argc - 1] = NULL;
    }
    cmdline->cmd2_argv[argc] = NULL;
  }
}
int main() {}