#include "gpio.h"
#include "uart.h"
#include "framebuffer.h"
#include "startScreen.h"
#include "startButton.h"
#include "quitButton.h"
#include "snake.h"
#include "snes_driver.h"

// Global variable to hold the selected button
int selectedButton = 0;

// // Function to draw a red non-filled rectangle over the selected button
// void drawSelectedButton() {
//     if (selectedButton == 0) {
//         drawRect(100, 600, 100 + startButton.width, 600 + startButton.height, 0xFF0000, 0); // Red color
//     } else {
//         drawRect(668, 600, 668 + quitButton.width, 600 + quitButton.height, 0xFF0000, 0); // Red color
//     }
// }

// // Thread function for the start screen
// void* startScreenThread(void* arg) {
//     while (1) {
//       // Read button states
//         Read_SNES();

//         // Check for Joy-Pad RIGHT and Joy-Pad LEFT
//         if (buttons[7] && !previousButton[7]) { // Joy-Pad RIGHT
//             selectedButton = 1;
//         } else if (buttons[6] && !previousButton[6]) { // Joy-Pad LEFT
//             selectedButton = 0;
//         }

//         // Check for A button press
//         if (buttons[8] && !previousButton[8]) { // A button
//             if (selectedButton == 0) {
//                 // Start game
//             } else {
//                 // Quit game
//                 return 0;
//             }
//         }

//         // Draw the selected button
//         drawSelectedButton();

//         // Update previous button states
//         for (int i = 0; i < 16; i++) {
//             previousButton[i] = buttons[i];
//         }

//         Wait(100000);
//     }
// }

// void DrawGrid(int gridWidth, int gridHeight, int cellSize, unsigned int gridColor) {
//     // Draw vertical lines
//     for (int x = 0; x <= gridWidth; x++) {
//         drawRect(x * cellSize, 0, x * cellSize, gridHeight * cellSize - 1, gridColor, 0);
//     }

//     // Draw horizontal lines
//     for (int y = 0; y <= gridHeight; y++) {
//         drawRect(0, y * cellSize, gridWidth * cellSize - 1, y * cellSize, gridColor, 0);
//     }
// }


int main() {
    // Initialize the framebuffer
    init_framebuffer();

    // Draw the start screen and the buttons
    drawImage(startScreen.pixel_data, startScreen.width, startScreen.height, 0, 0);
    drawImage(startButton.pixel_data, startButton.width, startButton.height, 100, 600);
    drawImage(quitButton.pixel_data, quitButton.width, quitButton.height, 668, 600);

    // Initialize GPIO Pins
    Init_GPIO(SNES_LATCH, 1);
    Init_GPIO(SNES_CLOCK, 1);
    Init_GPIO(SNES_DATA, 0);

    Read_SNES();
    for(int i = 0; i <  16; i++)
    {
        previousButton[i] = buttons[i];
    }

    while(1)
    {
        Read_SNES();

        for (int i = 0; i < 16; i++)
        {
            if (buttons[i] && !previousButton[i])
            {
                switch(i)
                {
                    case(7):
                        selectedButton = 1;
                        break;
                    case(6):
                        selectedButton = 0;
                        break;
                    case(8):
                        if (selectedButton == 0)
                        {
                            printfu("Game is starting!");
                        }
                        else
                        {
                            fillScreen(00000);
                            printfu("Game is ending!");
                            return 0;
                        }
                }
            }
            previousButton[i] = buttons[i];

            if(selectedButton == 0)
            {
                drawRect(100, 600, 100 + startButton.width, 600 + startButton.height, 0xFF0000, 0); // Red color
                drawRect(668, 600, 668 + quitButton.width, 600 + quitButton.height, 0xF68633, 0);
            }
            else
            {
                drawRect(100, 600, 100 + startButton.width, 600 + startButton.height, 0xF68633, 0); // Red color
                drawRect(668, 600, 668 + quitButton.width, 600 + quitButton.height, 0xFF0000, 0);
            }
        }
        Wait(100000);
        
    }
    return 0;

    // while (1) {
    //     // Read button states
    //     Read_SNES(buttons);

    //     // Check for Joy-Pad RIGHT and Joy-Pad LEFT
    //     if (buttons[7] && !previousButton[7]) { // Joy-Pad RIGHT
    //         selectedButton = 1;
    //     } else if (buttons[6] && !previousButton[6]) { // Joy-Pad LEFT
    //         selectedButton = 0;
    //     }

    //     // Draw a red non-filled rectangle over the selected button
    //     if (selectedButton == 0) {
    //         drawRect(100, 600, 100 + startButton.width, 600 + startButton.height, 0xFF0000, 0); // Red color
    //     } else {
    //         drawRect(668, 600, 668 + quitButton.width, 600 + quitButton.height, 0xFF0000, 0); // Red color
    //     }

    //     // Check for A button press
    //     if (buttons[8] && !previousButton[8]) { // A button
    //         if (selectedButton == 0) {
    //             // Start game
    //             printfu("Start game selected.\n");
    //         } else {
    //             // Quit game
    //             printfu("Quit game selected.\n");
    //             return 0;
    //         }
    //     }

    //     // Update previous button states
    //     for (int i = 0; i < 16; i++) {
    //         previousButton[i] = buttons[i];
    //     }

    //     Wait(100000);
    // }


    // return 0;
}
