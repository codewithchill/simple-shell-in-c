#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[]) {
  // Flush after every printf
  setbuf(stdout, NULL);
  while (1){
    printf("\e[36m$\e[0m ");
    char command[1024];
    fgets(command, sizeof(command), stdin);
    command[strcspn(command, "\n")] = '\0';

    char *token = NULL;
    token = strtok(command, " ");
    char *token1 = strtok(NULL, " ");
    if (!strcmp("exit", token))
    {
      int exitCode;
      if (token1 == NULL || token1 == "0")
      {
        exitCode = 0;
      }
      exitCode = atoi(token1);
      return exitCode;
    }
    else {
      printf("%s: command not found\n", token);
    }
  }
  return 0;
}
