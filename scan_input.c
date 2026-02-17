#include "header_files.h" // Include user-defined header file

extern char prompt_string[20]; // Shell prompt string
extern char *external[153];    // Array for external commands
extern char input_string[10];  // Buffer for user input

int status;     // To store child process status
int child1 = 0; // To store child PID

extern char *builtins[]; // Built-in commands list

int stopped = 0; // Number of stopped jobs

// Structure to store stopped job info
struct link
{
    int pid;      // Process ID
    char cmd[50]; // Command name
};

struct link var[20]; // Job array

// Main shell function
void scan_input(char *prompt_string, char *input_string)
{
    signal(SIGINT, my_handler);  // Handle Ctrl+C
    signal(SIGTSTP, my_handler); // Handle Ctrl+Z

    extract_external_commands(external); // Load external commands

    while (1) // Infinite shell loop
    {
        child1 = 0; // Reset child PID

        printf("%s " , prompt_string); // Print prompt

        scanf("%[^\n]", input_string); // Read input till newline
        getchar();                     // Remove '\n' from buffer

        // Check if user wants to change prompt
        if (strncmp(input_string, "PS1=", 4) == 0)
        {

            if (strchr(input_string, ' ') != NULL) // Check for space
            {
                printf("Space is not allowed in PS1=\n"); // Error
            }
            else
            {
                strcpy(prompt_string, input_string + 4); // Change prompt
            }
        }
        else
        {
            char *buff = get_command(input_string); // Get command name

            int type = check_command_type(buff); // Identify type

            if (type == BUILTIN) // If built-in
            {
                execute_internal_commands(input_string); // Execute
            }

            else if (type == EXTERNAL) // If external
            {
                child1 = fork(); // Create process

                if (child1 == 0) // Child process
                {
                    signal(SIGINT, SIG_DFL);  // Restore Ctrl+C
                    signal(SIGTSTP, SIG_DFL); // Restore Ctrl+Z

                    execute_external_commands(input_string); // Run
                }

                else if (child1 > 0) // Parent
                {
                    waitpid(child1, &status, WUNTRACED); // Wait
                }
            }
        }
    }
}

// Load external commands from file
void extract_external_commands(char **external)
{
    int row = 0;  // Row counter
    char str[20]; // Temporary buffer

    int fd = open("external_command.txt", O_RDONLY); // Open file

    char ch;   // Read character
    int i = 0; // Index

    while (read(fd, &ch, 1) != 0) // Read file character-wise
    {
        if (ch != '\n') // If not newline
        {
            str[i++] = ch; // Store character
        }
        else // If newline
        {
            str[i] = '\0'; // End string
            i = 0;         // Reset index

            external[row] = malloc(strlen(str) + 1); // Allocate
            strcpy(external[row++], str);            // Copy
        }
    }

    if (i > 0) // If last command exists
    {
        str[i] = '\0'; // End string

        external[row] = malloc(strlen(str) + 1); // Allocate
        strcpy(external[row++], str);            // Copy
    }

    external[row] = NULL; // End array
}

// Extract first word from input
char *get_command(char *input_string)
{
    char *str = malloc(50); // Allocate memory
    int i = 0;              // Index

    while (input_string[i] != ' ' && input_string[i] != '\0')
    {
        str[i] = input_string[i]; // Copy character
        i++;
    }

    str[i] = '\0'; // End string

    return str; // Return command
}

// Check command type
int check_command_type(char *command)
{
    if (internal_cmd(command)) // Check built-in
    {
        return BUILTIN;
    }

    else if (external_cmd(command)) // Check external
    {
        return EXTERNAL;
    }

    else
    {
        return NO_COMMAND; // Unknown
    }
}

// Check if command is external
int external_cmd(char *cmd)
{
    int i = 0;

    while (external[i] != NULL) // Loop list
    {
        if (strcmp(external[i], cmd) == 0) // Compare
        {
            return 1; // Found
        }

        i++;
    }

    return 0; // Not found
}

// Check if command is built-in
int internal_cmd(char *cmd)
{
    int i = 0;

    while (builtins[i] != NULL) // Loop built-ins
    {
        if (strcmp(builtins[i], cmd) == 0) // Compare
        {
            return 1; // Found
        }

        i++;
    }

    return 0; // Not found
}

// Execute external commands
void execute_external_commands(char *input_string)
{
    int rows = check_space(input_string); // Count spaces

    char *argv[rows + 1]; // Argument array

    int check_pipe = convert_to_2d(argv, input_string); // Split

    if (check_pipe == 1) // If pipe exists
    {
        implement_n_pipe(argv, rows); // Run pipes
    }
    else
    {
        execvp(argv[0], argv); // Normal execution
    }
}

