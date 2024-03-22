#include "gpio.h"
#include "uart.h"
#include "framebuffer.h"
#include "startScreen.h"
#include "snake.h"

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


int main() {
    init_framebuffer(); // You can use framebuffer, width, height and pitch variables available in framebuffer.h

    drawImage(startScreen.pixel_data, startScreen.width, startScreen.height, 0, 0);
    // fillScreen(00000); // Comment this out when you are ready to render new stuff
    // Set up the grid properties
    int gridWidth = 32;     // Number of columns
    int gridHeight = 24;    // Number of rows
    int cellSize = 32;      // Size of each cell (in pixels)
    unsigned int gridColor = 0xFF808080; // Gray color

    // Call the DrawGrid function
    DrawGrid(gridWidth, gridHeight, cellSize, gridColor);
    // Call the function to draw the grid
    // drawGrid(32, 32, 0xFFFFFF); // 0xFFFFFF for white color
    return 0;
}
