#pragma once
#include <Wire.h>

namespace AS5600 {
enum class Status { Ok, BusError, Missing, Weak, Strong };
void begin(int sda, int scl);
Status read(uint16_t &raw);
}

