#ifndef MOCK_ARDUINO_H
#define MOCK_ARDUINO_H

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#ifdef __cplusplus
#include <chrono>
static inline unsigned long millis() {
    static const auto start = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();
    return (unsigned long)std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count();
}
static inline void delay(unsigned long) {}

#define HEX 16
#define DEC 10

class MockSerial {
public:
    void begin(unsigned long) {}
    void print(const char*) {}
    void print(int, int = DEC) {}
    void println(const char* = "") {}
    void println(int, int = DEC) {}
    void printf(const char*, ...) {}
    void write(const uint8_t*, size_t) {}
};

static MockSerial Serial;
#else
/* C compatibility for LVGL / GUI_Events.c */
#include <time.h>
static inline unsigned long millis(void) {
    return (unsigned long)((clock() * 1000UL) / CLOCKS_PER_SEC);
}
static inline void delay(unsigned long ms) { (void)ms; }
#endif

#endif // MOCK_ARDUINO_H
