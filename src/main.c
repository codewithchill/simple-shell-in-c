#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stddef.h>

// #define _DEBUG_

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
	char **tokens = calloc(tokenCount, sizeof(char *));
	if (!tokens)
	{
		fprintf(stderr, "\e[31mDANGER\e[0m: Error in memory allocation\n");
		exit(EXIT_FAILURE);
	}

	char *tokenStart, *tokenEnd, *tokenNextStart;
	for (int i = 0; commandInput[i] != '\0'; i++)
	{
#ifdef _DEBUG_
		printf("\e[36mEntered loop with i = %d, with commandInput[i] = %c, and command string = [%s]\e[0m\n", i, commandInput[i], &(commandInput[i]));
#endif
		if ((commandInput[i] == '\'') || (commandInput[i] == '\"'))
		{
#ifdef _DEBUG_
			printf("\e[36mEntered if statement for quotes\e[0m\n");
#endif
			char *nextQuote = NULL;
			if (commandInput[i] == '\'')
			{
#ifdef _DEBUG_
				printf("\e[36mEntered if statement for single quotes\e[0m\n");
#endif
				nextQuote = strchr(&(commandInput[i + 1]), '\'');

#ifdef _DEBUG_
				printf("\e[36mnextQuote = [%s] [%p]\e[0m\n", nextQuote, nextQuote);
#endif

				if ((nextQuote != NULL) && (*(nextQuote + 1) == '\''))
				{

#ifdef _DEBUG_
					printf("\e[36mEntered if statement under single quotes\e[0m\n");
#endif
					if (*(nextQuote + 2) == '\0')
					{
#ifdef _DEBUG_
						printf("\e[36mdetected EOF under if\e[0m\n");
#endif
						free(tokens);
						return NULL;
					}
					*nextQuote = *(nextQuote + 2);
					while (*nextQuote != '\'')
					{
						nextQuote++;
						*nextQuote = *(nextQuote + 2);
					}
					char *temp = nextQuote + 1;
#ifdef _DEBUG_
					printf("\e[36mOutside for loop: temp = [%s] [%p]\e[0m\n", temp, temp);
#endif
					while (temp[0] != '\0')
					{
						*temp = *(temp + 2);
						temp++;
					}
				}
			}
			else if (commandInput[i] == '\"')
			{
#ifdef _DEBUG_
				printf("\e[36mEntered if statement for double quotes\e[0m\n");
#endif
				nextQuote = strchr(&(commandInput[i + 1]), '\"');
				// if ((nextQuote != NULL) && (*(nextQuote + 1) == '\"'))
				// {
				// }
			}
			if (nextQuote == NULL)
			{
				free(tokens);
				return NULL;
			}
			tokenStart = &(commandInput[i + 1]);
			tokenEnd = nextQuote - 1;
#ifdef _DEBUG_
			printf("\e[36mStart of token Creation\e[0m\n");
			printf("\e[36mcommand[i] = [\e[0m\e[31m%s\e[0m\e[36m]\e[0m\n", &(commandInput[i]));
			printf("\e[36mcommand[i] = [\e[0m\e[31m%p\e[0m\e[36m]\e[0m\n", &(commandInput[i]));
			printf("\e[36mtokenStart = [\e[0m\e[31m%s\e[0m\e[36m]\e[0m\n", tokenStart);
			printf("\e[36mTokenStart = [\e[0m\e[31m%p\e[0m\e[36m]\e[0m\n", tokenStart);
			printf("\e[36mtokenEnd = [\e[0m\e[31m%s\e[0m\e[36m]\e[0m\n", tokenEnd);
			printf("\e[36mtokenEnd = [\e[0m\e[31m%p\e[0m\e[36m]\e[0m\n", tokenEnd);
			printf("\e[36mnextQuote = [\e[0m\e[31m%s\e[0m\e[36m]\e[0m\n", nextQuote);
			printf("\e[36mnextQuote = [\e[0m\e[31m%p\e[0m\e[36m]\e[0m\n", nextQuote);
#endif
			*nextQuote = '\0';
			tokens[position] = tokenStart;
			position++;
#ifdef _DEBUG_
			printf("\e[36mAfter quotes and before further checking of spaces, EOS, or else....\e[0m\n");
			for (size_t i = 0; tokens[i] != NULL; i++)
				printf("\e[36m%ld: [%s]\e[0m\n", i, tokens[i]);
#endif
			if ((*(tokenEnd + 2) == ' '))
			{
#ifdef _DEBUG_
				printf("\e[36mInside if statement for space comparison\e[0m\n");
#endif
				commandInput = (nextQuote + 2);
				int k = 0, counter = 0;
				while (commandInput[k + 1] == ' ')
				{
					commandInput = (commandInput + 1);
					counter++;

#ifdef _DEBUG_
					printf("\e[31mInside while loop: command[%d] = [%c]\e[0m", k, commandInput[k]);
#endif
				}
				if (counter > 0)
				{

					commandInput = (commandInput + 1);
#ifdef _DEBUG_
					printf("\e[31mInside if statement after while loop: commandInput = [%s]\e[0m", commandInput);
#endif
				}
				i = -1;
			}
			else if ((*(tokenEnd + 2) == '\0'))
			{
#ifdef _DEBUG_
				printf("\e[36mGot the end of command string\e[0m\n");
#endif
				tokens[position] = NULL;
				return tokens;
			}
			else
			{
#ifdef _DEBUG_
				printf("\e[36mInside else statement for if-elseif-else statement to put \'\\0\'\e[0m\n");
#endif
				*(tokenEnd + 2) = '\0';
			}
		}
		else
		{
#ifdef _DEBUG_
			printf("\e[36mEntered else statement without quotes\e[0m\n");
#endif
			for (size_t j = i; commandInput[j] != '\0'; j++)
			{
#ifdef _DEBUG_
				printf("\e[36mEntered loop in else statement with j = %d, with commandinput[j] = %c\e[0m\n", i, commandInput[j]);
#endif
				if (commandInput[j + 1] == ' ')
				{
					tokenStart = &(commandInput[i]);
					tokenEnd = &(commandInput[j]);

#ifdef _DEBUG_
					printf("\e[36mEntered if for comparing the next space\e[0m\n");
					printf("\e[36mtokenStart = \e[0m\e[31m%s\e[0m\n", tokenStart);
					printf("\e[36mtokenEnd = \e[0m\e[31m%s\e[0m\n", tokenEnd);
#endif
					commandInput[j + 1] = '\0';
					tokens[position] = tokenStart;
					position++;
					tokenNextStart = &(commandInput[j + 2]);
					commandInput = tokenNextStart;
					int k = 0, counter = 0;
					while (commandInput[k + 1] == ' ')
					{
						commandInput = (commandInput + 1);
						counter++;

#ifdef _DEBUG_
						printf("\e[31mInside while loop: command[%d] = [%c]\e[0m\n", k, commandInput[k]);
#endif
					}
					if (counter > 0)
					{

						commandInput = (commandInput + 1);
#ifdef _DEBUG_
						printf("\e[31mInside if statement after while loop: commandInput = [%s]\e[0m\n", commandInput);
#endif
					}
					i = -1;
					break;
				}
				else if (commandInput[j + 1] == '\0')
				{
#ifdef _DEBUG_
					printf("\e[36mGot the end of command string\e[0m\n");
					printf("\e[34m[%s]\e[0m\n", commandInput);
					printf("\e[34m[position = %d]\e[0m\n", position);
#endif
					tokens[position] = commandInput;
					position++;
					tokens[position] = NULL;

#ifdef _DEBUG_
					printf("\e[36mInside elseif:\e[0m\n");
					for (size_t i = 0; tokens[i] != NULL; i++)
					{
						printf("\e[36m[%ld]: [%s]\e[0m\n", i, tokens[i]);
					}
#endif
					return tokens;
				}
				else if (commandInput[j] == '\'' && commandInput[j + 1] == '\'')
				{
					for (size_t k = j; commandInput[k] != '\0'; k++)
					{
						commandInput[k] = commandInput[k + 2];
					}
				}
				else if (commandInput[j] == '\"' && commandInput[j + 1] == '\"')
				{
					for (size_t k = j; commandInput[k] != '\0'; k++)
					{
						commandInput[k] = commandInput[k + 2];
					}
				}
			}
#ifdef _DEBUG_
			printf("\e[36mOutside for loop of the else statement\e[0m\n");
#endif
		}
	}
	tokens[position] = NULL;
