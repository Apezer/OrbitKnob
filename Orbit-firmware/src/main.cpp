#include <Arduino.h>
#include "display.h"
#include "BoardPins.h"

static Motion motion;
static AS5600::Status status = AS5600::Status::BusError;

void setup() {
    Display::begin();
    AS5600::begin(Pins::EncoderSda, Pins::EncoderScl);
}

void loop() {
    static uint32_t nextSample = 0, nextFrame = 0;
    const uint32_t now = millis();
    if (int32_t(now - nextSample) >= 0) {
        uint16_t raw;
        status = AS5600::read(raw);
        if (status == AS5600::Status::Ok) motion.update(raw, now);
        else motion.reset();
        nextSample = now + (motion.valid ? 5 : 100);
    }
    if (!Display::busy() && int32_t(now - nextFrame) >= 0) {
        Display::render(status, motion);
        nextFrame = now + 50;
    }
    Display::flushStrip();
    delay(1);
}

