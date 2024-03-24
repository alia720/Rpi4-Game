#ifndef SNES_H
#define SNES_H

// SNES Controller Pin Assignments
#define SNES_LATCH 9
#define SNES_CLOCK 11
#define SNES_DATA 10

extern int buttons[16]; // Global array to hold the state of each button
extern int previousButton[16];

// Function Prototypes
void Init_GPIO(int pin, int mode);
void Write_Latch(int value);
void Write_Clock(int value);
int Read_Data();
void Wait(unsigned int microseconds);
void Read_SNES();
void printfu(char *str);

#endif // SNES_H
