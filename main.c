/*===============================================================================
Project Title : MiniShell – Custom Linux Command Line Shell
Name          : Snehankit Santosh Garad
Batch Id      : 25021E - 22
Date          : 08/2/2026
Language      : C Programming
===============================================================================
 * Problem Statement:
 * Linux shells act as an interface between the user and the operating system.
 * Understanding how a shell internally handles command parsing, process
 * creation, execution, and signal management is essential for system-level
 * programming.
 *
 * This project implements a custom Linux shell that demonstrates the
 * internal working of a shell using POSIX system calls.
 *
 * Key Concepts Used:
 * - Process creation and execution (fork(), execvp())
 * - Parent–child process synchronization (waitpid())
 * - Signal handling (SIGINT, SIGTSTP)
 * - Foreground and background job control
 * - Inter-process communication using pipes (pipe(), dup2())
 * - Command parsing and argument handling
 * - Built-in vs external command execution
 * - File handling (open(), read())
 * - Dynamic memory allocation
 * - Linked list data structure for job management
 *
 * Description:
 * MiniShell continuously reads user input, parses commands, and determines
 * whether they are built-in or external. Built-in commands are executed
 * within the shell process, while external commands are executed in child
 * processes using fork() and execvp(). The shell supports piping, job
 * control, and proper handling of signals such as Ctrl+C and Ctrl+Z.
 *
 * This file (main.c) acts as the entry point of the shell and initializes
 * the shell before transferring control to the main input-processing loop.

*/






#include "header_files.h"   // Include all required header files and declarations

// Prompt string that will be shown in the minishell
char prompt_string[20] = "minishell$";

// Array to store user input command
char input_string[10];

// Array to store external command arguments
char* external[153];

// List of built-in shell commands supported by minishell
char *builtins[] = {
    "echo", "printf", "read", "cd", "pwd", "pushd", "popd", "dirs", "let", "eval",
    "set", "unset", "export", "declare", "typeset", "readonly", "getopts", "source",
    "exit", "exec", "shopt", "caller", "true", "type", "hash", "bind", "help",
    "fg", "bg", "jobs", NULL
};

int main()
{
    // Clear the terminal screen when minishell starts
    system("clear");

    // Call function to display prompt and read user input
    scan_input(prompt_string, input_string);

    
}
