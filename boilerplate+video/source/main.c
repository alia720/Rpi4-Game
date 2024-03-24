#include "gpio.h"
#include "uart.h"
#include "framebuffer.h"
#include "startScreen.h"
#include "snake.h"
#include <stdlib.h>
#include "snes_driver.h"

#define GRID_WIDTH 32
#define GRID_HEIGHT 24
#define CELL_SIZE 32
#define GRID_COLOR 0xFFFFFF
#define APPLE_COLOR 0xFFFF0000
#define SNAKE_COLOR 0xFF00FF00
#define JUNGLE_COLOR 0x2E5E33
#define OCEAN_COLOR 0x174AB0
#define MOUNTAIN_COLOR 0x808080

typedef struct {
    int x;
    int y;
} Position;

typedef struct {
    Position positions[GRID_WIDTH * GRID_HEIGHT];
    int length;
    Position apple;
    Position direction;
} Snake;

unsigned char* background_image = startScreen.pixel_data;

unsigned int seed = 12345; // Choose a seed value

unsigned int my_rand() {
    seed = seed * 1103515245 + 12345;
    return (unsigned int)(seed / 65536) % 32768;
}

void* memcpy(void* dest, const void* src, size_t n) {
    char* d = dest;
    const char* s = src;
    while (n--) {
        *d++ = *s++;
    }
    return dest;
}

// void drawImageSection(unsigned char* img, int img_width, int img_height, int x, int y, int width, int height) {
//     for (int i = 0; i < height; i++) {
//         for (int j = 0; j < width; j++) {
//             int img_x = x + j;
//             int img_y = y + i;
//             if (img_x >= 0 && img_x < img_width && img_y >= 0 && img_y < img_height) {
//                 unsigned char pixel = img[img_y * img_width + img_x];
//                 drawPixel(x + j, y + i, pixel);
//             }
//         }
//     }
// }


// Declare the functions before they are used
void DrawGrid(int gridWidth, int gridHeight, int cellSize, unsigned int gridColor) {
    // Draw veritcal lines
    for (int x = 0; x <= gridWidth; x++) {
        drawRect(x * cellSize, 0, x * cellSize, gridHeight * cellSize - 1, gridColor, 0);
    }

    for (int y = 0; y <= gridHeight; y++) {
        drawRect(0, y * cellSize, gridWidth * cellSize - 1, y * cellSize, gridColor, 0);
    }
}

void DrawApple(Position apple) {
    drawRect(apple.x * CELL_SIZE, apple.y * CELL_SIZE, (apple.x + 1) * CELL_SIZE - 1, (apple.y + 1) * CELL_SIZE - 1, APPLE_COLOR, 1);
}

void DrawSnake(Snake snake) {
    for (int i = 0; i < snake.length; i++) {
        Position pos = snake.positions[i];
        drawRect(pos.x * CELL_SIZE, pos.y * CELL_SIZE, (pos.x + 1) * CELL_SIZE - 1, (pos.y + 1) * CELL_SIZE - 1, SNAKE_COLOR, 1);
    }
}

void GenerateApple(Snake* snake) {
    while (1) {
        int x = my_rand() % GRID_WIDTH;
        int y = my_rand() % GRID_HEIGHT;
        int occupied = 0;
        for (int i = 0; i < snake->length; i++) {
            if (snake->positions[i].x == x && snake->positions[i].y == y) {
                occupied = 1;
                break;
            }
        }
        if (!occupied) {
            snake->apple.x = x;
            snake->apple.y = y;
            break;
        }
    }
}

void MoveSnake(Snake* snake) {
    Position lastPos = snake->positions[snake->length - 1]; // Save the last position

    // Shift the positions
    for (int i = snake->length - 1; i > 0; i--) {
        snake->positions[i] = snake->positions[i - 1];
    }

    // Update the head position
    snake->positions[0].x += snake->direction.x;
    snake->positions[0].y += snake->direction.y;

    // Redraw the snake's head
    Position headPos = snake->positions[0];
    drawRect(headPos.x * CELL_SIZE, headPos.y * CELL_SIZE, (headPos.x + 1) * CELL_SIZE - 1, (headPos.y + 1) * CELL_SIZE - 1, SNAKE_COLOR, 1);
    DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);


    // Clear the snake's tail
    drawRect(lastPos.x * CELL_SIZE, lastPos.y * CELL_SIZE, (lastPos.x + 1) * CELL_SIZE - 1, (lastPos.y + 1) * CELL_SIZE - 1, JUNGLE_COLOR, 1);
    DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);
}



void ReadController(Snake* snake) {
    Read_SNES();

    for (int i = 0; i < 16; i++)
    {
        if(buttons[i] != previousButton[i])
        {
            switch(i)
            {
                case(4):
                    if (buttons[i])
                    {
                        snake->direction.x = 0;
                        snake->direction.y = -1;
                        printfu("Up is being pressed!\n");
                    }
                    break;
                case(5):
                    if (buttons[i])
                    {
                        snake->direction.x = 0;
                        snake->direction.y = 1;
                        printfu("Down is being pressed!\n");
                    }
                    break;
                case(6):
                    if (buttons[i])
                    {
                        snake->direction.x = -1;
                        snake->direction.y = 0;
                        printfu("Left is being pressed!\n");
                    }
                    break;
                case(7):
                    if (buttons[i])
                    {
                        snake->direction.x = 1;
                        snake->direction.y = 0;
                        printfu("Right is being pressed!\n");                        
                    }
                    break;
            }
            // Update the previous button state
            previousButton[i] = buttons[i];
        }
    }
    // if (buttons[4]) { // Left
    //     snake->direction.x = -1;
    //     snake->direction.y = 0;
    // } else if (buttons[5]) { // Right
    //     snake->direction.x = 1;
    //     snake->direction.y = 0;
    // } else if (buttons[6]) { // Up
    //     snake->direction.x = 0;
    //     snake->direction.y = -1;
    // } else if (buttons[7]) { // Down
    //     snake->direction.x = 0;
    //     snake->direction.y = 1;
    // }
}

int main() {
    init_framebuffer();
    drawImage(startScreen.pixel_data, startScreen.width, startScreen.height, 0, 0);
    fillScreen(JUNGLE_COLOR);

    // Initialize GPIO Pins
    Init_GPIO(SNES_LATCH, 1);
    Init_GPIO(SNES_CLOCK, 1);
    Init_GPIO(SNES_DATA, 0);

    Read_SNES();
    for (int i = 0; i < 16; i++)
    {
        previousButton[i] = buttons[i];
    }

    Snake snake;
    snake.length = 1;
    snake.positions[0].x = GRID_WIDTH / 2;
    snake.positions[0].y = GRID_HEIGHT / 2;
    snake.direction.x = 0;
    snake.direction.y = 0;
    GenerateApple(&snake);

    while (1) {
        DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);
        // DrawApple(snake.apple);
        DrawSnake(snake);
        ReadController(&snake);
        MoveSnake(&snake);

        // TODO: Add game logic here (e.g., check for collisions, etc.)
    }
    return 0;
}
