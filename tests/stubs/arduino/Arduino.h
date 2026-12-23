// Hand-written excerpt of the Arduino interface, only to compile the examples without the Arduino tools.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define MSBFIRST 1
#define A0 14
#define PI 3.1415926535897932384626433832795
#define round(x) ((x) >= 0 ? (long)((x) + 0.5) : (long)((x)-0.5))
#define constrain(amt, low, high) ((amt) < (low) ? (low) : ((amt) > (high) ? (high) : (amt)))
#define bit(b) (1UL << (b))
void pinMode(int, int); void digitalWrite(int, int); int digitalRead(int); int analogRead(int);
unsigned long micros(); unsigned long millis(); void delay(unsigned long);
struct SerialT { void begin(unsigned long); void println(const char*); int available(); int read(); };
extern SerialT Serial;
void setup(); void loop();
