/* enseash - Question 6: commands with arguments */

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>

#define WELCOME_MSG "bienvenuee dans  le shell de bryan et mat\n"
#define MAX_SIZE 100
#define PROMPT "enseash"
#define NO_COMMAND_MSG "no command like this bro"
#define BYE_MSG "Bye bye...\n"
#define EXIT_CMD "exit"
#define NO_COMMAND_YET -1
#define MS_PER_SECOND 1000
#define NS_PER_MS 1000000
#define MAX_ARGS 20
#define SEPARATORS " \t"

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

/* Split the line into words, args ends with NULL. Returns the number of words */
int split_command(char *command, char *args[]) {
    int count = 0;
    char *word = strtok(command, SEPARATORS);

    while (word != NULL && count < MAX_ARGS) {
        args[count] = word;
        count++;
        word = strtok(NULL, SEPARATORS);
    }
    args[count] = NULL;
    return count;
}

/* Time between start and end, in ms */
long elapsed_ms(struct timespec start, struct timespec end) {
    return (end.tv_sec - start.tv_sec) * MS_PER_SECOND
         + (end.tv_nsec - start.tv_nsec) / NS_PER_MS;
}

/* Show the prompt with the result and duration of the last command */
void display_prompt(int status, long duration_ms) {
    char prompt[MAX_SIZE];

    if (status == NO_COMMAND_YET) {
        snprintf(prompt, MAX_SIZE, "%s %% ", PROMPT);
    } else if (WIFEXITED(status)) {
        snprintf(prompt, MAX_SIZE, "%s [exit:%d|%ldms] %% ",
                 PROMPT, WEXITSTATUS(status), duration_ms);
    } else if (WIFSIGNALED(status)) {
        snprintf(prompt, MAX_SIZE, "%s [sign:%d|%ldms] %% ",
                 PROMPT, WTERMSIG(status), duration_ms);
    } else {
        snprintf(prompt, MAX_SIZE, "%s %% ", PROMPT);
    }
    write_string(prompt);
}

/* Run the command in a child, return its status and its duration */
int execute_command(char *args[], long *duration_ms) {
    struct timespec start, end;

    clock_gettime(CLOCK_MONOTONIC, &start);
    pid_t pid = fork();

    if (pid == -1) {
        return NO_COMMAND_YET;
    }

    if (pid == 0) {
        /* Child */
        execvp(args[0], args);
        write_string(NO_COMMAND_MSG);
        write_string("\n");
        exit(EXIT_FAILURE);
    }

    /* Parent */
    int status;
    wait(&status);
    clock_gettime(CLOCK_MONOTONIC, &end);

    *duration_ms = elapsed_ms(start, end);
    return status;
}

int main(void) {
    char command[MAX_SIZE];
    char *args[MAX_ARGS + 1];   /* +1 for NULL */
    int last_status = NO_COMMAND_YET;
    long last_duration_ms = 0;

    write_string(WELCOME_MSG);

    while (1) {
        display_prompt(last_status, last_duration_ms);

        if (read_command(command) <= 0) {   /* <ctrl>+d */
            write_string("\n");
            break;
        }
        if (split_command(command, args) == 0) {   /* empty line */
            continue;
        }
        if (is_exit_command(args[0])) {
            break;
        }

        last_status = execute_command(args, &last_duration_ms);
    }

    write_string(BYE_MSG);
    return EXIT_SUCCESS;
}
