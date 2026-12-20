#include "chutil.h"
#include <stdio.h>

#define MILLIS_TEST 0
#define DEBUG_TEST_1 0
#define DEBUG_TEST_2 0
#define DEBUG_TEST_3 0
#define UART0_TEST 0
#define UART1_TX_TEST 0
#define UART1_RX_TEST 0
#define UART1_ECHO_TEST 0
#define UART1_ECHO2_TEST 0
#define PERFORMANCE_TEST 1

extern uint16_t timing[16];
extern uint8_t timing_i;

int main() {
    SystemInit();
    chutil_hpre_init();
    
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

#if UART0_TEST

    // Assumes TX connected to RX
    chutil_uart_init(CHUTIL_UART0, 9600, CHUTIL_UART0_RX0, CHUTIL_UART0_TX0);

    // uint8_t uart_write[] = "Some long data that overflows";
    uint8_t uart_write[] = "abcdefghijklmno";
    uint8_t uart_tx_i = strlen((char*) uart_write);

    printf("Sending \"%s\"...\n      > \"", uart_write);

    uint8_t uart_rx_i = 0;
    bool uart_rx_success = true;
    
    uint8_t sent = 0;
    while (true) {
        uint8_t unsent = chutil_uart_write(CHUTIL_UART0, uart_write + sent, uart_tx_i - sent);

        uint8_t diff = sent;
        sent = uart_tx_i - unsent;
        diff = sent - diff;

        if (unsent == 0) break;

        // Attempt to read from RX buffer
        uint8_t ch;
        while (chutil_uart_read(CHUTIL_UART0, &ch)) {
            // printf("(%c)", ch);

            // Character doesn't match...
            if (ch != uart_write[uart_rx_i]) {
                uart_rx_success = false;
            }

            uart_rx_i++;
        }
    }

    while (uart_rx_i < uart_tx_i) {

        uint8_t ch;
        if (chutil_uart_read(CHUTIL_UART0, &ch)) {
            printf("%c", ch);

            // Character doesn't match...
            if (ch != uart_write[uart_rx_i]) {
                uart_rx_success = false;
            }

            uart_rx_i++;
        }
    }

    printf("\"\n");

    if (uart_rx_success) {
        printf("UART echo success!\n");
    }
    else printf("Character(s) mismatch!\n");

#endif

#if UART1_TX_TEST

    // Assumes TX connected to RX
    chutil_uart_init(CHUTIL_UART1, 115200, PC2, PC1);
    
    for (uint16_t i = 0; i < 256; i++) {
        uint8_t write = i;
        chutil_uart_write(CHUTIL_UART1, &write, 1);

        printf("Sending %d\n", i);

        uint32_t start = millis();
        while (millis() < start + 200);
    }

#endif

#if UART1_RX_TEST

    chutil_uart_init(CHUTIL_UART1, 9600, PC2, PC1);

    while (1) {
        uint8_t ch;
        if (chutil_uart_read(CHUTIL_UART1, &ch)) {
            // printf("RX: %02x\n", ch);
            printf("%c", ch);
        }
    }

#endif

#if UART1_ECHO_TEST

    // Assumes some other device has TX->URX, RX->UTX
    chutil_uart_init(CHUTIL_UART1, 115200, PC2, PC1);

    while (1) {
        uint8_t ch;
        if (chutil_uart_read(CHUTIL_UART1, &ch)) {
            printf("%02x, ", ch);

            chutil_uart_write(CHUTIL_UART1, &ch, 1);
        }
    }

#endif

#if UART1_ECHO2_TEST

    // Assumes the following config:
    // TX -> URX1
    // UTX1 -> URX2
    // UTX -> RX
    chutil_uart_init(CHUTIL_UART1, 115200, PC2, PC1);
    chutil_uart_init(CHUTIL_UART2, 115200, PC4, PC3);

    while (1) {
        uint8_t ch;
        if (chutil_uart_read(CHUTIL_UART1, &ch)) {
            printf("(1)%02x, ", ch);

            chutil_uart_write(CHUTIL_UART1, &ch, 1);
        }

        if (chutil_uart_read(CHUTIL_UART2, &ch)) {
            printf("(2)%02x, ", ch);

            chutil_uart_write(CHUTIL_UART2, &ch, 1);
        }
    }

#endif

#if PERFORMANCE_TEST
    const int performance_loops = 1000;
    int itts = 0;

    volatile unsigned long start = millis();
    volatile unsigned long last = 1000;

    while (1) {
        volatile int sum = 0;

        for (int i = 0; i < performance_loops; i++) {
            sum++; // Don't optimize me away!
        }

        itts++;

        // Print at 1 Hz
        volatile unsigned long now = millis();
        if (now >= last) {
            last = now + 1000;

            float rate = performance_loops * (((float) (itts)) / (now - start)) * 1000.0; // # loops/s in Hz

            // Move to human readable format
            char prefix = ' ';
            if (rate > 1000000) {
                prefix = 'M';
                rate /= 1000000;
            }
            else if (rate > 1000) {
                prefix = 'k';
                rate /= 1000;
            }
            else if (rate < 0.001) {
                prefix = 'm';
                rate /= 1000;
            }
            else if (rate < 0.000001) {
                prefix = 'u';
                rate /= 1000000;
            }

            int rate_int = rate;
            int rate_frac = ((rate - rate_int) * 1000.0);

            printf("[%ld] %d.%03d %cHz\n", millis(), rate_int, rate_frac, prefix);
        }
    }

#endif

    while (1);

    return 0;
}