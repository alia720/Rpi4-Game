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

int main() {
    // Initialize the framebuffer
    init_framebuffer();

    // Draw the start screen and the buttons
    drawImage(startScreen.pixel_data, startScreen.width, startScreen.height, 0, 0);
    // fillScreen(0xFFFFFF);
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
                    case(7):
                        if (buttons[i]) {
                            selectedButton = 1;
                            printfu("Choose quit\n");
                        }
                        break;
                    case(6):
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
}
