#pragma once
#include <AS5600.h>
#include "motion.h"

namespace Display {
void begin();
bool busy();
void flushStrip();
void render(AS5600::Status status, const Motion &motion);
}

