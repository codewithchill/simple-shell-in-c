#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>

#define ARRAY_LENGTH(arr) ((sizeof(arr)) / sizeof(arr[0]))
#define _1KB_SIZE_ 1024
void handle_Exit(char *command);
void handle_ECHO(char *command);
void handle_TYPE(char *command, const char **builtinCmd, const size_t n);

int main(int argc, char *argv[])
{
  // Flush after every printf
  setbuf(stdout, NULL);
  const char *builtinCmd[] = {"echo", "exit", "type"};
  while (1)
  {
    printf("\e[36m$\e[0m ");
    char command[_1KB_SIZE_];
    fgets(command, sizeof(command), stdin);
    command[strcspn(command, "\n")] = '\0';

    if ((!strncmp("exit ", command, 5)) || (!strcmp("exit", command)))
    {
      handle_Exit(command);
    }
    else if ((!strncmp("echo ", command, 5)) || (!strcmp("echo", command)))
    {
      handle_ECHO(command);
    }
    else if ((!strncmp("type ", command, 5)) || !strcmp("type", command))
    {
      handle_TYPE(command, builtinCmd, ARRAY_LENGTH(builtinCmd));
    }
    else
    {
      char *cmd = strtok(command, " ");
      printf("%s: command not found\n", cmd);
    }
  }
  return 0;
}

void handle_TYPE(char *command, const char **builtinCmd, const size_t n)
{
  //* A copy of the command is needed because strtok modifies the string,
  //* and we need to use strtok_r (or equivalent) in the PATH loop,
  //* which operates on a separate copy.
  char *cmd_copy = strdup(command);
  if (!cmd_copy)
  {
    return;
  }
  //* Skip the "type" keyword
  strtok(command, " ");
  //* Get the first argument
  char *cmd = strtok(NULL, " ");
  while (cmd != NULL)
  {
    bool isFound = false;

    //* Check for builtin commands
    for (size_t i = 0; i < n; i++)
    {
      if ((strcmp(cmd, builtinCmd[i])) == 0)
      {
        printf("%s is a shell builtin\n", cmd);
        isFound = true;
        break; //* Break from the current for loop
      }
    }
    //* Now check for the PATH variable
    if (!isFound)
    {
      const char *path = getenv("PATH");
      if (path)
      {
        //* Use a local copy of path for tokenization
        char *pathCopy = strdup(path);
        if (pathCopy)
        {
          //* Use strtok_r for thread-safe/re-entrant tokenization
          //* to avoid interfering with the outer strtok for `cmd`
          char *saveptr_path = NULL;
          char *dir = strtok_r(pathCopy, ":", &saveptr_path);
          while (dir != NULL)
          {
            char full_path[_1KB_SIZE_];
            snprintf(full_path, sizeof(full_path), "%s/%s", dir, cmd);
            if (access(full_path, X_OK) == 0)
            {
              printf("%s is %s\n", cmd, full_path);
              isFound = true;
              break;
            }
            dir = strtok_r(NULL, ":", &saveptr_path);
          }
        }
        free(pathCopy);
      }
    }
    if (!isFound)
    {
      printf("%s: not found\n", cmd);
    }
    //* Move to the next command token
    cmd = strtok(NULL, " ");
  }
  //* Free the command copy used for the outer strtok
  free(cmd_copy);
}
void handle_ECHO(char *command)
{
  char *text = strtok(command, " ");
  while (text != NULL)
  {
    text = strtok(NULL, " ");
    if (text == NULL)
    {
      continue;
    }
    printf("%s ", text);
  }
  printf("\n");
}
void handle_Exit(char *command)
{
  char *returnCode;
  //* Discard the first command as it is simply "exit"
  strtok(command, " ");

  returnCode = strtok(NULL, " ");
  if (returnCode == NULL)
  {
    exit(EXIT_SUCCESS);
  }
  int exitCode;
  if ((strcmp(returnCode, "0") != 0) && (strcmp(returnCode, "1") != 0))
  {
    printf("Arguments of exit not suitable...\nExiting with error code (1).\n");
    exitCode = 1;
  }
  else
  {
    exitCode = atoi(returnCode);
  }
  exit(exitCode);
}