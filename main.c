#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"

#define MAX_LINE_LEN 128
#define NUM_PINS 30 // GPIO 0..29 on Pico / Pico 2

// Per-pin state so multiple pins can be tracked independently
typedef struct {
    bool configured;
    bool clock_active;
    bool state;
    absolute_time_t next_toggle;
} pin_info_t;

static pin_info_t pins[NUM_PINS] = {0};

void print_help(void) {
    printf("\n --- Pico GPIO Signal Tracer Terminal ---\n");
    printf(" Commands (supports one or more pins, e.g. 's 2 3 4'):\n");
    printf("   set   <pins> (or 's') - Set GPIO pin(s) HIGH (1)\n");
    printf("   reset <pins> (or 'r') - Set GPIO pin(s) LOW (0)\n");
    printf("   clock <pins> (or 'c') - Start 0.5s toggle clock on GPIO pin(s)\n");
    printf("   read  <pins> (or 'g') - Read and display GPIO pin level(s)\n");
    printf("   stop [pins]  (or 'o') - Stop clock(s) (all if no pin given)\n");
    printf("   clear        (or 'z') - Stop clocks, drive LOW, set all pins to INPUT\n");
    printf("   info         (or 'i') - Show active clocks and configured pins\n");
    printf("   help                  - Show this menu\n");
    printf(" ------------------------------------------------------------\n> ");
}

static void print_info(void) {
    bool any = false;
    printf("\n --- Active GPIO Status ---\n");
    for (int p = 0; p < NUM_PINS; p++) {
        if (pins[p].configured) {
            any = true;
            if (!gpio_get_dir((uint)p)) {
                printf("   GPIO %-2d : INPUT (level %s)\n", p, gpio_get((uint)p) ? "HIGH (1)" : "LOW (0)");
            } else if (pins[p].clock_active) {
                printf("   GPIO %-2d : CLOCK (0.5s, currently %s)\n", p, pins[p].state ? "HIGH" : "LOW");
            } else {
                printf("   GPIO %-2d : %s\n", p, gpio_get((uint)p) ? "HIGH (1)" : "LOW (0)");
            }
        }
    }
    if (!any) {
        printf("   No pins configured yet.\n");
    }
    printf(" --------------------------\n> ");
}

static void stop_clock_on_pin(int pin) {
    if (pin >= 0 && pin < NUM_PINS && pins[pin].clock_active) {
        pins[pin].clock_active = false;
        pins[pin].state = false;
        gpio_put((uint)pin, 0);
    }
}

static void configure_output_pin(int pin) {
    if (!pins[pin].configured) {
        gpio_init((uint)pin);
        pins[pin].configured = true;
    }
    gpio_set_dir((uint)pin, GPIO_OUT);
}

static void ensure_input_readable(int pin) {
    if (!pins[pin].configured) {
        gpio_init((uint)pin);
        gpio_set_dir((uint)pin, GPIO_IN);
        pins[pin].configured = true;
    }
    gpio_set_input_enabled((uint)pin, true);
}

static void clear_all_pins(void) {
    for (int p = 0; p < NUM_PINS; p++) {
        pins[p].clock_active = false;
        pins[p].state = false;
        pins[p].configured = false;
        gpio_init((uint)p);
        gpio_put((uint)p, 0);
        gpio_set_dir((uint)p, GPIO_IN);
        gpio_disable_pulls((uint)p);
    }
    printf(" All clocks stopped, outputs set LOW (0), and all GPIOs set to INPUT.\n> ");
}

