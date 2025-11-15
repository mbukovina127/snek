#include <stdio.h>
#include <unistd.h>

#define ROWS 20
#define COLS 20

void draw_map(char map[420])
{
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            map[COLS*r + c] = 0x20;
            if (c == 0 || r == 0 || c == COLS - 2 || r == ROWS - 1)
            {
                map[COLS * r + c] = 'O';
            }
            if (c == COLS - 1)
            {
                map[COLS * r + c] = '\n'; // Probably unecessary but I want a faster drawing function
                continue;
            }
        }
    }
}
void print_map(char *map) {
    write(1, map, 420);
}
int main() {
    char map[ROWS * (COLS + 1)] = {0x20};
    while (1)
    {
        draw_map(map);
        print_map(map);
        sleep(1);
    
        printf("\033[2J\033[H");    
    }
}
