#include "gpio.h"
#include "uart.h"
#include "framebuffer.h"
#include "startScreen.h"
#include "startButton.h"
#include "quitButton.h"
#include "testStartScreen.h"
#include "snake.h"
// #include "snes.h"

// Global variable to hold the selected button
int selectedButton = 0;

// System Timer Register Address
#define CLO_REG 0x7E003004

// SNES Controller Pin Assignments
#define SNES_LATCH 9
#define SNES_CLOCK 11
#define SNES_DATA 10

int buttons[16]; // Global array to hold the state of each button
int previousButton[16];

// Function Prototypes
void Init_GPIO(int pin, int mode);
void Write_Latch(int value);
void Write_Clock(int value);
int Read_Data();
void Wait(unsigned int microseconds);
void Read_SNES();
void printfu(char *str);

void printfu(char *str) {
   uart_puts(str);
}

void Init_GPIO(int pin, int mode) {
    if (pin == 9) {
        // Initializes Latch (GPIO9)
        unsigned int* gpfsel = (unsigned int*)GPFSEL0; // Address for GPFSEL0
        unsigned int reg_value = *gpfsel;
        reg_value &= ~(0b111 << 27); // Clear bits for pin 9
        reg_value |= mode << 27; // Set function code for pin 9
        *gpfsel = reg_value; // Write back to GPFSEL0
    } else if (pin == 10) {
        // Initializes Data (GPIO10)
        unsigned int* gpfsel = (unsigned int*)GPFSEL1; // Address for GPFSEL1
        unsigned int reg_value = *gpfsel;
        reg_value &= ~(0b111 << 0); // Clear bits for pin 10
        reg_value |= mode << 0; // Set function code for pin 10
        *gpfsel = reg_value; // Write back to GPFSEL1
    } else {
        // Initializes Clock (GPIO11)
        unsigned int* gpfsel = (unsigned int*)GPFSEL1; // Address for GPFSEL1
        unsigned int reg_value = *gpfsel;
        reg_value &= ~(0b111 << 3); // Clear bits for pin 11
        reg_value |= mode << 3; // Set function code for pin 11
        *gpfsel = reg_value; // Write back to GPFSEL1
    }
}

// Write to SNES Latch GPIO
void Write_Latch(int value) {
   unsigned int* gpset = (unsigned int*)GPSET0;
   unsigned int* gpclr = (unsigned int*)GPCLR0;
   if (value)
       *gpset = 1 << SNES_LATCH;
   else
       *gpclr = 1 << SNES_LATCH;
}

// Write to SNES Clock GPIO
void Write_Clock(int value) {
   unsigned int* gpset = (unsigned int*)GPSET0;
   unsigned int* gpclr = (unsigned int*)GPCLR0;
   if (value)
       *gpset = 1 << SNES_CLOCK;
   else
       *gpclr = 1 << SNES_CLOCK;
}

// Read from SNES Data GPIO
int Read_Data() {
   return (*GPLEV0 >> SNES_DATA) & 1;
}

// Wait Subroutine using System Timer
void Wait(unsigned int microseconds) {
   unsigned int* clo = (unsigned int*)CLO_REG;
   unsigned int target = *clo + microseconds;
   while (*clo < target);
}

void Read_SNES() {
   int i;

   // Set initial state
   Write_Clock(1);
   Write_Latch(1);
   Wait(12);
   Write_Latch(0);

   for (i = 0; i < 16; i++) {
       Wait(6);
       Write_Clock(0);
       Wait(6);
       buttons[i] = Read_Data();
       Write_Clock(1);
   }
}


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
    drawImage(testStartScreen.pixel_data, testStartScreen.width, testStartScreen.height, 0, 0);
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