void process_command(char *cmd) {
    // Skip leading whitespace
    while (*cmd && isspace((unsigned char)*cmd)) {
        cmd++;
    }
    if (*cmd == '\0') return;

    // Extract first token (command)
    char action[16];
    int idx = 0;
    while (*cmd && !isspace((unsigned char)*cmd) && idx < (int)sizeof(action) - 1) {
        action[idx++] = *cmd++;
    }
    action[idx] = '\0';

    // Map single-letter aliases
    if (strcasecmp(action, "s") == 0) {
        strcpy(action, "set");
    } else if (strcasecmp(action, "r") == 0) {
        strcpy(action, "reset");
    } else if (strcasecmp(action, "c") == 0) {
        strcpy(action, "clock");
    } else if (strcasecmp(action, "g") == 0) {
        strcpy(action, "read");
    } else if (strcasecmp(action, "o") == 0) {
        strcpy(action, "stop");
    } else if (strcasecmp(action, "i") == 0) {
        strcpy(action, "info");
    } else if (strcasecmp(action, "z") == 0) {
        strcpy(action, "clear");
    }

    if (strcasecmp(action, "help") == 0) {
        print_help();
        return;
    }

    if (strcasecmp(action, "info") == 0) {
        print_info();
        return;
    }

    if (strcasecmp(action, "clear") == 0) {
        clear_all_pins();
        return;
    }

    // Handle 'stop' with optional pin list (no pins = stop all clocks)
    if (strcasecmp(action, "stop") == 0) {
        while (*cmd && isspace((unsigned char)*cmd)) cmd++;

        if (*cmd == '\0') {
            int stopped = 0;
            for (int p = 0; p < NUM_PINS; p++) {
                if (pins[p].clock_active) {
                    stop_clock_on_pin(p);
                    stopped++;
                }
            }
            if (stopped > 0) {
                printf(" Stopped clock on %d pin(s).\n> ", stopped);
            } else {
                printf(" No active clocks running.\n> ");
            }
            return;
        }

        // Stop specific pin(s)
        while (*cmd) {
            while (*cmd && isspace((unsigned char)*cmd)) cmd++;
            if (*cmd == '\0') break;

            char *endptr;
            long pin = strtol(cmd, &endptr, 10);
            if (endptr == cmd || (*endptr != '\0' && !isspace((unsigned char)*endptr)) || pin < 0 || pin >= NUM_PINS) {
                printf(" Error: Invalid GPIO pin '%s' (0-29 valid).\n", cmd);
                print_help();
                return;
            }
            stop_clock_on_pin((int)pin);
            printf(" Stopped clock on GPIO %ld.\n", pin);
            cmd = endptr;
        }
        printf("> ");
        return;
    }

    // Validate command type
    bool is_set   = (strcasecmp(action, "set") == 0);
    bool is_reset = (strcasecmp(action, "reset") == 0);
    bool is_clock = (strcasecmp(action, "clock") == 0);
    bool is_read  = (strcasecmp(action, "read") == 0);

    if (!is_set && !is_reset && !is_clock && !is_read) {
        printf(" Unknown command: '%s'\n", action);
        print_help();
        return;
    }

    // Require at least one valid pin number
    while (*cmd && isspace((unsigned char)*cmd)) cmd++;
    if (*cmd == '\0') {
        printf(" Error: Missing GPIO pin(s) (0-29 valid on Pico/Pico 2).\n");
        print_help();
        return;
    }

    // Iterate through all pin numbers on the line
    while (*cmd) {
        while (*cmd && isspace((unsigned char)*cmd)) cmd++;
        if (*cmd == '\0') break;

        char *endptr;
        long pin = strtol(cmd, &endptr, 10);
        if (endptr == cmd || (*endptr != '\0' && !isspace((unsigned char)*endptr)) || pin < 0 || pin >= NUM_PINS) {
            printf(" Error: Invalid GPIO pin (0-29 valid on Pico/Pico 2).\n");
            print_help();
            return;
        }

        int p = (int)pin;

        if (is_read) {
            ensure_input_readable(p);
            int val = gpio_get((uint)p) ? 1 : 0;
            const char *dir = gpio_get_dir((uint)p) ? "OUT" : "IN";
            printf(" GPIO %d (%s) = %d (%s)\n", p, dir, val, val ? "HIGH" : "LOW");
        } else {
            configure_output_pin(p);

            if (is_set) {
                stop_clock_on_pin(p);
                pins[p].state = true;
                gpio_put((uint)p, 1);
                printf(" GPIO %d set HIGH (1).\n", p);
            } else if (is_reset) {
                stop_clock_on_pin(p);
                pins[p].state = false;
                gpio_put((uint)p, 0);
                printf(" GPIO %d set LOW (0).\n", p);
            } else if (is_clock) {
                pins[p].clock_active = true;
                pins[p].state = false;
                gpio_put((uint)p, 0);
                pins[p].next_toggle = delayed_by_ms(get_absolute_time(), 500);
                printf(" Started 0.5s clock pulse on GPIO %d.\n", p);
            }
        }

        cmd = endptr;
    }
    printf("> ");
}

int main() {
    stdio_init_all();

    // Wait briefly for USB connection to establish
    sleep_ms(2000);
    print_help();

    char line_buf[MAX_LINE_LEN];
    int line_pos = 0;

    while (true) {
        // 1. Non-blocking check for serial input from USB terminal
        int c = getchar_timeout_us(1000); // 1ms timeout
        if (c != PICO_ERROR_TIMEOUT) {
            if (c == '\r' || c == '\n') {
                line_buf[line_pos] = '\0';
                if (line_pos > 0) {
                    process_command(line_buf);
                    line_pos = 0;
                } else {
                    printf("> ");
                }
            } else if (c == '\b' || c == 127) { // Backspace handling
                if (line_pos > 0) {
                    line_pos--;
                    printf("\b \b");
                }
            } else if (line_pos < MAX_LINE_LEN - 1) {
                line_buf[line_pos++] = (char)c;
                putchar(c); // Echo character back
            }
        }

        // 2. Update all active pin clocks without blocking terminal input
        absolute_time_t now = get_absolute_time();
        for (int p = 0; p < NUM_PINS; p++) {
            if (pins[p].clock_active && time_reached(pins[p].next_toggle)) {
                pins[p].state = !pins[p].state;
                gpio_put((uint)p, pins[p].state);
                pins[p].next_toggle = delayed_by_ms(now, 500);
            }
        }
    }

    return 0;
}
