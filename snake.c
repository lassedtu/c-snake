#include <termios.h>
#include <unistd.h>
#include <sys/select.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

struct termios original;

// Direction enum, represents snake direction
enum Direction {
    LEFT,
    RIGHT,
    UP,
    DOWN
};

// Snakepart struct, represents part of snake
typedef struct {
    int x;
    int y;
} SnakePart;

void disable_raw_mode() {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original);
}

void enable_raw_mode() {
    tcgetattr(STDIN_FILENO, &original);

    struct termios raw = original;
    raw.c_lflag &= ~(ECHO | ICANON);

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}

int read_key() {
    // Read a key
    fd_set set;
    struct timeval timeout;

    FD_ZERO(&set);
    FD_SET(STDIN_FILENO, &set);

    timeout.tv_sec = 0;
    timeout.tv_usec = 0;

    int rv = select(STDIN_FILENO + 1, &set, NULL, NULL, &timeout);

    if (rv <= 0) return -1;

    char c;
    if (read(STDIN_FILENO, &c, 1) != 1) return -1;

    if (c == '\x1b') {
        char seq[2];
        if (read(STDIN_FILENO, &seq[0], 1) != 1) return c;
        if (read(STDIN_FILENO, &seq[1], 1) != 1) return c;

        if (seq[0] == '[') {
            switch (seq[1]) {
                case 'A': return 'U';
                case 'B': return 'D';
                case 'C': return 'R';
                case 'D': return 'L';
            }
        }
    }

    return c;
}

void spawn_food(int *x, int *y, SnakePart snake[], int snake_length) {
    int valid = 0;
    
    // Only spawn food if it's outside the sname
    while (!valid) {
        valid = 1;
        *x = rand() % 20;
        *y = rand() % 20;

        for (int i = 0; i < snake_length; i++) {
            if (snake[i].x == *x && snake[i].y == *y) {
                valid = 0;
                break;
            }
        }
    }
}

int main() {
    // Clear screen and enter raw input mode
    system("clear");
    enable_raw_mode();
    
    // Start going left
    enum Direction direction = LEFT;
    
    // Intialize snake
    SnakePart snake[100];
    int snake_length = 3;

    snake[0] = (SnakePart){10,10};
    snake[1] = (SnakePart){11,10};
    snake[2] = (SnakePart){12,10};
    
    // Intialize food
    int food_x = 5;
    int food_y = 5;

    spawn_food(&food_x, &food_y, snake, snake_length);

    srand(time(NULL));

    while (1) {
        // Clear Screen
        printf("\033[H");
     
        // Prepare & draw screen
        for (int j = 0; j < 20; j++) {
            for (int i = 0; i < 20; i++) {
                int is_snake = 0;

                for (int s = 0; s < snake_length; s++) {
                    if (snake[s].x == i && snake[s].y == j) {
                        // If the snake is there, mark it
                        is_snake = 1;
                        break;
                    }
                }
                
                // Draw screen
                if (is_snake)
                    printf("██");
                else if (i == food_x && j == food_y)
                    printf("🍎");
                else
                    printf("░░");
                }

                printf("\n");
        }
        
        // Key processing
        int key = read_key();

        if (key == 'U' && direction != DOWN) direction = UP;
        if (key == 'D' && direction != UP) direction = DOWN;
        if (key == 'L' && direction != RIGHT) direction = LEFT;
        if (key == 'R' && direction != LEFT) direction = RIGHT;

        for (int i = snake_length - 1; i > 0; i--) {
            snake[i] = snake[i - 1];
        }

        // Movement Procession
        if (direction == LEFT) snake[0].x--;
        if (direction == RIGHT) snake[0].x++;
        if (direction == DOWN) snake[0].y++;
        if (direction == UP) snake[0].y--;
        
        // Collision check
        // Walls
        if (snake[0].x < 0 || snake[0].x >= 20 ||
            snake[0].y < 0 || snake[0].y >= 20) {
            break;
        }
        // Self collision
        for (int i = 1; i < snake_length; i++) {
            if (snake[0].x == snake[i].x && snake[0].y == snake[i].y) {
            break;
            }
        }
        
        // Food check
        if (snake[0].x == food_x && snake[0].y == food_y) {
            snake_length++;
            spawn_food(&food_x, &food_y, snake, snake_length);
        }
        
        // Quit if q is pressed
        if (key == 'q') break;
        
        // Timer between each frame
        usleep(100000);
    }
    
    // Exit raw input mode and print score
    disable_raw_mode();

    printf("\nGame Over!\n");
    printf("Score: %d\n", snake_length - 3);
}
