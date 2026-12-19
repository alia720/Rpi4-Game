// Created by: Sunny Hoang (30170708) and Ali Al-Yasseen (30151000)

#include "gpio.h"
#include "uart.h"
#include "framebuffer.h"
#include "startScreen.h"
#include "snake.h"
#include <stdlib.h>
#include "startButton.h"
#include "quitButton.h"
#include "snes_driver.h"
#include "easyButton.h"
#include "hardButton.h"
#include "heart.h"
#include "apple.h"
#include "rope.h"
#include "monkey.h"
#include "water_exit.h"
#include "tree.h"
#include "rock.h"
#include "coral.h"
#include "beach_exit.h"
#include "eagle.h"
#include "home_exit.h"
#include "worm.h"
#include "shark.h"
#include "tumbleweed.h"
#include "cactus.h"
#include "restartButton.h"
#include "pauseMenu.h"
#include "clock.h"
#include "loseScreen.h"
#include "winScreen.h"

#define GRID_WIDTH 32
#define GRID_HEIGHT 24
#define CELL_SIZE 32
#define GRID_COLOR 0xFFFFFF
#define APPLE_COLOR 0xFFFF0000
#define SNAKE_COLOR 0xFF00FF00
#define BOX_COLOR 0xFFFFFF00

#define CLO_REG 0xFE003004

unsigned int wallColor = 0x013220;

unsigned int mapColor = 0x2E5E33;


#define NUM_WALLS 64
#define EXIT_CELL_X 30  // teleport location bottom right corner
#define EXIT_CELL_Y 22
int roomStatus = 0;
int exitStatus = 0; // Exit status variable for determining what map the code is at
int total_score = 0; // Global variable to store the player's total score
int bonus_score = 0; // If player picks up object this can be added to, to add extra points
int paused = 0;
int selectedButton = 0;
int time = 0; // Time variable to add bonus time

typedef struct {
    int x;
    int y;
} Position;

Position walls[NUM_WALLS][2];

typedef struct {
    Position positions[GRID_WIDTH * GRID_HEIGHT];
    int length;
    Position direction;
    int hearts;
} Snake;

typedef struct {
    Position position;
    Position direction;
} Box;


#define NUM_BOXES 3
Box boxes[NUM_BOXES];

#define NUM_APPLES 5
Position applePositions[NUM_APPLES];

#define NUM_WORMS 5
Position wormPositions[NUM_WORMS];

#define NUM_CLOCKS 2
Position clockPositions[NUM_CLOCKS];

#define NUM_CAC 2
Position cacPositions[NUM_CAC];

#define MONK_OBJECTS 7
Position monkPositions[MONK_OBJECTS];

#define TREE_OBJECTS 7
Position treePositions[TREE_OBJECTS];

#define ROCK_OBJECTS 7
Position rockPositions[ROCK_OBJECTS];

#define CORAL_OBJECTS 7
Position coralPositions[CORAL_OBJECTS];

unsigned char* background_image = startScreen.pixel_data;

unsigned int seed = 12345; // Choose a seed value

// Function to read the system timer value
unsigned int read_timer() {
    return *((volatile unsigned int*)CLO_REG);
}

// Function to wait for a specified duration in seconds
void wait(unsigned int seconds) {
    unsigned int microseconds = seconds * 1000000; // Convert seconds to microseconds
    unsigned *clo = (unsigned*)CLO_REG;
    unsigned c = *clo + microseconds;
    while (c > *clo);
}

// Function for random var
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


// Function to update box positions
void UpdateBoxes() {
    for (int i = 0; i < NUM_BOXES; i++) {
        // Clear the previous position of the box
        Position lastPos = boxes[i].position;
        drawRect(lastPos.x * CELL_SIZE, lastPos.y * CELL_SIZE,
                (lastPos.x + 1) * CELL_SIZE - 1, (lastPos.y + 1) * CELL_SIZE - 1,
                mapColor, 1);


        // Update the box's position
        boxes[i].position.x += boxes[i].direction.x;
        boxes[i].position.y += boxes[i].direction.y;


        // Check if the new position is outside the grid boundaries
        if (boxes[i].position.x <= 0 || boxes[i].position.x >= GRID_WIDTH - 1 ||
            boxes[i].position.y <= 0 || boxes[i].position.y >= GRID_HEIGHT - 1) {
            // Reverse the box's direction
            boxes[i].direction.x *= -1;
            boxes[i].direction.y *= -1;


            // Update the box's position
            boxes[i].position.x += boxes[i].direction.x;
            boxes[i].position.y += boxes[i].direction.y;

            // Draw wall color
            drawRect(boxes[i].position.x * CELL_SIZE, boxes[i].position.y * CELL_SIZE, (boxes[i].position.x + 1) * CELL_SIZE - 1, (boxes[i].position.y + 1) * CELL_SIZE - 1, wallColor, 1);
        }


        if (IsInsideWall(boxes[i].position)) {
            boxes[i].direction.x *= -1;
            boxes[i].direction.y *= -1;


            // Update the box's position
            boxes[i].position.x += boxes[i].direction.x;
            boxes[i].position.y += boxes[i].direction.y;

            // Draw wall color
            drawRect(boxes[i].position.x * CELL_SIZE, boxes[i].position.y * CELL_SIZE, (boxes[i].position.x + 1) * CELL_SIZE - 1, (boxes[i].position.y + 1) * CELL_SIZE - 1, wallColor, 1);
        }


        // Draw enemies depending on which map you are at
        if (exitStatus == 0){
            drawImage(monkey.pixel_data, monkey.width, monkey.height,
                    boxes[i].position.x * CELL_SIZE, boxes[i].position.y * CELL_SIZE);
        }
        else if (exitStatus == 1){
            drawImage(eagle.pixel_data, eagle.width, eagle.height,
                    boxes[i].position.x * CELL_SIZE, boxes[i].position.y * CELL_SIZE);
        }
        else if (exitStatus == 2){
            drawImage(shark.pixel_data, shark.width, shark.height,
                    boxes[i].position.x * CELL_SIZE, boxes[i].position.y * CELL_SIZE);
        }
        else if (exitStatus == 3){
            drawImage(tumbleweed.pixel_data, tumbleweed.width, tumbleweed.height,
                    boxes[i].position.x * CELL_SIZE, boxes[i].position.y * CELL_SIZE);
        }
        
    }
}

