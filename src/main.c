#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/wait.h>

#define _1KB_ 1024
#define TOKEN_COUNT 32
#define ARRAY_LENGTH(arr) ((sizeof(arr)) / sizeof(arr[0]))

void handle_ECHO(char **command);
void handle_Exit(char **command);
void handle_TYPE(char **command);
void handle_PWD(char **command);
void handle_CD(char **command);

const char *builtinCmd[] = {"echo", "exit", "type", "pwd", "cd"};
const size_t nBuiltinCmd = ARRAY_LENGTH(builtinCmd);
void (*builtin_func[])(char **) = {
		&handle_ECHO,
		&handle_Exit,
		&handle_TYPE,
		&handle_PWD,
		&handle_CD};

void handleExecutable(char **args)
{
	pid_t pid = fork();
	if (pid < 0)
	{
		perror("Error");
		return;
	}
	if (pid == 0)
	{
		//* Child process
		if (execvp(args[0], args) == -1)
		{
			printf("%s: command not found\n", args[0]);
		}
		exit(EXIT_FAILURE);
	}
	else
	{
		//* Parent process
		int status;
		waitpid(pid, &status, 0);
	}
}
void handle_TYPE(char **command)
{
	if (command[1] == NULL)
	{
		fprintf(stderr, "type: missing operand\n");
		return;
	}
	int count = 1;
	bool isFound = false;
	while (command[count] != NULL)
	{
		//* Check if built-in command */
		for (size_t i = 0; i < nBuiltinCmd; i++)
		{
			if ((strcmp(command[count], builtinCmd[i])) == 0)
			{
				printf("%s is a shell builtin\n", command[count]);
				isFound = true;
				break;
			}
		}
		if (!isFound)
		{
			const char *path = getenv("PATH");
			if (path)
			{
				char *pathCopy = strdup(path);
				if (pathCopy)
				{
					char *saveptr_path = NULL;
					char *dir = strtok_r(pathCopy, ":", &saveptr_path);
					while (dir != NULL)
					{
						char full_path[_1KB_];
						snprintf(full_path, sizeof(full_path), "%s/%s", dir, command[count]);
						if (access(full_path, X_OK) == 0)
						{
							printf("%s is %s\n", command[count], full_path);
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
			printf("%s: not found\n", command[count]);
		}
		count++;
		isFound = false;
	}
}
void handle_ECHO(char **command)
{
	for (size_t i = 1; command[i] != NULL; i++)
	{
		printf("%s", command[i]);
		if (command[i + 1] != NULL)
		{
			printf(" ");
		}
	}
	printf("\n");
}
void handle_Exit(char **command)
{
	if (command[1] == NULL || (atoi(command[1]) == 0))
	{
		exit(EXIT_SUCCESS);
	}
	else
	{
		exit(EXIT_FAILURE);
	}
}
void handle_PWD(char **command)
{
	char cwd[_1KB_];
	if (getcwd(cwd, sizeof(cwd)) != NULL)
	{
		printf("%s\n", cwd);
	}
	else
	{
		perror("getcwd() error");
	}
}
void handle_CD(char **command)
{
	if (command[1] == NULL)
	{
		const char *homeDir = getenv("HOME");
		if (homeDir != NULL)
		{
			if (chdir(homeDir) != 0)
			{
				perror("cd");
			}
		}
		else
		{
			fprintf(stderr, "cd: HOME not set\n");
		}
	}
	else
	{
		if ((strncmp(command[1], "~", 1)) == 0)
		{
			const char *homeDir = getenv("HOME");
			if (homeDir != NULL)
			{
				char newPath[_1KB_];
				snprintf(newPath, sizeof(newPath), "%s%s", homeDir, command[1] + 1);
				if (chdir(newPath) != 0)
				{
					char buffer[_1KB_ + 4];
					snprintf(buffer, sizeof(buffer), "cd: %s", newPath);
					perror(buffer);
				}
				return;
			}
			else
			{
				fprintf(stderr, "cd: HOME not set\n");
				return;
			}
		}
		if (chdir(command[1]) != 0)
		{
			char buffer[_1KB_];
			snprintf(buffer, sizeof(buffer), "cd: %s", command[1]);
			perror(buffer);
		}
	}
}

void executeCommands(char **args)
{
	if (args[0] == NULL)
	{
		return;
	}
	//* Check for built-in commands
	for (size_t i = 0; i < nBuiltinCmd; i++)
	{
		if ((strcmp(args[0], builtinCmd[i])) == 0)
		{
			(*builtin_func[i])(args);
			return;
		}
	}
	//* If not a built-in command, handle as executable
	handleExecutable(args);
}
char **splitCommand(char *commandInput)
{
	int tokenCount = TOKEN_COUNT, position = 0;
	char **tokens = malloc(tokenCount * sizeof(char *));
	if (!tokens)
	{
		fprintf(stderr, "Error in memory allocation\n");
		exit(EXIT_FAILURE);
	}
	char *token = strtok(commandInput, " ");
	while (token != NULL)
	{
		tokens[position] = token;
		position++;
		if (position >= tokenCount - 1)
		{
			tokenCount += TOKEN_COUNT;
			char **dup_tokens = realloc(tokens, tokenCount * sizeof(char *));
			if (dup_tokens == NULL)
			{
				fprintf(stderr, "Error in memory allocation\n");
				free(tokens);
				exit(EXIT_FAILURE);
			}
			tokens = dup_tokens;
		}
		token = strtok(NULL, " ");
	}
	tokens[position] = NULL;
	return tokens;
}
void cmdLoop()
{
	char *inputCommand = NULL;
	char **args = NULL;
	while (1)
	{
		printf("\e[36m$\e[0m ");
		size_t memAlloced = 0;
		//* Get the input command
		if ((getline(&inputCommand, &memAlloced, stdin)) == -1)
		{
			perror("Sbash: getline");
			break;
		}
		//* Remove the trailing newline character
		inputCommand[strcspn(inputCommand, "\n")] = '\0';

		//* Split the command into arguments
		args = splitCommand(inputCommand);

		executeCommands(args);

		free(args);
		free(inputCommand);
		args = NULL;
		inputCommand = NULL;
	}
}

int main(int argc, char *argv[])
{
	// Flush after every printf
	setbuf(stdout, NULL);
	cmdLoop();
	return EXIT_SUCCESS;
}
