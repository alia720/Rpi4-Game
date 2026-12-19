# Snake Run 🐍 for the Raspberry Pi 4

**Snake Run** is a snake game written in C and AArch64 assembly. It runs **bare metal** on a Raspberry Pi 4, with no operating system, and takes input from a real **SNES controller** wired to the Pi's GPIO pins.

> 🎓 **This is a CPSC 359 (Computing Machinery II) project**, built for the Winter 2024 term by **Sunny Hoang** and **Ali Al-Yasseen**.

![Snake Run start screen](docs/screenshots/start-screen.png)

---

## Screenshots

| Start screen | Start screen with the game grid |
| :---: | :---: |
| ![Start screen](docs/screenshots/start-screen.png) | ![Start screen with the 32 x 24 game grid](docs/screenshots/start-screen-with-grid.png) |
| The title screen, drawn straight into the framebuffer at 1024 × 768. | What `main.c` currently draws: the title screen with a 32 × 24 grid of 32 px cells on top. |

**Sprite sheet:** the snake's head, body, turn and tail pieces, plus the apple it eats.

<img src="docs/screenshots/snake-sprite-2x.png" alt="Snake and apple sprite sheet" width="320">

> These images are rendered from the image data compiled into the game (`startScreen.h` and `snake.h`), using the same 1024 × 768 resolution and grid settings as `main.c`. They show what the Pi draws on the screen.

---

## Features

- **Bare metal:** boots directly into our own `kernel8.img`, with no Linux and no standard library.
- **Framebuffer graphics:** asks the GPU for a 1024 × 768, 32-bit framebuffer through the VideoCore mailbox, then draws pixels, rectangles, full-screen images and the play grid.
- **SNES controller driver:** reads all 16 button bits from the controller by bit-banging the latch, clock and data lines over GPIO, timed with the Pi's system timer.
- **UART debug output:** sends text to a serial console at 115200 baud (8N1) on GPIO 14 and 15.
- **Custom art:** a jungle title screen and a snake and apple sprite sheet, exported from GIMP as C source.

## Project status

This is a course project and the game is still being built. Right now:

- [x] Framebuffer setup and drawing routines
- [x] Title screen
- [x] Game grid
- [x] Snake and apple sprites
- [x] SNES controller driver (as a standalone program that prints each button press over UART)
- [ ] Hook the controller up to the game loop
- [ ] Snake movement, growth, collisions and score

---

## Repository layout

```
Rpi4-Game/
├── boilerplate+video/        # The game: framebuffer graphics
│   ├── source/
│   │   ├── main.c            # Entry point: draws the title screen and the grid
│   │   ├── framebuffer.c/.h  # Mailbox framebuffer setup, drawPixel, drawRect, drawImage
│   │   ├── startScreen.h     # 1024×768 RGBA title screen (GIMP C export)
│   │   ├── snake.h           # 160×160 snake and apple sprite sheet (GIMP C export)
│   │   ├── mbox.c/.h         # VideoCore mailbox interface
│   │   ├── uart.c/.h         # Serial console
│   │   ├── gpio.h            # GPIO register addresses
│   │   └── start.S           # Boot code: parks the extra cores, sets up the stack, calls main
│   ├── link.ld               # Linker script
│   ├── makefile
│   └── rpi4.cfg              # OpenOCD config for JTAG debugging
├── SNES_Controller/          # The SNES controller driver
│   ├── source/snes.c         # Reads the controller and prints button presses over UART
│   └── ...                   # Same boot, UART and mailbox support files as above
└── docs/screenshots/         # Images used in this README
```

---

## Hardware

- Raspberry Pi 4 Model B
- SNES controller, wired to the Pi's GPIO
- An HDMI display
- A USB to serial adapter for the UART console (optional, but needed to see the controller output)
- A JTAG adapter for OpenOCD debugging (optional)

### SNES controller wiring

| SNES signal | Raspberry Pi GPIO | Direction |
| --- | --- | --- |
| Latch | GPIO 9 | Output |
| Data | GPIO 10 | Input |
| Clock | GPIO 11 | Output |
| +5V / GND | 5V / GND | Power |

### Button order

The driver shifts in 16 bits on every read. The first 12 are buttons:

| Bit | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 |
| --- | - | - | - | - | - | - | - | - | - | - | -- | -- |
| Button | B | Y | Select | Start | Up | Down | Left | Right | A | X | L | R |

In the standalone driver, pressing **Start** ends the program.

---

## Building

You need the bare-metal AArch64 GNU toolchain (`aarch64-elf-gcc`, `aarch64-elf-ld` and `aarch64-elf-objcopy`) on your `PATH`.

Build the game:

```bash
cd boilerplate+video
mkdir -p build
make
```

Build the SNES controller driver:

```bash
cd SNES_Controller
mkdir -p build
make
```

Each build produces `kernel8.img` (the image the Pi boots), along with `kernel8.elf` and `kernel8.map` for debugging.

## Running on the Pi

1. Format a microSD card as FAT32 and copy the Raspberry Pi 4 boot firmware onto it (`start4.elf`, `fixup4.dat` and the `bcm2711-rpi-4-b.dtb` device tree).
2. Copy the `kernel8.img` you built to the root of the card.
3. Connect the display, the SNES controller and, if you want console output, the serial adapter (115200 baud, 8N1).
4. Power on the Pi.

To debug over JTAG instead, use the OpenOCD config that ships with each program:

```bash
openocd -f rpi4.cfg
```

Then attach `aarch64-elf-gdb` to `kernel8.elf`.

---

## Credits

- **Sunny Hoang** and **Ali Al-Yasseen**: game code, SNES driver and art.
- **CPSC 359, Winter 2024**: course boilerplate, including the makefile and a lower-resolution framebuffer, provided by Mohamad Elzohbi.
- Boot, UART and mailbox code by bzt ([bztsrc](https://github.com/bztsrc)) and Ethan Faust, used under the MIT license. The framebuffer code is adapted from [isometimes/rpi4-osdev](https://github.com/isometimes/rpi4-osdev).