// Function to check collision for all objects
int CheckBoxCollision(Snake* snake) {
    for (int i = 0; i < NUM_BOXES; i++) {
        if (snake->positions[0].x == boxes[i].position.x && snake->positions[0].y == boxes[i].position.y) {
            snake->hearts--;  // Decrement the number of hearts
            if (snake->hearts == 0) {
                printfu("Game over! You're out of hearts.\n");
                fillScreen(00000);
                drawImage(loseScreen.pixel_data, loseScreen.width, loseScreen.height, 0, 0);
                while (1) {} // Enter an infinite loop
            } else {
                printfu("You lost a heart.");
                bonus_score -= 50;
                // Reset the snake's position
                snake->positions[0].x = 1;
                snake->positions[0].y = 1;
                snake->length = 1;  // Reset the snake's length


                // Redraw the snake's head
                Position headPos = snake->positions[0];
                drawRect(headPos.x * CELL_SIZE, headPos.y * CELL_SIZE, (headPos.x + 1) * CELL_SIZE - 1, (headPos.y + 1) * CELL_SIZE - 1, SNAKE_COLOR, 1);
                DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);


                // Clear the snake's tail
                Position lastPos = snake->positions[snake->length - 1];
                drawRect(lastPos.x * CELL_SIZE, lastPos.y * CELL_SIZE, (lastPos.x + 1) * CELL_SIZE - 1, (lastPos.y + 1) * CELL_SIZE - 1, mapColor, 1);
                DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);
            }
            return 1; // Collision detected
        }
    }
    // Check for collision with apples
    for (int i = 0; i < NUM_APPLES; i++) {
        if (snake->positions[0].x == applePositions[i].x && snake->positions[0].y == applePositions[i].y) {
            snake->hearts++;  // Increment the number of hearts
            // Remove the apple from the game by setting its position to (-1, -1)
            applePositions[i].x = -1;
            applePositions[i].y = -1;
            return 1; // Collision detected
        }
    }

    for (int i = 0; i < NUM_WORMS; i++) {
        if (snake->positions[0].x == wormPositions[i].x && snake->positions[0].y == wormPositions[i].y) {
            bonus_score += 50;
            wormPositions[i].x = -1;
            wormPositions[i].y = -1;
            return 1; // Collision detected
        }
    }
    for (int i = 0; i < NUM_CLOCKS; i++) {
        if (snake->positions[0].x == clockPositions[i].x && snake->positions[0].y == clockPositions[i].y) {
            time += 120;
            printfu("2 minutes have been added!");
            clockPositions[i].x = -1;
            clockPositions[i].y = -1;
            return 1;
        }
    }

    for (int i = 0; i < NUM_CAC; i++) {
        if (snake->positions[0].x == cacPositions[i].x && snake->positions[0].y == cacPositions[i].y) {
            bonus_score -= 100;
            snake->hearts--;  // Decrement the number of hearts
            // Remove the object from the game by setting its position to (-1, -1)
            cacPositions[i].x = -1;
            cacPositions[i].y = -1;
            if (snake->hearts == 0) {
                printfu("Game over! You're out of hearts.\n");
                fillScreen(00000);
                drawImage(loseScreen.pixel_data, loseScreen.width, loseScreen.height, 0, 0);
                while (1) {} // Enter an infinite loop
            } else {
                printfu("You lost a heart.");
                bonus_score -= 50;
                // Reset the snake's position
                snake->positions[0].x = 1;
                snake->positions[0].y = 1;
                snake->length = 1;  // Reset the snake's length


                // Redraw the snake's head
                Position headPos = snake->positions[0];
                drawRect(headPos.x * CELL_SIZE, headPos.y * CELL_SIZE, (headPos.x + 1) * CELL_SIZE - 1, (headPos.y + 1) * CELL_SIZE - 1, SNAKE_COLOR, 1);
                DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);


                // Clear the snake's tail
                Position lastPos = snake->positions[snake->length - 1];
                drawRect(lastPos.x * CELL_SIZE, lastPos.y * CELL_SIZE, (lastPos.x + 1) * CELL_SIZE - 1, (lastPos.y + 1) * CELL_SIZE - 1, mapColor, 1);
                DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);
            }
            return 1; // Collision detected
        } else if (exitStatus != 3){
            cacPositions[i].x = -1;
            cacPositions[i].y = -1;
        }
    }

    // Check for collision with tree objects
    for (int i = 0; i < TREE_OBJECTS; i++) {
        if (snake->positions[0].x == treePositions[i].x && snake->positions[0].y == treePositions[i].y) {
            bonus_score -= 100;
            snake->hearts--;  // Decrement the number of hearts
            // Remove the object from the game by setting its position to (-1, -1)
            treePositions[i].x = -1;
            treePositions[i].y = -1;
            if (snake->hearts == 0) {
                printfu("Game over! You're out of hearts.\n");
                fillScreen(00000);
                drawImage(loseScreen.pixel_data, loseScreen.width, loseScreen.height, 0, 0);
                while (1) {} // Enter an infinite loop
            } else {
                printfu("You lost a heart.");
                bonus_score -= 50;
                // Reset the snake's position to the middle of the grid
                snake->positions[0].x = 1;
                snake->positions[0].y = 1;
                snake->length = 1;  // Reset the snake's length


                // Redraw the snake's head
                Position headPos = snake->positions[0];
                drawRect(headPos.x * CELL_SIZE, headPos.y * CELL_SIZE, (headPos.x + 1) * CELL_SIZE - 1, (headPos.y + 1) * CELL_SIZE - 1, SNAKE_COLOR, 1);
                DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);


                // Clear the snake's tail
                Position lastPos = snake->positions[snake->length - 1];
                drawRect(lastPos.x * CELL_SIZE, lastPos.y * CELL_SIZE, (lastPos.x + 1) * CELL_SIZE - 1, (lastPos.y + 1) * CELL_SIZE - 1, mapColor, 1);
                DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);
            }
            return 1; // Collision detected
        } else if (exitStatus != 0){
            treePositions[i].x = -1;
            treePositions[i].y = -1;
        }
    }

    // Check for collision with coral objects
    for (int i = 0; i < CORAL_OBJECTS; i++) {
        if (snake->positions[0].x == coralPositions[i].x && snake->positions[0].y == coralPositions[i].y) {
            bonus_score -= 100;
            snake->hearts--;  // Decrement the number of hearts
            // Remove the object from the game by setting its position to (-1, -1)
            treePositions[i].x = -1;
            treePositions[i].y = -1;
            if (snake->hearts == 0) {
                printfu("Game over! You're out of hearts.\n");
                fillScreen(00000);
                drawImage(loseScreen.pixel_data, loseScreen.width, loseScreen.height, 0, 0);
                while (1) {} // Enter an infinite loop
            } else {
                printfu("You lost a heart.");
                bonus_score -= 50;
                // Reset the snake's position to the middle of the grid
                snake->positions[0].x = 1;
                snake->positions[0].y = 1;
                snake->length = 1;  // Reset the snake's length


                // Redraw the snake's head
                Position headPos = snake->positions[0];
                drawRect(headPos.x * CELL_SIZE, headPos.y * CELL_SIZE, (headPos.x + 1) * CELL_SIZE - 1, (headPos.y + 1) * CELL_SIZE - 1, SNAKE_COLOR, 1);
                DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);


                // Clear the snake's tail
                Position lastPos = snake->positions[snake->length - 1];
                drawRect(lastPos.x * CELL_SIZE, lastPos.y * CELL_SIZE, (lastPos.x + 1) * CELL_SIZE - 1, (lastPos.y + 1) * CELL_SIZE - 1, mapColor, 1);
                DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);
            }
            return 1; // Collision detected
        } else if (exitStatus != 0){
            treePositions[i].x = -1;
            treePositions[i].y = -1;
        }
    }

    // Check for collision with rock objects
    for (int i = 0; i < ROCK_OBJECTS; i++) {
        if (snake->positions[0].x == rockPositions[i].x && snake->positions[0].y == rockPositions[i].y) {
            bonus_score -= 100;
            snake->hearts--;  // Decrement the number of hearts
            // Remove the object from the game by setting its position to (-1, -1)
            rockPositions[i].x = -1;
            rockPositions[i].y = -1;
            if (snake->hearts == 0) {
                printfu("Game over! You're out of hearts.\n");
                fillScreen(00000);
                drawImage(loseScreen.pixel_data, loseScreen.width, loseScreen.height, 0, 0);
                while (1) {} // Enter an infinite loop
            } else {
                printfu("You lost a heart.");
                bonus_score -= 50;
                // Reset the snake's position to the middle of the grid
                snake->positions[0].x = 1;
                snake->positions[0].y = 1;
                snake->length = 1;  // Reset the snake's length


                // Redraw the snake's head
                Position headPos = snake->positions[0];
                drawRect(headPos.x * CELL_SIZE, headPos.y * CELL_SIZE, (headPos.x + 1) * CELL_SIZE - 1, (headPos.y + 1) * CELL_SIZE - 1, SNAKE_COLOR, 1);
                DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);


                // Clear the snake's tail
                Position lastPos = snake->positions[snake->length - 1];
                drawRect(lastPos.x * CELL_SIZE, lastPos.y * CELL_SIZE, (lastPos.x + 1) * CELL_SIZE - 1, (lastPos.y + 1) * CELL_SIZE - 1, mapColor, 1);
                DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);
            }
            return 1; // Collision detected
        } else if (exitStatus != 1){
            rockPositions[i].x = -1;
            rockPositions[i].y = -1;
        }
    }

    return 0; // No collision
}

