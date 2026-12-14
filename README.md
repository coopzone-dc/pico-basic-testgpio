# Pico GPIO Signal Tracer Terminal

A lightweight, portable **Pico SDK** C utility that turns a **Raspberry Pi Pico (RP2040)** or **Raspberry Pi Pico 2 (RP2350)** into an interactive USB serial GPIO signal generator and tracer. 

Designed for hardware debugging and bench testing, it allows you to manually drive logic levels (`HIGH` / `LOW`) or generate continuous 0.5-second square-wave clock pulses across multiple GPIO pins independently from any serial terminal.

---

## Features

* **Cross-Generation Compatibility:** Builds and runs cleanly on both the **Raspberry Pi Pico (RP2040)** and **Raspberry Pi Pico 2 (RP2350)**.
* **USB CDC Serial Interface:** Uses native USB stdio—no external UART adapter required.
* **Non-Blocking Multi-Pin Clocks:** Run simultaneous 0.5-second (1 Hz full cycle) toggle clocks on multiple GPIO pins without freezing the serial console.
* **Independent Pin States:** Setting, resetting, or clocking new pins leaves previously configured pins untouched.
* **Fast CLI Aliases:** Supports full command names as well as single-letter shortcuts (`s`, `r`, `c`, `o`, `i`).

---

## Command Reference

Commands accept one or more space-separated GPIO pin numbers (`0`–`29`). Entering an unrecognized command or invalid pin number automatically displays the help menu.

| Command | Alias | Arguments | Description |
| :--- | :--- | :--- | :--- |
| `set` | `s` | `<pin...>` | Configure pin(s) as output, stop any active clock on them, and drive **HIGH (1)**. |
| `reset` | `r` | `<pin...>` | Configure pin(s) as output, stop any active clock on them, and drive **LOW (0)**. |
| `clock` | `c` | `<pin...>` | Configure pin(s) as output and start a continuous **0.5s toggle clock**. |
| `stop` | `o` | `[pin...]` | Stop active clock(s) and set pin(s) LOW. If no pins are given, stops **all** active clocks. |
| `info` | `i` | *(none)* | Display all configured GPIO pins and their current state (`HIGH`, `LOW`, or `CLOCK`). |
| `help` | — | *(none)* | Print the command reference menu. |

### Example Session

```text
 --- Pico GPIO Signal Tracer Terminal ---
 Commands (supports one or more pins, e.g. 's 2 3 4'):
   set   <pins> (or 's') - Set GPIO pin(s) HIGH (1)
   reset <pins> (or 'r') - Set GPIO pin(s) LOW (0)
   clock <pins> (or 'c') - Start 0.5s toggle clock on GPIO pin(s)
   stop [pins]  (or 'o') - Stop clock(s) (all if no pin given)
   info         (or 'i') - Show active clocks and configured pins
   help                  - Show this menu
 ------------------------------------------------------------
> s 2 4
 GPIO 2 set HIGH (1).
 GPIO 4 set HIGH (1).
> c 3
 Started 0.5s clock pulse on GPIO 3.
> i

 --- Active GPIO Status ---
   GPIO 2  : HIGH (1)
   GPIO 3  : CLOCK (0.5s, currently HIGH)
   GPIO 4  : HIGH (1)
 --------------------------
> o
 Stopped clock on 1 pin(s).
>
```

---

## Building & Flashing

### Prerequisites
* [Raspberry Pi Pico SDK](https://github.com/raspberrypi/pico-sdk) installed and `PICO_SDK_PATH` configured in your environment.
* CMake (`>= 3.13`) and an ARM GCC toolchain (`arm-none-eabi-gcc`).

### Project Structure
```text
├── CMakeLists.txt
├── main.c
├── pico_sdk_import.cmake
└── README.md
```

### Build for Raspberry Pi Pico (RP2040)
```bash
mkdir build && cd build
cmake -DPICO_BOARD=pico ..
make -j4
```

### Build for Raspberry Pi Pico 2 (RP2350)
```bash
mkdir build && cd build
cmake -DPICO_BOARD=pico2 ..
make -j4
```

### Flashing
1. Hold the **BOOTSEL** button on your Pico / Pico 2 while plugging it into USB.
2. Copy the generated `pico_gpio_terminal.uf2` file from the `build/` directory onto the mounted `RPI-RP2` or `RP2350` drive.

---

## Connecting via Serial Terminal

Once flashed, the board enumerates as a USB Virtual COM Port. Connect using any serial monitor (e.g., PuTTY, Minicom, `screen`, or the VS Code Serial Monitor):

```bash
# Example on Linux/macOS
screen /dev/ttyACM0 115200
```
*(Note: Because it uses USB CDC, any baud rate setting in your terminal client will work.)*

---

## Hardware Notes
* **Logic Level:** All GPIO pins operate at **3.3V CMOS** logic levels. Use level shifters when interfacing with 5V external logic.
* **Reserved Pins:** Avoid driving pins wired to onboard peripherals unless intended (for example, `GPIO 25` is the onboard LED on standard Pico/Pico 2 boards—useful for quick visual verification).