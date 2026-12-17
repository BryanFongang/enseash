/* enseash - Question 3: quit with "exit" or <ctrl>+d */

#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/wait.h>

#define WELCOME_MSG "bienvenuee dans  le shell de bryan et mat\n"
#define MAX_SIZE 100
#define PROMPT "enseash"
#define PROMPT_END " % "
#define NO_COMMAND_MSG "no command like this bro"
#define BYE_MSG "Bye bye...\n"
#define EXIT_CMD "exit"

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

/* Run the command in a child and wait for it */
void execute_command(const char *command) {
    pid_t pid = fork();

    if (pid == -1) {
        return;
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
}

int main(void) {
    char command[MAX_SIZE];

    write_string(WELCOME_MSG);

    while (1) {
        write_string(PROMPT);
        write_string(PROMPT_END);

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

        execute_command(command);
    }

    write_string(BYE_MSG);
    return EXIT_SUCCESS;
}