void DrawGrid(int gridWidth, int gridHeight, int cellSize, unsigned int gridColor) {
    // Draw veritcal lines
    for (int x = 0; x <= gridWidth; x++) {
        drawRect(x * cellSize, 0, x * cellSize, gridHeight * cellSize - 1, gridColor, 0);
    }


    for (int y = 0; y <= gridHeight; y++) {
        drawRect(0, y * cellSize, gridWidth * cellSize - 1, y * cellSize, gridColor, 0);
    }

    // Draw the specified exit based on what map you are at
    if (exitStatus == 0){
        drawImage(rope.pixel_data, rope.width, rope.height, EXIT_CELL_X * CELL_SIZE, EXIT_CELL_Y * CELL_SIZE);
    } else if (exitStatus == 1){
        drawImage(water_exit.pixel_data, water_exit.width, water_exit.height, EXIT_CELL_X * CELL_SIZE, EXIT_CELL_Y * CELL_SIZE);
    } else if (exitStatus == 2){
        drawImage(beach_exit.pixel_data, beach_exit.width, beach_exit.height, EXIT_CELL_X * CELL_SIZE, EXIT_CELL_Y * CELL_SIZE);
    } else if (exitStatus == 3){
        drawImage(home_exit.pixel_data, home_exit.width, home_exit.height, EXIT_CELL_X * CELL_SIZE, EXIT_CELL_Y * CELL_SIZE);
    }
}



// Add a new function to check if a position is inside any of the walls
int IsInsideWall(Position pos) {
    for (int i = 0; i < NUM_WALLS; i++) {
        Position wallStart = walls[i][0];
        Position wallEnd = walls[i][1];
        if (wallStart.x == wallEnd.x) { // Vertical wall
            if (pos.x == wallStart.x && pos.y >= wallStart.y && pos.y <= wallEnd.y) {
                return 1;
            }
        } else { // Horizontal wall
            if (pos.y == wallStart.y && pos.x >= wallStart.x && pos.x <= wallEnd.x) {
                return 1;
            }
        }
    }
    return 0;
}

// Function to draw the snake
void DrawSnake(Snake snake) {
    for (int i = 0; i < snake.length; i++) {
        Position pos = snake.positions[i];
        drawRect(pos.x * CELL_SIZE, pos.y * CELL_SIZE, (pos.x + 1) * CELL_SIZE - 1, (pos.y + 1) * CELL_SIZE - 1, SNAKE_COLOR, 1);
    }
}


// Add a new function to draw the wall
void DrawWall(int gridWidth, int gridHeight, int cellSize, unsigned int wallColor) {
    // Draw the top and bottom walls
    for (int x = 0; x < gridWidth; x++) {
        drawRect(x * cellSize, 0, (x + 1) * cellSize - 1, cellSize - 1, wallColor, 1); // Top wall
        drawRect(x * cellSize, (gridHeight - 1) * cellSize, (x + 1) * cellSize - 1, gridHeight * cellSize - 1, wallColor, 1); // Bottom wall
    }


    // Draw the left and right walls
    for (int y = 0; y < gridHeight; y++) {
        drawRect(0, y * cellSize, cellSize - 1, (y + 1) * cellSize - 1, wallColor, 1); // Left wall
        drawRect((gridWidth - 1) * cellSize, y * cellSize, gridWidth * cellSize - 1, (y + 1) * cellSize - 1, wallColor, 1); // Right wall
    }


    // Draw the walls inside the grid according to the walls array
    for (int i = 0; i < NUM_WALLS; i++) {
        Position start = walls[i][0];
        Position end = walls[i][1];
        if (start.x == end.x) { // Vertical wall
            drawRect(start.x * cellSize, start.y * cellSize, (start.x + 1) * cellSize - 1, (end.y + 1) * cellSize - 1, wallColor, 1);
        } else { // Horizontal wall
            drawRect(start.x * cellSize, start.y * cellSize, (end.x + 1) * cellSize - 1, (start.y + 1) * cellSize - 1, wallColor, 1);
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


    // Check for collisions with the wall or going out of bounds
    if (snake->positions[0].x == 0 || snake->positions[0].x == GRID_WIDTH - 1 || snake->positions[0].y == 0 || snake->positions[0].y == GRID_HEIGHT - 1 || IsInsideWall(snake->positions[0])) {
        snake->hearts--;  // Decrement the number of hearts
        if (snake->hearts == 0) {
            printfu("Game over! You're out of hearts.\n");
            fillScreen(00000);
            drawImage(loseScreen.pixel_data, loseScreen.width, loseScreen.height, 0, 0);
            while (1) {} // Enter an infinite loop
        } else {
            printfu("You lost a heart.");
            // Reset the snake's position to the middle of the grid
            snake->positions[0].x = 1;
            snake->positions[0].y = 1;
            snake->length = 1;  // Reset the snake's length

            // Redraw the snake's head
            Position headPos = snake->positions[0];
            drawRect(headPos.x * CELL_SIZE, headPos.y * CELL_SIZE, (headPos.x + 1) * CELL_SIZE - 1, (headPos.y + 1) * CELL_SIZE - 1, SNAKE_COLOR, 1);
            DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);


            // Clear the snake's tail
            drawRect(lastPos.x * CELL_SIZE, lastPos.y * CELL_SIZE, (lastPos.x + 1) * CELL_SIZE - 1, (lastPos.y + 1) * CELL_SIZE - 1, mapColor, 1);
            DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);
        }
    } else if (snake->positions[0].x == EXIT_CELL_X && snake->positions[0].y == EXIT_CELL_Y) {
        // Snake collided with the exit cell
        fillScreen(00000);
        roomStatus = 1;
    } else {
        // Redraw the snake's head
        Position headPos = snake->positions[0];
        drawRect(headPos.x * CELL_SIZE, headPos.y * CELL_SIZE, (headPos.x + 1) * CELL_SIZE - 1, (headPos.y + 1) * CELL_SIZE - 1, SNAKE_COLOR, 1);
        DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);


        // Clear the snake's tail
        drawRect(lastPos.x * CELL_SIZE, lastPos.y * CELL_SIZE, (lastPos.x + 1) * CELL_SIZE - 1, (lastPos.y + 1) * CELL_SIZE - 1, mapColor, 1);
        DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);
    }
}


// Function to read controller input for snake movement
void ReadController(Snake* snake) {
    Read_SNES();
    int buttonPressed = 0;

    for (int i = 0; i < 16; i++)
    {
        if(buttons[i] != previousButton[i])
        {
            switch(i)
            {
                case(3):
                    if (buttons[i])
                    {
                        paused = 1;
                        printfu("Start is being pressed!\n");
                        buttonPressed = 1;
                    }
                    break;
                case(4):
                    if (buttons[i])
                    {
                        snake->direction.x = 0;
                        snake->direction.y = -1;
                        printfu("Up is being pressed!\n");
                        buttonPressed = 1;
                    }
                    break;
                case(5):
                    if (buttons[i])
                    {
                        snake->direction.x = 0;
                        snake->direction.y = 1;
                        printfu("Down is being pressed!\n");
                        buttonPressed = 1;
                    }
                    break;
                case(6):
                    if (buttons[i])
                    {
                        snake->direction.x = -1;
                        snake->direction.y = 0;
                        printfu("Left is being pressed!\n");
                        buttonPressed = 1;
                    }
                    break;
                case(7):
                    if (buttons[i])
                    {
                        snake->direction.x = 1;
                        snake->direction.y = 0;
                        printfu("Right is being pressed!\n");                        
                        buttonPressed = 1;
                    }
                    break;
            }
            // Update the previous button state
            previousButton[i] = buttons[i];
        }
    }

    // If no button is pressed, stop the snake
    if (!buttonPressed) {
        snake->direction.x = 0;
        snake->direction.y = 0;
    }
}

