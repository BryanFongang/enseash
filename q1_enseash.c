/* enseash - Question 1: welcome message and prompt */

#include <string.h>
#include <unistd.h>

#define WELCOME_MSG "bienvenuee dans  le shell de bryan et mat\n"
#define MAX_SIZE 100
#define PROMPT "enseash"
#define PROMPT_END " % "

/* Write a string on the terminal */
void write_string(const char *message) {
    write(STDOUT_FILENO, message, strnlen(message, MAX_SIZE));
}

int main(void) {
    write_string(WELCOME_MSG);
    write_string(PROMPT);
    write_string(PROMPT_END);
    return 0;
}
