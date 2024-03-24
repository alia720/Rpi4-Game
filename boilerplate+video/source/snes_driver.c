// Created by:
// Sunny Hoang (30170708) and Ali Al Yasseen (30151000)

#include "gpio.h"
#include "uart.h"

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