// Reading controller input for pause screen
void ReadPauseController(){
    Read_SNES();
    // Check each button
    for (int i = 0; i < 16; i++)
    {
        // If the button state has changed since the last frame
        if (buttons[i] != previousButton[i])
        {
            // Handle the button press
            switch(i)
            {
                case(3):
                    if (buttons[i]) {
                        printfu("Game is resuming!\n");
                        fillScreen(mapColor);
                        DrawWall(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, wallColor);
                        paused = 0;
                    }
                    break;
                case(5):
                    if (buttons[i]) {
                        selectedButton = 1;
                        printfu("Choose quit\n");
                    }
                    break;
                case(4):
                    if (buttons[i]) {
                        selectedButton = 0;
                        printfu("Choose restart\n");
                    }
                    break;
                case(8):
                    if (buttons[i]) {
                        if (selectedButton == 0)
                        {
                            printfu("Game is restarting!\n");
                            paused = 2;
                        }
                        else
                        {
                            fillScreen(00000);
                            printfu("Quitting the game!\n");
                            while (1) {}
                        }
                    }
            }
            // Update the previous button state
            previousButton[i] = buttons[i];
        }
    }
}

void UpdateHearts(int hearts) {
    int heartSize = 32; // Each heart is 32x32 pixels
    int startX = 0; // Starting x-coordinate for drawing hearts
    int y = 0; // Fixed y-coordinate for drawing hearts
    int padding = 5; // Padding between hearts
    int totalWidth = (heartSize + padding) * hearts * 4; // Extra padding the get rid of previous hearts

    // Clear the area where hearts are drawn
    drawRect(startX, y, startX + totalWidth + padding, y + heartSize, wallColor, 1);

    // Draw hearts based on the number of hearts
    for (int i = 0; i < hearts; i++) {
        drawImage(heart.pixel_data, heart.width, heart.height, startX + (heartSize + padding) * i, y);
    }
}

// Function to check the elapsed time. (lose_timer in seconds, start_time in micro)
void check_elapsed_time(unsigned int start_time, unsigned int lose_timer) {
    // Capture the current timer value
    unsigned int end_time = read_timer();

    // Calculate the elapsed time in microseconds
    unsigned int elapsed_time = end_time - start_time;

    // Convert elapsed time to seconds
    float seconds = (float)elapsed_time / 1e6;

    if (seconds >= lose_timer) {
        // Print the message
        printfu("5 minutes have passed!\n");
        printfu("Game over!\n");
        fillScreen(00000);
        drawImage(loseScreen.pixel_data, loseScreen.width, loseScreen.height, 0, 0);
        while (1){} //infinite loop to end game
        
    }
}

void DrawApple(){
    // Draw each apple based on its position
    for (int i = 0; i < NUM_APPLES; i++) {
        if (applePositions[i].x != -1 && applePositions[i].y != -1) {
            drawImage(apple.pixel_data, apple.width, apple.height,
                      applePositions[i].x * CELL_SIZE, applePositions[i].y * CELL_SIZE);
        } else {
            // Clear the area where the apple was drawn
            drawRect(applePositions[i].x * CELL_SIZE, applePositions[i].y * CELL_SIZE,
                     (applePositions[i].x + 1) * CELL_SIZE - 1, (applePositions[i].y + 1) * CELL_SIZE - 1,
                     mapColor, 1);
        }
    }
}

// Function to draw all the worms
void DrawWorm() {
    // Draw each worm based on its position
    for (int i = 0; i < NUM_WORMS; i++) {
        if (wormPositions[i].x != -1 && wormPositions[i].y != -1) {
            drawImage(worm.pixel_data, worm.width, worm.height,
                      wormPositions[i].x * CELL_SIZE, wormPositions[i].y * CELL_SIZE);
        } else {
            // Clear the area where the worm was drawn
            drawRect(wormPositions[i].x * CELL_SIZE, wormPositions[i].y * CELL_SIZE,
                     (wormPositions[i].x + 1) * CELL_SIZE - 1, (wormPositions[i].y + 1) * CELL_SIZE - 1,
                     mapColor, 1);
        }
    }
}

void DrawTre(){
    // Draw each tree object based on its position
    for (int i = 0; i < TREE_OBJECTS; i++) {
        if (treePositions[i].x != -1 && treePositions[i].y != -1) {
            drawImage(tree.pixel_data, tree.width, tree.height,
                    treePositions[i].x * CELL_SIZE, treePositions[i].y * CELL_SIZE);
        } else {
            // Clear the area where the tree was drawn
            drawRect(treePositions[i].x * CELL_SIZE, treePositions[i].y * CELL_SIZE,
                    (treePositions[i].x + 1) * CELL_SIZE - 1, (treePositions[i].y + 1) * CELL_SIZE - 1,
                    mapColor, 1);
        }
    }
}

void DrawRoc(){
    // Draw each rock object based on its position
    for (int i = 0; i < ROCK_OBJECTS; i++) {
        if (rockPositions[i].x != -1 && rockPositions[i].y != -1) {
            drawImage(rock.pixel_data, rock.width, rock.height,
                    rockPositions[i].x * CELL_SIZE, rockPositions[i].y * CELL_SIZE);
        } else {
            // Clear the area where the rock was drawn
            drawRect(rockPositions[i].x * CELL_SIZE, rockPositions[i].y * CELL_SIZE,
                    (rockPositions[i].x + 1) * CELL_SIZE - 1, (rockPositions[i].y + 1) * CELL_SIZE - 1,
                    mapColor, 1);
        }
    }
}

void DrawCor(){
    // Draw each coral object based on its position
    for (int i = 0; i < CORAL_OBJECTS; i++) {
        if (coralPositions[i].x != -1 && coralPositions[i].y != -1) {
            drawImage(coral.pixel_data, coral.width, coral.height,
                    coralPositions[i].x * CELL_SIZE, coralPositions[i].y * CELL_SIZE);
        } else {
            // Clear the area where the coral was drawn
            drawRect(coralPositions[i].x * CELL_SIZE, coralPositions[i].y * CELL_SIZE,
                    (coralPositions[i].x + 1) * CELL_SIZE - 1, (coralPositions[i].y + 1) * CELL_SIZE - 1,
                    mapColor, 1);
        }
    }
}

void DrawCac(){
    // Draw each cactus object based on its position
    for (int i = 0; i < NUM_CAC; i++) {
        if (cacPositions[i].x != -1 && cacPositions[i].y != -1) {
            drawImage(cactus.pixel_data, cactus.width, cactus.height,
                      cacPositions[i].x * CELL_SIZE, cacPositions[i].y * CELL_SIZE);
        } else {
            // Clear the area where the cactus object was drawn
            drawRect(cacPositions[i].x * CELL_SIZE, cacPositions[i].y * CELL_SIZE,
                     (cacPositions[i].x + 1) * CELL_SIZE - 1, (cacPositions[i].y + 1) * CELL_SIZE - 1,
                     mapColor, 1);
        }
    }
}

