/* enseash - Question 7: redirections with '<' and '>' */

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <fcntl.h>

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
#define REDIRECT_IN "<"
#define REDIRECT_OUT ">"
#define FILE_PERMISSIONS 0644
#define SYNTAX_ERROR_MSG "syntax error: missing file name after < or >\n"
#define OPEN_ERROR_MSG "cannot open file: "

/* Write a string on the terminal */
void write_string(const char *message) {
    write(STDOUT_FILENO, message, strnlen(message, MAX_SIZE));
}

/* Write a string on stderr (not affected by '>') */
void write_error(const char *message) {
    write(STDERR_FILENO, message, strnlen(message, MAX_SIZE));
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

/* Find '<' and '>', keep the file names and remove them from args.
 * Returns -1 if a file name is missing */
int find_redirections(char *args[], char **input_file, char **output_file) {
    int write_index = 0;

    *input_file = NULL;
    *output_file = NULL;

    for (int i = 0; args[i] != NULL; i++) {
        if (strncmp(args[i], REDIRECT_IN, sizeof(REDIRECT_IN)) == 0) {
            if (args[i + 1] == NULL) {
                return -1;
            }
            *input_file = args[i + 1];
            i++;   /* skip the file name */
        } else if (strncmp(args[i], REDIRECT_OUT, sizeof(REDIRECT_OUT)) == 0) {
            if (args[i + 1] == NULL) {
                return -1;
            }
            *output_file = args[i + 1];
            i++;
        } else {
            args[write_index] = args[i];   /* keep normal words */
            write_index++;
        }
    }
    args[write_index] = NULL;
    return 0;
}

/* Open the file and put it in place of target_fd (stdin or stdout) */
void redirect(const char *file, int flags, int target_fd) {
    int fd = open(file, flags, FILE_PERMISSIONS);
    if (fd == -1) {
        write_error(OPEN_ERROR_MSG);
        write_error(file);
        write_error("\n");
        exit(EXIT_FAILURE);
    }
    dup2(fd, target_fd);
    close(fd);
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
int execute_command(char *args[], const char *input_file, const char *output_file,
                    long *duration_ms) {
    struct timespec start, end;

    clock_gettime(CLOCK_MONOTONIC, &start);
    pid_t pid = fork();

    if (pid == -1) {
        return NO_COMMAND_YET;
    }

    if (pid == 0) {
        /* Child: redirections, then the command */
        if (input_file != NULL) {
            redirect(input_file, O_RDONLY, STDIN_FILENO);
        }
        if (output_file != NULL) {
            redirect(output_file, O_WRONLY | O_CREAT | O_TRUNC, STDOUT_FILENO);
        }
        execvp(args[0], args);
        write_error(NO_COMMAND_MSG);
        write_error("\n");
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
    char *input_file;
    char *output_file;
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
        if (find_redirections(args, &input_file, &output_file) == -1
            || args[0] == NULL) {
            write_string(SYNTAX_ERROR_MSG);
            continue;
        }

        last_status = execute_command(args, input_file, output_file,
                                      &last_duration_ms);
    }

    write_string(BYE_MSG);
    return EXIT_SUCCESS;
}
