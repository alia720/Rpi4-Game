#include "gpio.h"
#include "uart.h"
#include "framebuffer.h"
#include "startScreen.h"
#include "snake.h"
#include "snes.h" // Include the snes.h file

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
    Position position;
    Position apple;
    int length;
    Position body[GRID_WIDTH * GRID_HEIGHT];
} Snake;

Snake snake;

void DrawGrid(int gridWidth, int gridHeight, int cellSize, unsigned int gridColor) {
    // Draw vertical lines
    for (int x = 0; x <= gridWidth; x++) {
        drawRect(x * cellSize, 0, x * cellSize, gridHeight * cellSize - 1, gridColor, 0);
    }

    // Draw horizontal lines
    for (int y = 0; y <= gridHeight; y++) {
        drawRect(0, y * cellSize, gridWidth * cellSize - 1, y * cellSize, gridColor, 0);
    }
}

void* gameLoop(void* arg) {
    while (1) {
        // Game logic goes here
        // Move the snake, check for collision with apple or self, etc.
        // If the snake eats an apple, increase its length and generate a new apple
        // Use the drawRect function to draw the snake and apple on the grid
        // You'll need to clear the previous frame before drawing the new one

        // Read button states
        Read_SNES();

        // Update the snake's direction based on the Joy-pad buttons
        if (buttons[4] && !previousButton[4]) { // Joy-pad UP
            // Update snake direction to up
            snake.position.y--;
        } else if (buttons[5] && !previousButton[5]) { // Joy-pad DOWN
            // Update snake direction to down
            snake.position.y++;
        } else if (buttons[6] && !previousButton[6]) { // Joy-pad LEFT
            // Update snake direction to left
            snake.position.x--;
        } else if (buttons[7] && !previousButton[7]) { // Joy-pad RIGHT
            // Update snake direction to right
            snake.position.x++;
        }

        // Remember to update previousButton array after reading
        for (int i = 0; i < 16; i++) {
            previousButton[i] = buttons[i];
        }
    }
    return NULL;
}

int main() {
    init_framebuffer();

    drawImage(startScreen.pixel_data, startScreen.width, startScreen.height, 0, 0);

    DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);

    // Initialize the snake and apple positions
    snake.position.x = GRID_WIDTH / 2;
    snake.position.y = GRID_HEIGHT / 2;
    snake.apple.x = rand() % GRID_WIDTH;
    snake.apple.y = rand() % GRID_HEIGHT;
    snake.length = 1;

    pthread_t gameThread;
    pthread_create(&gameThread, NULL, gameLoop, NULL);

    // Main thread handles input
    while (1) {
        // Read input from the SNES controller and update the snake's direction
        Read_SNES();
    }

    return 0;
}
