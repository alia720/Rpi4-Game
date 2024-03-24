#include "gpio.h"
#include "uart.h"
#include "framebuffer.h"
#include "startScreen.h"
#include "snake.h"
#include "snes_driver.h"
#include <stdlib.h>

#define GRID_WIDTH 32
#define GRID_HEIGHT 24
#define CELL_SIZE 32
#define GRID_COLOR 0xFF808080
#define APPLE_COLOR 0xFFFF0000
#define SNAKE_COLOR 0xFF00FF00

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
        int x = rand() % GRID_WIDTH;
        int y = rand() % GRID_HEIGHT;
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
    for (int i = snake->length - 1; i > 0; i--) {
        snake->positions[i] = snake->positions[i - 1];
    }
    snake->positions[0].x += snake->direction.x;
    snake->positions[0].y += snake->direction.y;
}

void ReadController(Snake* snake) {
    Read_SNES();
    if (buttons[4]) { // Left
        snake->direction.x = -1;
        snake->direction.y = 0;
    } else if (buttons[5]) { // Right
        snake->direction.x = 1;
        snake->direction.y = 0;
    } else if (buttons[6]) { // Up
        snake->direction.x = 0;
        snake->direction.y = -1;
    } else if (buttons[7]) { // Down
        snake->direction.x = 0;
        snake->direction.y = 1;
    }
}

int main() {
    init_framebuffer();
    drawImage(startScreen.pixel_data, startScreen.width, startScreen.height, 0, 0);

    Snake snake;
    snake.length = 1;
    snake.positions[0].x = GRID_WIDTH / 2;
    snake.positions[0].y = GRID_HEIGHT / 2;
    snake.direction.x = 0;
    snake.direction.y = 0;
    GenerateApple(&snake);

    while (1) {
        DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);
        DrawApple(snake.apple);
        DrawSnake(snake);
        ReadController(&snake);
        MoveSnake(&snake);

        // TODO: Add game logic here (e.g., check for collisions, etc.)
    }

    return 0;
}
