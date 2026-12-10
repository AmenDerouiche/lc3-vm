#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <termios.h>
#include <unistd.h>

#include "lc3.h"

struct termios original_tio;

void disable_input_buffering(void)
{
    tcgetattr(STDIN_FILENO, &original_tio);     /* save current settings */
    struct termios new_tio = original_tio;      /* copy them */
    new_tio.c_lflag &= ~ICANON & ~ECHO;         /* turn off line mode and echo */
    tcsetattr(STDIN_FILENO, TCSANOW, &new_tio); /* apply now */
}

void restore_input_buffering(void)
{
    tcsetattr(STDIN_FILENO, TCSANOW, &original_tio);
}

void handle_interrupt(int signal)
{
    (void)signal;
    restore_input_buffering();
    printf("\n");
    exit(-2);
}

int main(int argc, const char *argv[])
{
    if (argc < 2)
    {
        printf("usage: ./lc3 program.obj\n");
        return 2;
    }

    /* load the program first, while the terminal is still normal */
    vm_reset();
    if (read_image(argv[1]) == 0)
    {
        printf("failed to load image: %s\n", argv[1]);
        return 1;
    }

    /* only now switch the terminal to raw mode */
    signal(SIGINT, handle_interrupt);
    disable_input_buffering();

    while (vm_step())
    {
    }

    restore_input_buffering();
    return 0;
}