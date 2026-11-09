#include "../chutil.h"
#include <stdio.h>

#define MILLIS_TEST 0
#define DEBUG_TEST_1 0
#define DEBUG_TEST_2 0
#define DEBUG_TEST_3 0
#define UART_TEST 1

int main() {
    SystemInit();
    funGpioInitAll();

    millis_init();

#if MILLIS_TEST

    printf("============\n");
    printf("= millis.h =\n");
    printf("============\n");

    // Ensure `millis` works properly
    uint32_t start = millis();
    printf("Start: %ld\n", start);

    printf("Waiting 1s (1/2) ... ");
    while (millis() < start + 1000); // Busy wait for 1s
    printf("Done: %ld\n", millis());

    printf("Waiting 1s (2/2) ... ");
    while (millis() < start + 2000); // Busy wait for 1s
    printf("Done: %ld\n", millis());

    printf("MILLIS: Success!\n\n");

#endif

#if DEBUG_TEST_1 || DEBUG_TEST_2 || DEBUG_TEST_3

    chutil_debug_init();

    printf("===========\n");
    printf("= debug.h =\n");
    printf("===========\n");

    const char* expected = "0123456789abcdef";
    bool success = true;

#if DEBUG_TEST_1

    printf("Send characters \"%s\"\n", expected);
    printf("> ");

    // Wait for characters to be received
    for (uint8_t i = 0; expected[i]; i++) {
        while (!chutil_debug_available(true)); // Wait for user to type character

        char c = chutil_debug_read();
        printf("%c", c); // Echo character to user

        // Invalid character
        if (c != expected[i]) {
            printf("\nInvalid; Expected '%c', got '%c'", expected[i], c);
            success = false;
            break;
        }
    }

    printf("\n");

#endif

#if DEBUG_TEST_2

    // Try running characters at lower speed
    if (success) {

        printf("Send characters \"%s\" ; (1s delay)\n", expected);
        printf("> ");

        for (uint8_t i = 0; expected[i]; i++) {
            
            uint32_t start = millis();
            while (!chutil_debug_available(true)) {
                while (millis() < start + 1000); // Busy wait for 1s
            }

            char c = chutil_debug_read();
            printf("%c", c); // Echo character to user

            // Invalid character
            if (c != expected[i]) {
                printf("\nInvalid; Expected '%c', got '%c'\n", expected[i], c);
                success = false;
                break;
            }
        }

        printf("\n");
    }

#endif

#if DEBUG_TEST_3

    // Ensure character buffer can cope with overflowing
    if (success) {

        printf("Send any characters as fast as possible\n");
        printf("> ");

        int char_tot = 0;

        while (true) {
            uint32_t start = millis();
            while (millis() < start + 1000); // Busy wait for 1s, letting circular buffer fill up

            if (!chutil_debug_available(true)) {
                if (char_tot == 0) continue; // Try again if no chars received yet
                break; // Finished if no chars after having started
            }

            char print_buf[32]; // Temporary buffer to avoid printing while reading results

            char c;
            uint8_t len = 0;
            while ((c = chutil_debug_read()) && success) {
                print_buf[len++] = c;
                print_buf[len] = 0x00;

                // Too many characters received
                // if (chars[i] > CHUTIL_DEBUG_BUF_SIZE) {
                //     printf("Received more than %d characters\nCircular buffer overflow protection likely failing\n", CHUTIL_DEBUG_BUF_SIZE);
                //     success = false;
                //     break;
                // }
            }

            // Print out the last second of samples
            printf("(%02d) ", len);
            for (uint8_t i = 0; i < len; i++) {
                printf("%c", print_buf[i]);
            }
            printf("\n> ");

            char_tot += len;
        }

        printf("\n");

        // Print out chars stats
        if (success) printf("Characters Received: %d\n", char_tot);
    }

#endif

    if (success) printf("DEBUG: Success!\n\n");
    else printf("DEBUG: Fail...\n\n");

#endif

#if UART_TEST

    chutil_uart_init(CHUTIL_UART0, 115200, CHUTIL_UART0_RX0, CHUTIL_UART0_TX0);

    uint8_t uart_write[] = "Hello, World!\nOVERFLOW because this is\ntoo much data, don't you think!?";
    uint8_t length = strlen((char*) uart_write);
    
    uint8_t sent = 0;
    while (1) {
        uint8_t unsent = chutil_uart_write(CHUTIL_UART0, uart_write + sent, length - sent);

        uint8_t diff = sent;
        sent = length - unsent;
        diff = sent - diff;

        if (sent == length) break;
    }

    while (1) {
        char ch;

        if (chutil_uart_read(CHUTIL_UART0, &ch)) {
            printf("%c", ch); // Echo!
        }
    }

#endif

    while (1);

    return 0;
}