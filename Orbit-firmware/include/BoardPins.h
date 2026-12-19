#pragma once

namespace Pins {
constexpr int LcdSck = 9;
constexpr int LcdMosi = 10;
constexpr int LcdReset = 11;
constexpr int LcdDc = 12;
constexpr int LcdCs = 13;
constexpr int LcdBacklight = 14;
constexpr int BacklightOn = 1;  // Set to 0 for active-low BLK.

// AS5600 hardware I2C
constexpr int EncoderSda = 7;
constexpr int EncoderScl = 8;
}
