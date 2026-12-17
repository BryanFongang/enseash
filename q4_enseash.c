/* enseash - Question 4: show the exit code or signal in the prompt */

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/wait.h>

#define WELCOME_MSG "bienvenuee dans  le shell de bryan et mat\n"
#define MAX_SIZE 100
#define PROMPT "enseash"
#define NO_COMMAND_MSG "no command like this bro"
#define BYE_MSG "Bye bye...\n"
#define EXIT_CMD "exit"
#define NO_COMMAND_YET -1

/* Write a string on the terminal */
void write_string(const char *message) {
    write(STDOUT_FILENO, message, strnlen(message, MAX_SIZE));
}

/* Read a line and remove the final '\n' */
ssize_t read_command(char *command) {
    ssize_t bytes_read = read(STDIN_FILENO, command, MAX_SIZE - 1);
    if (bytes_read <= 0) {
        return bytes_read;
    }
    if (command[bytes_read - 1] == '\n') {
        command[bytes_read - 1] = '\0';
    } else {
        command[bytes_read] = '\0';
    }
    return bytes_read;
}

/* Return 1 if the command is exactly "exit" */
int is_exit_command(const char *command) {
    return strncmp(command, EXIT_CMD, sizeof(EXIT_CMD)) == 0;
}

/* Show the prompt with the result of the last command */
void display_prompt(int status) {
    char prompt[MAX_SIZE];

    if (status == NO_COMMAND_YET) {
        snprintf(prompt, MAX_SIZE, "%s %% ", PROMPT);
    } else if (WIFEXITED(status)) {
        snprintf(prompt, MAX_SIZE, "%s [exit:%d] %% ", PROMPT, WEXITSTATUS(status));
    } else if (WIFSIGNALED(status)) {
        snprintf(prompt, MAX_SIZE, "%s [sign:%d] %% ", PROMPT, WTERMSIG(status));
    } else {
        snprintf(prompt, MAX_SIZE, "%s %% ", PROMPT);
    }
    write_string(prompt);
}

/* Run the command in a child and return its status */
int execute_command(const char *command) {
    pid_t pid = fork();

    if (pid == -1) {
        return NO_COMMAND_YET;
    }

    if (pid == 0) {
        /* Child */
        execlp(command, command, (char *) NULL);
        write_string(NO_COMMAND_MSG);
        write_string("\n");
        exit(EXIT_FAILURE);
    }

    /* Parent */
    int status;
    wait(&status);
    return status;
}

int main(void) {
    char command[MAX_SIZE];
    int last_status = NO_COMMAND_YET;

    write_string(WELCOME_MSG);

    while (1) {
        display_prompt(last_status);

        if (read_command(command) <= 0) {   /* <ctrl>+d */
            write_string("\n");
            break;
        }
        if (command[0] == '\0') {
            continue;
        }
        if (is_exit_command(command)) {
            break;
        }

        last_status = execute_command(command);
    }

    write_string(BYE_MSG);
    return EXIT_SUCCESS;
}
