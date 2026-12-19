#include "AS5600.h"


namespace AS5600 {
constexpr uint8_t address = 0x36;
static bool ready = false;

static int dataPin, clockPin;
void begin(int sda, int scl) {
    dataPin = sda;
    clockPin = scl;
    ready = Wire.begin(sda, scl, 400000);
    Wire.setTimeOut(10);
}

Status read(uint16_t &raw) {
    if (!ready) begin(dataPin, clockPin);
    if (!ready) return Status::BusError;
    // STATUS (0x0B), RAW ANGLE high and low (0x0C, 0x0D).
    Wire.beginTransmission(address);
    Wire.write(0x0B);
    if (Wire.endTransmission(false) != 0 ||
        Wire.requestFrom(address, size_t(3), true) != 3)
        return Status::BusError;
    const uint8_t flags = Wire.read();
    const uint8_t high = Wire.read();
    const uint8_t low = Wire.read();
    if (flags & 0x08) return Status::Strong;
    if (flags & 0x10) return Status::Weak;
    if (!(flags & 0x20)) return Status::Missing;
    raw = ((high & 0x0F) << 8) | low;
    return Status::Ok;
}
}