#ifdef _DEBUG_
	printf("\e[36mInside splitCommand:\e[0m\n");
	for (size_t i = 0; tokens[i] != NULL; i++)
	{
		printf("tokens[%ld] = [%s]\n", i, tokens[i]);
	}
	printf("\e[36msplitCommand completed\e[0m\n");
#endif
	return tokens;
}
void cmdLoop()
{
	char *inputCommand = NULL;
	char **args = NULL;
	while (1)
	{
#ifdef _DEBUG_
		printf("\n\e[36m==============:Loop Start:==============\e[0m\n");
#endif
		printf("\e[36m$\e[0m ");
		size_t memAlloced = 0;
		//* Get the input command
		if ((getline(&inputCommand, &memAlloced, stdin)) == -1)
		{
			perror("Sbash: getline");
			break;
		}
#ifdef _DEBUG_
		printf("\e[36mgetline success\e[0m\n");
#endif
		//* Remove the trailing newline character
		inputCommand[strcspn(inputCommand, "\n")] = '\0';

		//* Split the command into arguments
		args = splitCommand(inputCommand);
		if (args != NULL)
		{
#ifdef _DEBUG_
			printf("\e[36mInside cmdLoop:\e[0m\n");
			for (size_t i = 0; args[i] != NULL; i++)
			{
				printf("\e[36mtokens[%ld] = [%s]\e[0m\n", i, args[i]);
			}
			printf("\e[36msplitCommand success\e[0m\n");
#endif
			executeCommands(args);
#ifdef _DEBUG_
			printf("\e[36mCommand executed\e[0m\n");
#endif
			free(args);
			free(inputCommand);
			args = NULL;
			inputCommand = NULL;
		}
#ifdef _DEBUG_
		else
		{
			printf("\e[36msplitCommand error with NULL\e[0m\n");
		}
		printf("\e[36m==============:Loop End:==============\e[0m\n\n");
#endif
	}
}

int main(void)
{
	// Flush after every printf
	setbuf(stdout, NULL);
#ifdef _DEBUG_
	printf("================:\e[36mDebug mode is ON\e[0m:================\n");
#endif
	cmdLoop();

#ifdef _DEBUG_
	printf("\e[36mExiting program\e[0m\n");
#endif

	return EXIT_SUCCESS;
}