void DrawClock() {
    // Draw each clock object based on its position
    for (int i = 0; i < NUM_CLOCKS; i++) {
        if (clockPositions[i].x != -1 && clockPositions[i].y != -1) {
            drawImage(clock.pixel_data, clock.width, clock.height,
                      clockPositions[i].x * CELL_SIZE, clockPositions[i].y * CELL_SIZE);
        } else {
            // Clear the area where the clock object was drawn
            drawRect(clockPositions[i].x * CELL_SIZE, clockPositions[i].y * CELL_SIZE,
                     (clockPositions[i].x + 1) * CELL_SIZE - 1, (clockPositions[i].y + 1) * CELL_SIZE - 1,
                     mapColor, 1);
        }
    }
}

// Function to initialize all of the objects to -1 (so that every object doesn't spawn on map 1)
void initObj(){
    // Loop through cacPositions
    for (int i = 0; i < NUM_CAC; i++) {
        cacPositions[i].x = -1;
        cacPositions[i].y = -1;
    }

    // Loop through monkPositions
    for (int i = 0; i < MONK_OBJECTS; i++) {
        monkPositions[i].x = -1;
        monkPositions[i].y = -1;
    }

    // Loop through treePositions
    for (int i = 0; i < TREE_OBJECTS; i++) {
        treePositions[i].x = -1;
        treePositions[i].y = -1;
    }

    // Loop through rockPositions
    for (int i = 0; i < ROCK_OBJECTS; i++) {
        rockPositions[i].x = -1;
        rockPositions[i].y = -1;
    }

    // Loop through coralPositions
    for (int i = 0; i < CORAL_OBJECTS; i++) {
        coralPositions[i].x = -1;
        coralPositions[i].y = -1;
    }
}

// Function to calculate score based on time taken and additional score
int calculate_score(unsigned int start_time, unsigned int end_time, int additional_score) {
    unsigned int elapsed_time = end_time - start_time;
    int score = 1000 - (elapsed_time / 10); // MAX_SCORE - (elapsed_time / TIME_SCALE_FACTOR)
    score += additional_score;
    if (score > 1000) {
        score = 1000;
    }
    return score;
}

