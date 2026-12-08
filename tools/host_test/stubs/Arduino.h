// Tiny stand-in for the Arduino core, only so gesture.cpp can be compiled and tested on a PC.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
extern uint32_t g_now_us;
inline uint32_t millis() { return g_now_us / 1000; }
inline uint32_t micros() { return g_now_us; }
struct FakeSerial {
  void print(const char* s) { printf("%s", s); }
  void print(float v) { printf("%g", v); }
  void print(uint32_t v) { printf("%u", v); }
  void println(const char* s) { printf("%s\n", s); }
  void println(float v) { printf("%g\n", v); }
  void println(uint32_t v) { printf("%u\n", v); }
};
extern FakeSerial Serial;
