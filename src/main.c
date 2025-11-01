#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define ARRAY_LENGTH(arr) ((sizeof(arr)) / sizeof(arr[0]))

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
    char command[1024];
    fgets(command, sizeof(command), stdin);
    command[strcspn(command, "\n")] = '\0';

    if (!strncmp("exit", command, 4))
    {
      handle_Exit(command);
    }
    else if (!strncmp("echo", command, 4))
    {
      handle_ECHO(command);
    }
    else if (!strncmp("type", command, 4))
    {
      handle_TYPE(command, builtinCmd, ARRAY_LENGTH(builtinCmd));
    }
    else
    {
      printf("%s: command not found\n", command);
    }
  }
  return 0;
}

void handle_TYPE(char *command, const char **builtinCmd, const size_t n)
{
  char *cmd = strtok(command, " ");
  bool isFound = false;
  while (cmd != NULL)
  {
    cmd = strtok(NULL, " ");
    if (cmd == NULL)
    {
      return;
    }
    for (size_t i = 0; i < n; i++)
    {
      if ((strcmp(cmd, builtinCmd[i])) == 0)
      {
        printf("%s is a builtin command\n", cmd);
        isFound = true;
        // continue;
        break;
      }
    }
    if (!isFound)
    {
      printf("%s: not found\n", cmd);
    }
  }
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