int main() {
    init_framebuffer();

    // Draw the start screen and the buttons
    drawImage(startScreen.pixel_data, startScreen.width, startScreen.height, 0, 0);
    drawImage(startButton.pixel_data, startButton.width, startButton.height, 384, 450);
    drawImage(quitButton.pixel_data, quitButton.width, quitButton.height, 384, 600);


    // Initialize GPIO Pins
    Init_GPIO(SNES_LATCH, 1);
    Init_GPIO(SNES_CLOCK, 1);
    Init_GPIO(SNES_DATA, 0);


    Read_SNES();
    for(int i = 0; i <  16; i++)
    {
        previousButton[i] = buttons[i];
    }


    int gameStarted = 0;
    while(1)
    {
        // Read the current button states
        Read_SNES();


        // Check each button
        for (int i = 0; i < 16; i++)
        {
            // If the button state has changed since the last frame
            if (buttons[i] != previousButton[i])
            {
                // Handle the button press
                switch(i)
                {
                    case(5):
                        if (buttons[i]) {
                            selectedButton = 1;
                            printfu("Choose quit\n");
                        }
                        break;
                    case(4):
                        if (buttons[i]) {
                            selectedButton = 0;
                            printfu("Choose start\n");
                        }
                        break;
                    case(8):
                        if (buttons[i]) {
                            if (selectedButton == 0)
                            {
                                printfu("Game is starting!\n");
                                gameStarted = 1; // Set gameStarted to 1 when the start button is pressed
                                drawImage(easyButton.pixel_data, easyButton.width, easyButton.height, 384, 450);
                                drawImage(hardButton.pixel_data, hardButton.width, hardButton.height, 384, 600);
                            }
                            else
                            {
                                fillScreen(00000);
                                printfu("Game is ending!\n");
                                return 0;
                            }
                        }
                }
                // Update the previous button state
                previousButton[i] = buttons[i];
            }
        }


        // Update the screen based on the selected button
        if(gameStarted == 0) // If the game has not started, draw the start and quit buttons
        {
            if(selectedButton == 0)
            {
                drawRect(384, 450, 384 + startButton.width, 450 + startButton.height, 0xFF0000, 0); // Red color
                drawRect(384, 600, 384 + quitButton.width, 600 + quitButton.height, 0xF68633, 0);
            }
            else
            {
                drawRect(384, 450, 384 + startButton.width, 450 + startButton.height, 0xF68633, 0); // Red color
                drawRect(384, 600, 384 + quitButton.width, 600 + quitButton.height, 0xFF0000, 0);
            }
        }
        else // If the game has started, draw the easy and hard buttons
        {
            if(selectedButton == 0)
            {
                drawRect(384, 450, 384 + easyButton.width, 450 + easyButton.height, 0xFF0000, 0); // Red color
                drawRect(384, 600, 384 + hardButton.width, 600 + hardButton.height, 0xF68633, 0);
            }
            else
            {
                drawRect(384, 450, 384 + easyButton.width, 450 + easyButton.height, 0xF68633, 0); // Red color
                drawRect(384, 600, 384 + hardButton.width, 600 + hardButton.height, 0xFF0000, 0);
            }
        }


        if(gameStarted == 1) // If the game has started, wait for the user to select a difficulty
        {
            while(1)
            {
                // Read the current button states
                Read_SNES();


                // Check each button
                for (int i = 0; i < 16; i++)
                {
                    // If the button state has changed since the last frame
                    if (buttons[i] != previousButton[i])
                    {
                        // Handle the button press
                        switch(i)
                        {
                            case(5):
                                if (buttons[i]) {
                                    selectedButton = 1;
                                    printfu("Choose hard\n");
                                }
                                break;
                            case(4):
                                if (buttons[i]) {
                                    selectedButton = 0;
                                    printfu("Choose easy\n");
                                }
                                break;
                            case(8):
                                if (buttons[i]) {
                                    if (selectedButton == 0)
                                    {
                                        printfu("Easy game is starting!\n");
                                        goto JUNGLE_MAP;
                                    }
                                    else
                                    {
                                        printfu("Hard game is starting!\n");
                                        goto JUNGLE_MAP;
                                    }
                                }
                        }


                        // Update the previous button state
                        previousButton[i] = buttons[i];
                    }
                }


                // Update the screen based on the selected button
                if(selectedButton == 0)
                {
                    drawRect(384, 450, 384 + easyButton.width, 450 + easyButton.height, 0xFF0000, 0); // Red color
                    drawRect(384, 600, 384 + hardButton.width, 600 + hardButton.height, 0xF68633, 0);
                }
                else
                {
                    drawRect(384, 450, 384 + easyButton.width, 450 + easyButton.height, 0xF68633, 0); // Red color
                    drawRect(384, 600, 384 + hardButton.width, 600 + hardButton.height, 0xFF0000, 0);
                }
            }
        }
    }


    JUNGLE_MAP:

        // For Jungle Map

        // Capture the initial timer value
        unsigned int start_time = read_timer();
        // 300 seconds = 5 minutes
        unsigned int lose_timer = 300;

        walls[0][0].x = 1; walls[0][0].y = 2;
        walls[0][1].x = 1; walls[0][1].y = 8;

        walls[1][0].x = 4; walls[1][0].y = 4;
        walls[1][1].x = 8; walls[1][1].y = 4;

        walls[2][0].x = 7; walls[2][0].y = 9;
        walls[2][1].x = 7; walls[2][1].y = 14;

        walls[3][0].x = 10; walls[3][0].y = 10;
        walls[3][1].x = 16; walls[3][1].y = 10;

        walls[4][0].x = 13; walls[4][0].y = 13;
        walls[4][1].x = 13; walls[4][1].y = 19;

        walls[5][0].x = 16; walls[5][0].y = 16;
        walls[5][1].x = 22; walls[5][1].y = 16;

        walls[6][0].x = 19; walls[6][0].y = 1;
        walls[6][1].x = 19; walls[6][1].y = 7;

        walls[7][0].x = 22; walls[7][0].y = 19;
        walls[7][1].x = 28; walls[7][1].y = 19;

        walls[8][0].x = 25; walls[8][0].y = 4;
        walls[8][1].x = 25; walls[8][1].y = 10;

        walls[9][0].x = 28; walls[9][0].y = 13;
        walls[9][1].x = 34; walls[9][1].y = 13;

        walls[10][0].x = 31; walls[10][0].y = 16;
        walls[10][1].x = 31; walls[10][1].y = 22;

        walls[11][0].x = 34; walls[11][0].y = 7;
        walls[11][1].x = 40; walls[11][1].y = 7;

        walls[12][0].x = 37; walls[12][0].y = 10;
        walls[12][1].x = 37; walls[12][1].y = 16;

        walls[13][0].x = 40; walls[13][0].y = 13;
        walls[13][1].x = 46; walls[13][1].y = 13;

        walls[14][0].x = 43; walls[14][0].y = 16;
        walls[14][1].x = 43; walls[14][1].y = 22;

        walls[15][0].x = 46; walls[15][0].y = 7;
        walls[15][1].x = 52; walls[15][1].y = 7;

        walls[16][0].x = 49; walls[16][0].y = 10;
        walls[16][1].x = 49; walls[16][1].y = 16;

        walls[17][0].x = 52; walls[17][0].y = 13;
        walls[17][1].x = 58; walls[17][1].y = 13;

        walls[18][0].x = 55; walls[18][0].y = 16;
        walls[18][1].x = 55; walls[18][1].y = 22;

        walls[19][0].x = 58; walls[19][0].y = 7;
        walls[19][1].x = 64; walls[19][1].y = 7;

        walls[20][0].x = 61; walls[20][0].y = 10;
        walls[20][1].x = 61; walls[20][1].y = 16;

        walls[21][0].x = 64; walls[21][0].y = 13;
        walls[21][1].x = 70; walls[21][1].y = 13;

        walls[22][0].x = 67; walls[22][0].y = 16;
        walls[22][1].x = 67; walls[22][1].y = 22;

        fillScreen(mapColor);
        DrawWall(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, wallColor);


        Read_SNES();
        for (int i = 0; i < 16; i++)
        {
            previousButton[i] = buttons[i];
        }


        Snake snake;
        snake.length = 1;
        snake.positions[0].x = 1;
        snake.positions[0].y = 1;
        snake.direction.x = 0;
        snake.direction.y = 0;
        snake.hearts = 4;

        initObj();

        // Initialize starting positions and directions for each box
        boxes[0].position.x = 5;
        boxes[0].position.y = 5;
        boxes[0].direction.x = 1;
        boxes[0].direction.y = 1;


        boxes[1].position.x = 15;
        boxes[1].position.y = 9;
        boxes[1].direction.x = -1;
        boxes[1].direction.y = 0;


        boxes[2].position.x = 25;
        boxes[2].position.y = 15;
        boxes[2].direction.x = 0;
        boxes[2].direction.y = -1;

        applePositions[0].x = 5;
        applePositions[0].y = 3;
        applePositions[1].x = 4;
        applePositions[1].y = 12;
        applePositions[2].x = 29;
        applePositions[2].y = 5;
        applePositions[3].x = 8;
        applePositions[3].y = 20;
        applePositions[4].x = 25;
        applePositions[4].y = 25;

        treePositions[0].x = 15;
        treePositions[0].y = 4;
        treePositions[1].x = 1;
        treePositions[1].y = 10;
        treePositions[2].x = 1;
        treePositions[2].y = 20;
        treePositions[3].x = 15;
        treePositions[3].y = 20;
        treePositions[4].x = 29;
        treePositions[4].y = 1;

        wormPositions[0].x = 6;
        wormPositions[0].y = 3;
        wormPositions[1].x = 4;
        wormPositions[1].y = 11;
        wormPositions[2].x = 27;
        wormPositions[2].y = 5;
        wormPositions[3].x = 7;
        wormPositions[3].y = 22;
        wormPositions[4].x = 25;
        wormPositions[4].y = 25;

        clockPositions[0].x = 18;
        clockPositions[0].y = 20;
        clockPositions[1].x = 22;
        clockPositions[1].y = 9;

        while (1) {

            if (paused == 0) {
                DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);
                DrawSnake(snake);
                ReadController(&snake);
                MoveSnake(&snake);
                DrawTre();
                UpdateHearts(snake.hearts);
                UpdateBoxes();
                check_elapsed_time(start_time, lose_timer);
                CheckBoxCollision(&snake);

                unsigned int elapsed_time  = read_timer();
                if (elapsed_time >= start_time + 30 * 1000000){
                    DrawApple();
                    DrawWorm();
                    DrawClock();
                }

                if (roomStatus == 1) {
                    goto MOUNTAIN_MAP;
                }      

            } 
            else if (paused == 2)
            {
                goto JUNGLE_MAP;
            }
            else 
            {

                drawImage(pauseMenu.pixel_data, pauseMenu.width, pauseMenu.height, 64, 64);
                drawImage(restartButton.pixel_data, restartButton.width, restartButton.height, 384, 352);
                drawImage(quitButton.pixel_data, quitButton.width, quitButton.height, 384, 512);
                while (paused == 1)
                {
                    ReadPauseController();
                    

                    if(selectedButton == 0)
                    {
                        drawRect(384, 352, 384 + restartButton.width, 352 + restartButton.height, 0xFF0000, 0); // Red color
                        drawRect(384, 512, 384 + quitButton.width, 512 + quitButton.height, 0xF68633, 0);
                    }
                    else
                    {
                        drawRect(384, 352, 384 + restartButton.width, 352 + restartButton.height, 0xF68633, 0); // Red color
                        drawRect(384, 512, 384 + quitButton.width, 512 + quitButton.height, 0xFF0000, 0);
                    }
                }                
            }
        }


    MOUNTAIN_MAP:


        roomStatus = 0;
        exitStatus = 1;

        mapColor = 0x808080;
        wallColor = 0x4E4C4D;

        // For Mountain Map
        walls[0][0].x = 1; walls[0][0].y = 2;
        walls[0][1].x = 1; walls[0][1].y = 6;

        walls[1][0].x = 4; walls[1][0].y = 9;
        walls[1][1].x = 10; walls[1][1].y = 9;

        walls[2][0].x = 7; walls[2][0].y = 12;
        walls[2][1].x = 7; walls[2][1].y = 18;

        walls[3][0].x = 10; walls[3][0].y = 15;
        walls[3][1].x = 16; walls[3][1].y = 15;

        walls[4][0].x = 13; walls[4][0].y = 1;
        walls[4][1].x = 13; walls[4][1].y = 7;

        walls[5][0].x = 16; walls[5][0].y = 19;
        walls[5][1].x = 22; walls[5][1].y = 19;

        walls[6][0].x = 19; walls[6][0].y = 4;
        walls[6][1].x = 19; walls[6][1].y = 10;

        walls[7][0].x = 22; walls[7][0].y = 13;
        walls[7][1].x = 28; walls[7][1].y = 13;

        walls[8][0].x = 25; walls[8][0].y = 16;
        walls[8][1].x = 25; walls[8][1].y = 22;

        walls[9][0].x = 28; walls[9][0].y = 7;
        walls[9][1].x = 34; walls[9][1].y = 7;

        walls[10][0].x = 31; walls[10][0].y = 10;
        walls[10][1].x = 31; walls[10][1].y = 16;

        walls[11][0].x = 34; walls[11][0].y = 13;
        walls[11][1].x = 40; walls[11][1].y = 13;

        walls[12][0].x = 37; walls[12][0].y = 16;
        walls[12][1].x = 37; walls[12][1].y = 22;





        fillScreen(mapColor);
        DrawWall(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, wallColor);


        Read_SNES();
        for (int i = 0; i < 16; i++)
        {
            previousButton[i] = buttons[i];
        }


        // Snake snake;
        snake.length = 1;
        snake.positions[0].x = 1;
        snake.positions[0].y = 1;
        snake.direction.x = 0;
        snake.direction.y = 0;

        initObj();

        // Initialize starting positions and directions for each box
        boxes[0].position.x = 5;
        boxes[0].position.y = 5;
        boxes[0].direction.x = 1;
        boxes[0].direction.y = 1;


        boxes[1].position.x = 15;
        boxes[1].position.y = 10;
        boxes[1].direction.x = -1;
        boxes[1].direction.y = 0;


        boxes[2].position.x = 25;
        boxes[2].position.y = 15;
        boxes[2].direction.x = 0;
        boxes[2].direction.y = -1;

        applePositions[0].x = 17;
        applePositions[0].y = 5;
        applePositions[1].x = 14;
        applePositions[1].y = 12;
        applePositions[2].x = 29;
        applePositions[2].y = 5;
        applePositions[3].x = 9;
        applePositions[3].y = 21;
        applePositions[4].x = 30;
        applePositions[4].y = 29;

        wormPositions[0].x = 17;
        wormPositions[0].y = 3;
        wormPositions[1].x = 12;
        wormPositions[1].y = 13;
        wormPositions[2].x = 25;
        wormPositions[2].y = 5;
        wormPositions[3].x = 9;
        wormPositions[3].y = 18;
        wormPositions[4].x = 28;
        wormPositions[4].y = 28;

        rockPositions[0].x = 30;
        rockPositions[0].y = 1;
        rockPositions[1].x = 20;
        rockPositions[1].y = 21;
        rockPositions[2].x = 10;
        rockPositions[2].y = 1;
        rockPositions[3].x = 23;
        rockPositions[3].y = 9;

        clockPositions[0].x = 14;
        clockPositions[0].y = 21;
        clockPositions[1].x = 1;
        clockPositions[1].y = 20;

        while (1) {

            if (paused == 0) {
                DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);
                DrawSnake(snake);
                ReadController(&snake);
                MoveSnake(&snake);
                DrawRoc();
                UpdateHearts(snake.hearts);
                UpdateBoxes();
                check_elapsed_time(start_time, lose_timer);
                CheckBoxCollision(&snake);

                unsigned int elapsed_time  = read_timer();
                if (elapsed_time >= start_time + 30 * 1000000){
                    DrawApple();
                    DrawWorm();
                    DrawClock();
                }

                if (roomStatus == 1) {
                    goto OCEAN_MAP;
                }      

            } 
            else if (paused == 2)
            {
                goto JUNGLE_MAP;
            }
            else 
            {

                drawImage(pauseMenu.pixel_data, pauseMenu.width, pauseMenu.height, 64, 64);
                drawImage(restartButton.pixel_data, restartButton.width, restartButton.height, 384, 352);
                drawImage(quitButton.pixel_data, quitButton.width, quitButton.height, 384, 512);
                while (paused == 1)
                {
                    ReadPauseController();
                    

                    if(selectedButton == 0)
                    {
                        drawRect(384, 352, 384 + restartButton.width, 352 + restartButton.height, 0xFF0000, 0); // Red color
                        drawRect(384, 512, 384 + quitButton.width, 512 + quitButton.height, 0xF68633, 0);
                    }
                    else
                    {
                        drawRect(384, 352, 384 + restartButton.width, 352 + restartButton.height, 0xF68633, 0); // Red color
                        drawRect(384, 512, 384 + quitButton.width, 512 + quitButton.height, 0xFF0000, 0);
                    }
                }                
            }
        }


    OCEAN_MAP:

        roomStatus = 0;
        exitStatus = 2;

        mapColor = 0x174AB0;
        wallColor = 0x040D23;

        // For Ocean Map
        walls[0][0].x = 1; walls[0][0].y = 2;
        walls[0][1].x = 1; walls[0][1].y = 7;

        walls[1][0].x = 4; walls[1][0].y = 4;
        walls[1][1].x = 10; walls[1][1].y = 4;

        walls[2][0].x = 7; walls[2][0].y = 9;
        walls[2][1].x = 7; walls[2][1].y = 13;

        walls[3][0].x = 10; walls[3][0].y = 10;
        walls[3][1].x = 16; walls[3][1].y = 10;

        walls[4][0].x = 13; walls[4][0].y = 13;
        walls[4][1].x = 13; walls[4][1].y = 19;

        walls[5][0].x = 16; walls[5][0].y = 16;
        walls[5][1].x = 22; walls[5][1].y = 16;

        walls[6][0].x = 19; walls[6][0].y = 1;
        walls[6][1].x = 19; walls[6][1].y = 7;

        walls[7][0].x = 22; walls[7][0].y = 19;
        walls[7][1].x = 28; walls[7][1].y = 19;

        walls[8][0].x = 25; walls[8][0].y = 4;
        walls[8][1].x = 25; walls[8][1].y = 10;

        walls[9][0].x = 28; walls[9][0].y = 13;
        walls[9][1].x = 34; walls[9][1].y = 13;

        walls[10][0].x = 31; walls[10][0].y = 16;
        walls[10][1].x = 31; walls[10][1].y = 22;

        walls[11][0].x = 34; walls[11][0].y = 7;
        walls[11][1].x = 40; walls[11][1].y = 7;

        walls[12][0].x = 37; walls[12][0].y = 10;
        walls[12][1].x = 37; walls[12][1].y = 16;

        fillScreen(mapColor);
        DrawWall(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, wallColor);


        Read_SNES();
        for (int i = 0; i < 16; i++)
        {
            previousButton[i] = buttons[i];
        }


        // Snake snake;
        snake.length = 1;
        snake.positions[0].x = 1;
        snake.positions[0].y = 1;
        snake.direction.x = 0;
        snake.direction.y = 0;

        initObj();

        // Initialize starting positions and directions for each box
        boxes[0].position.x = 5;
        boxes[0].position.y = 5;
        boxes[0].direction.x = 1;
        boxes[0].direction.y = 0;


        boxes[1].position.x = 15;
        boxes[1].position.y = 9;
        boxes[1].direction.x = -1;
        boxes[1].direction.y = 0;


        boxes[2].position.x = 25;
        boxes[2].position.y = 15;
        boxes[2].direction.x = 0;
        boxes[2].direction.y = -1;

        applePositions[0].x = 15;
        applePositions[0].y = 5;
        applePositions[1].x = 14;
        applePositions[1].y = 9;
        applePositions[2].x = 29;
        applePositions[2].y = 5;
        applePositions[3].x = 2;
        applePositions[3].y = 10;
        applePositions[4].x = 27;
        applePositions[4].y = 17;

        wormPositions[0].x = 14;
        wormPositions[0].y = 3;
        wormPositions[1].x = 14;
        wormPositions[1].y = 8;
        wormPositions[2].x = 28;
        wormPositions[2].y = 3;
        wormPositions[3].x = 7;
        wormPositions[3].y = 5;
        wormPositions[4].x = 27;
        wormPositions[4].y = 21;

        coralPositions[0].x = 20;
        coralPositions[0].y = 9;
        coralPositions[1].x = 8;
        coralPositions[1].y = 20;
        coralPositions[2].x = 16;
        coralPositions[2].y = 20;
        coralPositions[3].x = 20;
        coralPositions[3].y = 9;
        coralPositions[4].x = 16;
        coralPositions[4].y = 2;

        clockPositions[0].x = 7;
        clockPositions[0].y = 21;
        clockPositions[1].x = 20;
        clockPositions[1].y = 20;
       

        while (1) {

            if (paused == 0) {
                DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);
                DrawSnake(snake);
                ReadController(&snake);
                MoveSnake(&snake);
                DrawCor();
                UpdateHearts(snake.hearts);
                UpdateBoxes();
                check_elapsed_time(start_time, lose_timer);
                CheckBoxCollision(&snake);

                unsigned int elapsed_time  = read_timer();
                if (elapsed_time >= start_time + 30 * 1000000){
                    DrawApple();
                    DrawWorm();
                    DrawClock();
                }

                if (roomStatus == 1) {
                    goto DESERT_MAP;
                }      

            } 
            else if (paused == 2)
            {
                goto JUNGLE_MAP;
            }
            else 
            {

                drawImage(pauseMenu.pixel_data, pauseMenu.width, pauseMenu.height, 64, 64);
                drawImage(restartButton.pixel_data, restartButton.width, restartButton.height, 384, 352);
                drawImage(quitButton.pixel_data, quitButton.width, quitButton.height, 384, 512);
                while (paused == 1)
                {
                    ReadPauseController();
                    

                    if(selectedButton == 0)
                    {
                        drawRect(384, 352, 384 + restartButton.width, 352 + restartButton.height, 0xFF0000, 0); // Red color
                        drawRect(384, 512, 384 + quitButton.width, 512 + quitButton.height, 0xF68633, 0);
                    }
                    else
                    {
                        drawRect(384, 352, 384 + restartButton.width, 352 + restartButton.height, 0xF68633, 0); // Red color
                        drawRect(384, 512, 384 + quitButton.width, 512 + quitButton.height, 0xFF0000, 0);
                    }
                }                
            }
        }


    DESERT_MAP:


        roomStatus = 0;
        exitStatus = 3;

        mapColor = 0xC2B280;
        wallColor = 0xE1BF92;

        // For Desert Map
        walls[0][0].x = 1; walls[0][0].y = 2;
        walls[0][1].x = 1; walls[0][1].y = 9;

        walls[1][0].x = 4; walls[1][0].y = 6;
        walls[1][1].x = 10; walls[1][1].y = 6;

        walls[2][0].x = 7; walls[2][0].y = 9;
        walls[2][1].x = 7; walls[2][1].y = 15;

        walls[3][0].x = 10; walls[3][0].y = 12;
        walls[3][1].x = 16; walls[3][1].y = 12;

        walls[4][0].x = 13; walls[4][0].y = 15;
        walls[4][1].x = 13; walls[4][1].y = 21;

        walls[5][0].x = 16; walls[5][0].y = 18;
        walls[5][1].x = 22; walls[5][1].y = 18;

        walls[6][0].x = 19; walls[6][0].y = 3;
        walls[6][1].x = 19; walls[6][1].y = 9;

        walls[7][0].x = 22; walls[7][0].y = 15;
        walls[7][1].x = 28; walls[7][1].y = 15;

        walls[8][0].x = 25; walls[8][0].y = 2;
        walls[8][1].x = 25; walls[8][1].y = 7;

        walls[9][0].x = 28; walls[9][0].y = 19;
        walls[9][1].x = 34; walls[9][1].y = 19;

        walls[10][0].x = 31; walls[10][0].y = 4;
        walls[10][1].x = 31; walls[10][1].y = 10;

        walls[11][0].x = 34; walls[11][0].y = 13;
        walls[11][1].x = 40; walls[11][1].y = 13;

        walls[12][0].x = 37; walls[12][0].y = 16;
        walls[12][1].x = 37; walls[12][1].y = 22;

        fillScreen(mapColor);
        DrawWall(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, wallColor);


        Read_SNES();
        for (int i = 0; i < 16; i++)
        {
            previousButton[i] = buttons[i];
        }
        // Snake snake;
        snake.length = 1;
        snake.positions[0].x = 1;
        snake.positions[0].y = 1;
        snake.direction.x = 0;
        snake.direction.y = 0;

        initObj();

        // Initialize starting positions and directions for each box
        boxes[0].position.x = 5;
        boxes[0].position.y = 5;
        boxes[0].direction.x = 1;
        boxes[0].direction.y = 1;


        boxes[1].position.x = 15;
        boxes[1].position.y = 10;
        boxes[1].direction.x = -1;
        boxes[1].direction.y = 0;


        boxes[2].position.x = 25;
        boxes[2].position.y = 14; // (25,15) is inside a wall on this map
        boxes[2].direction.x = 0;
        boxes[2].direction.y = -1;

        applePositions[0].x = 10;
        applePositions[0].y = 4;
        applePositions[1].x = 4;
        applePositions[1].y = 10;
        applePositions[2].x = 22;
        applePositions[2].y = 10;
        applePositions[3].x = 7;
        applePositions[3].y = 19;
        applePositions[4].x = 26;
        applePositions[4].y = 16;
        applePositions[5].x = 8;
        applePositions[5].y = 20;

        wormPositions[0].x = 12;
        wormPositions[0].y = 6;
        wormPositions[1].x = 3;
        wormPositions[1].y = 11;
        wormPositions[2].x = 22;
        wormPositions[2].y = 5;
        wormPositions[3].x = 10;
        wormPositions[3].y = 3;
        wormPositions[4].x = 25;
        wormPositions[4].y = 19;

        cacPositions[0].x = 26;
        cacPositions[0].y = 8;
        cacPositions[1].x = 12;
        cacPositions[1].y = 5;
        cacPositions[2].x = 17;
        cacPositions[2].y = 20;

        clockPositions[0].x = 28;
        clockPositions[0].y = 3;
        clockPositions[1].x = 20;
        clockPositions[1].y = 10;

        while (1) {
            if (paused == 0){
                DrawGrid(GRID_WIDTH, GRID_HEIGHT, CELL_SIZE, GRID_COLOR);
                DrawSnake(snake);
                ReadController(&snake);
                MoveSnake(&snake);
                DrawCac();
                UpdateHearts(snake.hearts);
                check_elapsed_time(start_time, lose_timer);
                UpdateBoxes();

                unsigned int elapsed_time  = read_timer();
                if (elapsed_time >= start_time + 30 * 1000000){
                    DrawApple();
                    DrawWorm();
                    DrawClock();
                }

                // Check collision with boxes
                CheckBoxCollision(&snake);

                if (roomStatus == 1) {
                    fillScreen(0x9AAF97); // Winning Screen
                    check_elapsed_time(start_time, lose_timer);
                    unsigned int final_time = read_timer();
                    final_time = (time * 1000000) + final_time; // convert the bonus time added into seconds and calculate score
                    int level_score = calculate_score(start_time, final_time, bonus_score);
                    printfu("Game Complete! You have finished the game!\n");
                    drawImage(winScreen.pixel_data, winScreen.width, winScreen.height, 0, 0);
                    while (1) {} // Enter an infinite loop
                }      
            } else {
                drawImage(pauseMenu.pixel_data, pauseMenu.width, pauseMenu.height, 64, 64);
                drawImage(restartButton.pixel_data, restartButton.width, restartButton.height, 384, 352);
                drawImage(quitButton.pixel_data, quitButton.width, quitButton.height, 384, 512);
                while (paused == 1)
                {   
                    ReadPauseController();
                    if(selectedButton == 0)
                    {
                        drawRect(384, 352, 384 + restartButton.width, 352 + restartButton.height, 0xFF0000, 0); // Red color
                        drawRect(384, 512, 384 + quitButton.width, 512 + quitButton.height, 0xF68633, 0);
                    }
                    else
                    {
                        drawRect(384, 352, 384 + restartButton.width, 352 + restartButton.height, 0xF68633, 0); // Red color
                        drawRect(384, 512, 384 + quitButton.width, 512 + quitButton.height, 0xFF0000, 0);
                    }
                }
            }
        }
}