// Execute built-in commands
void execute_internal_commands(char *input_string)
{
    if (strncmp(input_string, "cd", 2) == 0) // Change directory
    {
        squeeze_input_str(input_string);
        chdir(input_string + 3);
    }

    else if (strncmp(input_string, "pwd", 3) == 0) // Print dir
    {
        char buff[100];

        if (getcwd(buff, sizeof(buff)) != NULL)
        {
            printf("%s\n", buff);
        }
    }

    else if (strncmp(input_string, "exit", 4) == 0) // Exit shell
    {
        exit(0);
    }

    else if (strcmp(input_string, "echo $$") == 0) // Print PID
    {
        printf("%d\n", getpid());
    }

    else if (strcmp(input_string, "echo $?") == 0) // Print status
    {
        printf("%d\n", WEXITSTATUS(status));
    }

    else if (strcmp(input_string, "echo $SHELL") == 0)
    {
        char *val = input_string + 6;

        char *value = getenv(val);

        printf("%s\n", value);
    }

    else if (strcmp(input_string, "fg") == 0) // Foreground
    {
        if (stopped > 0)
        {
            kill(var[stopped - 1].pid, SIGCONT);

            waitpid(var[stopped - 1].pid, &status, WUNTRACED);

            stopped--;
        }
    }

    else if (strcmp(input_string, "bg") == 0) // Background
    {
        if (stopped > 0)
        {
            signal(SIGCHLD, my_handler);

            kill(var[stopped - 1].pid, SIGCONT);

            stopped--;
        }
    }

    else if (strcmp(input_string, "jobs") == 0) // List jobs
    {
        for (int i = 0; i < stopped; i++)
        {
            printf("%d  %s\n", var[i].pid, var[i].cmd);
        }
    }
}

// Count spaces
int check_space(char *str)
{
    int i = 0, count = 0;

    while (str[i] != '\0')
    {
        if (str[i] == ' ')
        {
            count++;
        }

        i++;
    }

    return count;
}

// Convert input into argv
int convert_to_2d(char *argv[], char *input_string)
{
    int i = 0;
    int flag = 0;

    char temp[20];
    int j = 0;
    int row = 0;

    while (input_string[i] != '\0')
    {
        if (input_string[i] != ' ')
        {
            temp[j++] = input_string[i];
        }
        else
        {
            temp[j] = '\0';

            argv[row] = malloc(strlen(temp) + 1);
            strcpy(argv[row++], temp);

            j = 0;
        }

        if (input_string[i] == '|') // Detect pipe
            flag = 1;

        i++;
    }

    if (j > 0)
    {
        temp[j] = '\0';

        argv[row] = malloc(strlen(temp) + 1);
        strcpy(argv[row++], temp);
    }

    argv[row] = NULL;

    return flag;
}

// Implement multiple pipes
void implement_n_pipe(char *argv[], int rows)
{
    int pipefd[2];   // Pipe array
    int prev_fd = 0; // Previous fd

    int i, k = 1;

    int idx[rows];

    idx[0] = 0;

    for (i = 0; i < rows; i++)
    {
        if (strcmp(argv[i], "|") == 0)
        {
            argv[i] = NULL;

            idx[k++] = i + 1;
        }
    }

    for (i = 0; i < k; i++)
    {
        if (i != (k - 1))
        {
            pipe(pipefd);
        }

        int pid = fork();

        if (pid == 0) // Child
        {

            if (i != 0)
            {
                dup2(prev_fd, 0);
                close(prev_fd);
            }

            if (i != (k - 1))
            {
                dup2(pipefd[1], 1);

                close(pipefd[0]);
                close(pipefd[1]);
            }

            execvp(argv[idx[i]], argv + idx[i]);

            perror("execvp");

            exit(1);
        }

        else // Parent
        {
            if (i != 0)
                close(prev_fd);

            if (i != (k - 1))
            {
                close(pipefd[1]);

                prev_fd = pipefd[0];
            }
        }
    }

    for (i = 0; i < k; i++)
        wait(NULL);
}

// Remove duplicate spaces
void squeeze_input_str(char *input_string)
{
    int i, j = 0;

    for (i = 0; i < '\0'; i++)
    {
        if (input_string[i] != input_string[i + 1])
        {
            input_string[j] = input_string[i];
            j++;
        }
    }

    input_string[j] = '\0';
}

// Signal handler
void my_handler(int signum)
{
    if (signum == SIGINT) // Ctrl+C
    {
        if (child1 == 0)
        {

            printf("\n%s ", prompt_string);
            fflush(stdout);
        }
        else
        {
            printf("\n");
        }
    }

    else if (signum == SIGTSTP) // Ctrl+Z
    {
        if (child1 == 0)
        {
            printf("\n%s ", prompt_string);
            fflush(stdout);
        }
        else
        {
            printf("\nstopped       %s\n", input_string);

            var[stopped].pid = child1;

            strcpy(var[stopped].cmd, input_string);

            stopped++;
        }
    }

    else if (signum == SIGCHLD) // Child exit
    {
        waitpid(-1, &status, WNOHANG);
    }
}
