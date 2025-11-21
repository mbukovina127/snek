#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sched.h>
#include <pthread.h>
#include <termios.h>
#include <time.h>
#include "game.h"

#define ROWS 20
#define COLS 20
#define SIZE ROWS*(COLS+1)
char FOOD[2] = {-1};
int Speed = 10;
int score = 0;
int mult = 3; // Score and speed multiplier

enum direction {
    UP,
    RIGHT,
    DOWN,
    LEFT,
    NONE
};
typedef struct snake_chunk {
    int pos_x;
    int pos_y;
    struct snake_chunk *next;
} CHUNK;
typedef struct snake
{    
    int dir;
    CHUNK *body;
} SNEK;

// input for
volatile int last_input = 0;
pthread_mutex_t input_lock;

static struct termios orig_termios;

void enable_raw_mode() {
    struct termios t;
    tcgetattr(STDIN_FILENO, &orig_termios);
    tcgetattr(STDIN_FILENO, &t);
    t.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &t);
}
void disable_raw_mode() {
    tcsetattr(STDIN_FILENO, TCSANOW, &orig_termios);
}
void* input_thread(void *arg) {
    int ch;
    enable_raw_mode();
    while (1)
    {
        ch = getchar();
        pthread_mutex_lock(&input_lock);
        last_input = ch;
        pthread_mutex_unlock(&input_lock);
    }
    return NULL;
}


// conversion of direction to positional change
int get_y_dir(SNEK* s) {
    int dir = s->dir;
    if (dir == LEFT)
        return -1;
    if (dir == RIGHT)    
        return 1;
    return 0;
}
int get_x_dir(SNEK* s) {
    int dir = s->dir;
    if (dir == UP)
        return -1;
    if (dir == DOWN)
        return 1;
    return 0;
};
// function to allocate a snake chunk
CHUNK *alloc_chunk(int pos_x, int pos_y, CHUNK *next) {
    CHUNK *new = malloc(sizeof(CHUNK));
    new->pos_x = pos_x;
    new->pos_y = pos_y;
    new->next = next;
    return new;
}
// adding a snake chunk depending on the snake direction
// TODO: I could add it as the last chunk but whatever we will see
int add_chunk(SNEK* s, int x, int y) 
{
    CHUNK *new = alloc_chunk(
        x,
        y,
        s->body  
    );
    if (new == NULL)
        return 1;
    
    s->body = new;
    return 0;
}
// moving the whole snake // returns 1 if collided
int update_snek(SNEK* s, char map[SIZE]) {
    CHUNK *temp = s->body;
    if (temp == NULL)
    {
        perror("Snek not created");
        exit(1);
    }
    
    int prev_x = temp->pos_x;
    int prev_y = temp->pos_y;
    int new_x = prev_x;
    int new_y = prev_y;
    new_x += get_x_dir(s);
    new_y += get_y_dir(s);
    // collision detection;
    // eating food
    if (FOOD[0] == new_x && FOOD[1] == new_y)
    {
        add_chunk(s, new_x, new_y);
        pick_food();
        return 0; // no need to continue as a new snake head was added.
    }
    // hitting walls
    if (map[COLS*new_x + new_y] == '@')
    {
        return 1; // collision
    }
    
     


    // loop to update the snake;
    temp->pos_x = new_x;
    temp->pos_y = new_y;
    temp = temp->next;
    while (temp != NULL)
    {
        int temp_position;
        temp_position = temp->pos_x; // getting the pos of current segment
        temp->pos_x = prev_x; // updating
        prev_x = temp_position; // updating for the next segment

        temp_position = temp->pos_y; 
        temp->pos_y = prev_y; 
        prev_y = temp_position;

        temp = temp->next;
    }
    return 0;
}

void pick_food()
{
    FOOD[0] = -1;
    Speed += 1 * mult; // increasing game speed
    score += 1 * mult;
}

void draw_map(char map[420], SNEK *snake);

