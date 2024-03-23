#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include "gpio.h"
#include "uart.h"
#include "framebuffer.h"
#include "startScreen.h"
#include "snake.h"
#include "snes.h" // Assuming snes.c is compiled to snes.o and linked

#define START_BOX_X 100
#define START_BOX_Y 200
#define QUIT_BOX_X 500
#define QUIT_BOX_Y 200
#define BOX_WIDTH 200
#define BOX_HEIGHT 100
#define RED_COLOR 0xFF0000
#define WHITE_COLOR 0xFFFFFF

int selection = 0; // 0 for "Start", 1 for "Quit"

// This function will be run by the input thread
void *read_input(void *arg) {
    while (1) {
        // Read SNES controller
        Read_SNES();

        // Check for Joy-pad right and left buttons
        if (buttons[6] && !previousButton[6]) { // Joy-pad LEFT
            selection = 0;
        } else if (buttons[7] && !previousButton[7]) { // Joy-pad RIGHT
            selection = 1;
        }

        // Save current button states
        for (int i = 0; i < 16; i++) {
            previousButton[i] = buttons[i];
        }

        Wait(100000);
    }
    return NULL;
}

// This function will be run by the display thread
void *update_display(void *arg) {
    while (1) {
        // Clear screen
        fillScreen(0x000000);

        // Draw "Start" and "Quit" boxes
        drawRect(START_BOX_X, START_BOX_Y, START_BOX_X + BOX_WIDTH, START_BOX_Y + BOX_HEIGHT, WHITE_COLOR, 1);
        drawRect(QUIT_BOX_X, QUIT_BOX_Y, QUIT_BOX_X + BOX_WIDTH, QUIT_BOX_Y + BOX_HEIGHT, WHITE_COLOR, 1);

        // Draw red selection box
        if (selection == 0) {
            drawRect(START_BOX_X, START_BOX_Y, START_BOX_X + BOX_WIDTH, START_BOX_Y + BOX_HEIGHT, RED_COLOR, 0);
        } else {
            drawRect(QUIT_BOX_X, QUIT_BOX_Y, QUIT_BOX_X + BOX_WIDTH, QUIT_BOX_Y + BOX_HEIGHT, RED_COLOR, 0);
        }

        Wait(100000);
    }
    return NULL;
}

int main() {
    pthread_t input_thread, display_thread;

    // Initialize GPIO Pins
    Init_GPIO(SNES_LATCH, 1);
    Init_GPIO(SNES_CLOCK, 1);
    Init_GPIO(SNES_DATA, 0);

    // Create the input and display threads
    if (pthread_create(&input_thread, NULL, &read_input, NULL) != 0) {
        fprintf(stderr, "Error creating input thread\n");
        return 1;
    }
    if (pthread_create(&display_thread, NULL, &update_display, NULL) != 0) {
        fprintf(stderr, "Error creating display thread\n");
        return 1;
    }

    // Wait for the input thread to finish
    if (pthread_join(input_thread, NULL) != 0) {
        fprintf(stderr, "Error joining input thread\n");
        return 1;
    }

    // The display thread runs indefinitely, so we don't need to join it

    return 0;
}
