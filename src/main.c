#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void handleExit(char *command);
void handleECHO(char *command);

int main(int argc, char *argv[])
{
  // Flush after every printf
  setbuf(stdout, NULL);
  while (1)
  {
    printf("\e[36m$\e[0m ");
    char command[1024];
    fgets(command, sizeof(command), stdin);
    command[strcspn(command, "\n")] = '\0';

    if (!strncmp("exit", command, 4))
    {
      handleExit(command);
    }
    else if (!strncmp("echo", command, 4))
    {
      handleECHO(command);
    }
    else
    {
      printf("%s: command not found\n", command);
    }
  }
  return 0;
}
void handleECHO(char *command)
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
void handleExit(char *command)
{
  char *mainFunc;
  char *returnCode;
  mainFunc = strtok(command, " ");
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