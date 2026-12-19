# Snake Run 🐍 for the Raspberry Pi 4

**Snake Run** is a maze game written in C and AArch64 assembly. It runs **bare metal** on a Raspberry Pi 4, with no operating system, and takes input from a real **SNES controller** wired to the Pi's GPIO pins. Guide the snake through four worlds, dodge the animals and hazards, and reach each world's exit before the five-minute clock runs out.

> 🎓 **This is a CPSC 359 (Computing Machinery II) project**, built for the Winter 2024 term by **Sunny Hoang** and **Ali Al-Yasseen**.

![Snake Run gameplay: the title menu, the pause menu, then all four worlds through to the win screen](docs/screenshots/gameplay.gif)

<sub>A full playthrough at 2× speed: title menu, the pause menu, then the jungle, mountain, ocean and desert worlds, ending on the win screen.</sub>

> 💡 **The finished game is on the [`snake-`](https://github.com/alia720/Rpi4-Game/tree/snake-) branch**, the final version submitted for the course. `main` still holds the earlier start-screen and controller code.

---

## Screenshots

| Jungle | Mountain |
| :---: | :---: |
| ![Jungle world](docs/screenshots/map-jungle.png) | ![Mountain world](docs/screenshots/map-mountain.png) |
| Monkeys roam the maze. Trees cost a heart. Climb the rope to escape. | Eagles patrol the cliffs. Avoid the rocks and dive into the water exit. |
| **Ocean** | **Desert** |
| ![Ocean world](docs/screenshots/map-ocean.png) | ![Desert world](docs/screenshots/map-desert.png) |
| Sharks and coral. Swim to the beach to move on. | Tumbleweeds and cacti stand between you and home. |

| Title screen | Pause menu | Win | Lose |
| :---: | :---: | :---: | :---: |
| ![Title screen](docs/screenshots/start-screen.png) | ![Pause menu](docs/screenshots/pause-menu.png) | ![Win screen](docs/screenshots/win-screen.png) | ![Lose screen](docs/screenshots/lose-screen.png) |

> **How these were captured:** the game draws straight to the Pi's framebuffer, so to record it we compiled the game's own `main.c` and `framebuffer.c` for a PC. Small stand-ins replace the Pi's framebuffer, system timer and SNES controller, and a scripted player presses the buttons. Everything on screen is drawn by the game's own code. The speed is only approximate, because the real Pi's frame rate depends on the hardware.

---

## How to play

| Button | In menus | In game |
| --- | --- | --- |
| **D-pad Up / Down** | Move the highlight | Move the snake one cell |
| **D-pad Left / Right** | | Move the snake one cell |
| **A** | Choose the highlighted button | |
| **Start** | | Pause, and resume from the pause menu |

- The snake moves **one cell per tap** of the D-pad.
- You start with **4 hearts**. Hitting a wall, an animal or a hazard costs a heart and sends you back to the start of the world.
- Each world has an **exit** in the bottom-right corner. Reach it to move on: Jungle → Mountain → Ocean → Desert → home.
- After 30 seconds, pickups appear:
  - 🍎 **Apple:** +1 heart
  - 🪱 **Worm:** +50 bonus score
  - ⏰ **Clock:** +2 minutes
- You lose if you run out of hearts or the **5-minute** timer runs out.
- Press **Start** at any time to open the pause menu.

## Features

- **Bare metal:** boots directly into our own `kernel8.img`, with no Linux and no standard library.
- **Framebuffer graphics:** asks the GPU for a 1024 × 768, 32-bit framebuffer through the VideoCore mailbox, then draws pixels, rectangles, sprites and full-screen images.
- **SNES controller driver:** reads all 16 button bits from the controller by bit-banging the latch, clock and data lines over GPIO, timed with the Pi's system timer.
- **Four hand-built worlds:** each has its own colours, wall layout, moving enemies, hazards and exit.
- **Game systems:** hearts, pickups, a countdown timer and a pause menu.
- **UART debug output:** sends game events to a serial console at 115200 baud (8N1) on GPIO 14 and 15.
- **Custom art:** title, menu, button, sprite and end screens, exported from GIMP as C source.

---

## Repository layout

This is the layout of `main`. The [`snake-`](https://github.com/alia720/Rpi4-Game/tree/snake-) branch adds the full game loop to `main.c`, a reusable `snes_driver.c/.h`, and the art for every world, menu and end screen.

```
Rpi4-Game/
├── boilerplate+video/        # The game: framebuffer graphics
│   ├── source/
│   │   ├── main.c            # Entry point (on main: title screen and grid only)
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

Build the game (check out the finished version first with `git checkout snake-`):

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