void spawn_food(char map[420]) {
    // random position
    // check if it is occupied
    // if yes redo if not place
    srand(time(NULL));
    int ran_x = FOOD[0];
    int ran_y = FOOD[1];
    while (ran_x == -1 || map[COLS*ran_x + ran_y] != ' ')
    {
        ran_x = (rand() % (COLS-1)) +1;
        ran_y = (rand() % (ROWS-1)) +1;
    }
    FOOD[0] = ran_x;
    FOOD[1] = ran_y;
    return;
}

void render_loop(SNEK *snake, char map[420]);

int main(int argc, char const *argv[])
{
    // Creating the snake 
    SNEK *snake = malloc(sizeof(SNEK));
    snake->dir = UP;
    CHUNK *new = alloc_chunk(ROWS/2 + 2, COLS/2, NULL);
    snake->body = new;
    new = alloc_chunk(ROWS/2 + 1, COLS/2, snake->body);
    snake->body = new;
    new = alloc_chunk(ROWS/2, COLS/2, snake->body);
    snake->body = new;

    // input reading
    pthread_t tid; 
    pthread_mutex_init(&input_lock, NULL);
    if (pthread_create(&tid, NULL, input_thread, NULL) != 0)
    {
        perror("pthread_create");
        exit(1);
    }
    
    // creating a map array
    // char *map = calloc(sizeof(int), ROWS * (COLS+1));
    char map[SIZE];
    printf("\033[2J\033[H");    

    // Render loop
    render_loop(snake, map);
    // settings
    disable_raw_mode();
    printf("\033[2J\033[H");  
    printf("####################\n####################\n\n       GAME OVER!\n       SCORE: %d\n####################\n####################\n", score);
    getchar();
    return 0;
}

void render_loop(SNEK *snake, char map[420])
{
    draw_map(map, snake);
    while (1)
    {
        // clearing buffer
        printf("\033[H");
        get_input(snake);
        if (update_snek(snake, map))
        {
            break;
        }
        draw_map(map, snake);
        write(STDOUT_FILENO, map, SIZE);
        usleep((500 * 1000) * 10 / Speed);
    }
}

// TODO: add cherries
void draw_map(char map[420], SNEK *snake)
{
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            map[COLS*r + c] = 0x20;
            if (c == 0 || r == 0 || c == COLS - 2 || r == ROWS - 1)
            {
                map[COLS * r + c] = '@';
            }
            if (c == COLS - 1)
            {
                map[COLS * r + c] = '\n'; // Probably unecessary but I want a simpler print function
                continue;
            }
        }
    }
    // draw snake
    // snake head
    CHUNK *temp = snake->body;
    if (temp == NULL)
    {
        perror("No snake in render loop");
        exit(1);
    }
    int x;
    int y;
    char c;
    switch (snake->dir)
    {
    case UP:
        c = '^';
        break;
    case DOWN:
        c = 'v';
        break;
    case LEFT:
        c = '<';
        break;
    case RIGHT:
        c = '>';
        break;
    default:
        break;
    }
    map[COLS * temp->pos_x + temp->pos_y] = c;
    temp = temp->next;
    // snake body
    for (; temp != NULL; temp = temp->next)
    {
        x = temp->pos_x;
        y = temp->pos_y;
        map[COLS * x + y] = '#';
    }
    if (FOOD[0] == -1)
    {
        spawn_food(map);
    } else {
        map[COLS*FOOD[0] + FOOD[1]] = 'g'; 
    }
    

}

int get_input(SNEK* s)
{
    pthread_mutex_lock(&input_lock);
    char c = last_input;
    last_input = 0;
    pthread_mutex_unlock(&input_lock);

    if (c != 0)
    {
        // lowercase
        switch (c | 0x20)
        {
        case 'w':
            s->dir = s->dir == DOWN ? DOWN : UP;
            break;
        case 'd':
            s->dir = s->dir == LEFT ? LEFT : RIGHT;
            break;
        case 's':
            s->dir = s->dir == UP ? UP : DOWN;
            break;
        case 'a':
            s->dir = s->dir == RIGHT ? RIGHT : LEFT;
            break;
        default:
            break;
        }
        return s->dir;
    }
    else return NONE;
} /*

console size width and height
     game size ->

     render loop thread 1{
         clean buffer -[x]
         update player posistion -[x]
         handle_colisions and collectibles -
         generate new fruit -- with a delay
         get_input
         draw
     }
 */