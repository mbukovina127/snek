#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>

int main(int argc, char const *argv[])
{
    execlp("xterm", "xterm", "-geometry", "20x21", "-e", "./play", NULL);
    return 0;
}
