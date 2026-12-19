#include "display.h"
#include <Adafruit_ST7789.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include "BoardPins.h"

namespace Display {
static Adafruit_ST7789 lcd(&SPI, Pins::LcdCs, Pins::LcdDc, Pins::LcdReset);
static GFXcanvas16 page(240, 135);
constexpr uint16_t bg = 0x0862, white = 0xF7DF, mint = 0x47B9, blue = 0x345F;
constexpr uint16_t muted = 0x8D16, line = 0x19A7, amber = 0xFD89;
constexpr int cx = 66, cy = 67;

void begin() {
    pinMode(Pins::LcdBacklight, OUTPUT);
    digitalWrite(Pins::LcdBacklight, !Pins::BacklightOn);
    SPI.begin(Pins::LcdSck, -1, Pins::LcdMosi, Pins::LcdCs);
    lcd.init(135, 240, SPI_MODE0);
    lcd.setSPISpeed(20000000);
    lcd.setRotation(3);
    lcd.fillScreen(bg);
    digitalWrite(Pins::LcdBacklight, Pins::BacklightOn);
    if (!page.getBuffer()) lcd.print("Display buffer error");
}

static int row = 135;
bool busy() { return row < 135; }

void flushStrip() {
    if (!busy()) return;
    constexpr int rows = 9;
    lcd.drawRGBBitmap(0, row, page.getBuffer() + row * 240, 240, rows);
    row += rows;
}

static uint16_t blend(uint16_t a, uint16_t b, int t) {
    const int rb = ((a & 0xf81f) * (32-t) + (b & 0xf81f) * t) >> 5;
    const int g = ((a & 0x07e0) * (32-t) + (b & 0x07e0) * t) >> 5;
    return (rb & 0xf81f) | (g & 0x07e0);
}

static void pixel(int x, int y, uint16_t color, int opacity) {
    if (opacity <= 0 || unsigned(x) >= 240 || unsigned(y) >= 135) return;
    auto &p = page.getBuffer()[y * 240 + x];
    p = opacity >= 32 ? color : blend(p, color, opacity);
}

// Rounded strokes with one pixel of edge smoothing.
static void stroke(float x, float y, float u, float v, float r, uint16_t color) {
    float dx = u-x, dy = v-y;
    float inv = 1.f / (dx*dx + dy*dy + 0.0001f);
    int right = int(fmaxf(x,u)+r+1), bottom = int(fmaxf(y,v)+r+1);
    for (int j = int(fminf(y,v)-r-1); j <= bottom; ++j)
        for (int i = int(fminf(x,u)-r-1); i <= right; ++i) {
            float t = fminf(1.f, fmaxf(0.f, ((i-x)*dx+(j-y)*dy)*inv));
            float a = i-x-t*dx, b = j-y-t*dy;
            pixel(i,j,color,int((r+0.5f-sqrtf(a*a+b*b))*32));
        }
}

static void dot(float x, float y, float radius, uint16_t color) {
    stroke(x,y,x,y,radius,color);
}

// Downsample the same GFX font at different scales, keeping tabular digits.
static int textWidth(const char *s, int scale, int spacing = 0) {
    int w = 0;
    while (*s) w += (FreeSansBold24pt7bGlyphs[*s++ - 32].xAdvance * scale + 50)/100 + spacing;
    return w - spacing;
}

static void text(int x, int baseline, const char *s, int scale, uint16_t color, int spacing = 0) {
    while (*s) {
        const auto &g = FreeSansBold24pt7bGlyphs[*s++ - 32];
        const auto *data = FreeSansBold24pt7bBitmaps + g.bitmapOffset;
        int w = (g.width*scale+99)/100, h = (g.height*scale+99)/100;
        int left = x + (g.xOffset*scale+50)/100;
        int top = baseline + (g.yOffset*scale-50)/100;
        for (int j=0; j<h; ++j) for (int i=0; i<w; ++i) {
            int hits = 0;
            for (int sy=0; sy<3; ++sy) {
                int py = (j*100+16+sy*33)/scale;
                for (int sx=0; sx<3; ++sx) {
                    int px = (i*100+16+sx*33)/scale;
                    int bit = py*g.width + px;
                    if (px < g.width && py < g.height && (data[bit/8] & (128 >> (bit%8)))) ++hits;
                }
            }
            pixel(left+i,top+j,color,(hits*32+4)/9);
        }
        x += (g.xAdvance*scale+50)/100 + spacing;
    }
}

static void dial(const Motion &m) {
    constexpr float tau = 6.28318531f;
    const float turns = m.raw/4096.f;
    for (int i=0; i<72; ++i) {
        float f = i/72.f, dx = sinf(tau*f), dy = -cosf(tau*f);
        bool major = i%6 == 0;
        int inner = major ? 49 : 54;
        uint16_t color = f < turns ? blend(blue,mint,int(f*32)) : (major ? 0x536F : 0x21E8);
        stroke(cx+dx*inner,cy+dy*inner,cx+dx*59,cy+dy*59,major ? 1.3f : 0.85f,color);
    }
    float x = cx + 56*sinf(tau*turns), y = cy - 56*cosf(tau*turns);
    dot(x,y,6,bg);
    dot(x,y,4.6f,mint);
    dot(x,y,2.2f,white);
    text(cx-textWidth("ANGLE",23,2)/2,44,"ANGLE",23,muted,2);
    int value = (m.raw * 36000 + 2048)/4096;
    char whole[5], frac[5];
    snprintf(whole,sizeof whole,"%d",value/100);
    snprintf(frac,sizeof frac,".%02d",value%100);
    int w = textWidth(whole,67), d = textWidth(frac,42);
    int start = cx-(w+d+8)/2;
    text(start,78,whole,67,white);
    text(start+w,78,frac,42,white);
    dot(start+w+d+3,57,3.2f,mint);
    dot(start+w+d+3,57,1.6f,bg);
    const char *dir = m.rpm == 0 ? "STOP" : m.rpm > 0 ? "FWD" : "REV";
    uint16_t color = m.rpm == 0 ? muted : mint;
    text(cx-textWidth(dir,25,1)/2,98,dir,25,color,1);
    if (m.rpm != 0) {
        int sign = m.rpm > 0 ? 1 : -1;
        for (int i : {22,27}) {
            stroke(cx+sign*i,90,cx+sign*(i+3),93,0.9f,mint);
            stroke(cx+sign*i,96,cx+sign*(i+3),93,0.9f,mint);
        }
    }
}

static void metric(int y, const char *name, const char *value) {
    text(142,y,name,24,muted,2);
    int scale = 51;
    while (scale > 20 && textWidth(value,scale) > 86) --scale;
    text(141,y+24,value,scale,white);
}

void render(AS5600::Status status, const Motion &m) {
    if (!page.getBuffer()) return;
    page.fillScreen(bg);
    if (status == AS5600::Status::Ok) {
        dial(m);
        dot(149,17,7,mint);
        dot(149,17,5,bg);
        dot(154,12,3.5f,bg);
        dot(154,12,2.5f,white);
        text(163,22,"ORBIT",30,mint,2);
        char buf[24];
        snprintf(buf,sizeof buf,"%.1f",fabs(m.rpm));
        metric(47,"RPM",buf);
        page.fillRect(142,82,85,1,line);
        snprintf(buf,sizeof buf,"%+.2f",m.counts/4096.0);
        metric(99,"TURNS",buf);
    } else {
        const char *title = "NO MAGNET", *hint = "Center the magnet";
        switch (status) {
            case AS5600::Status::BusError: title="I2C ERROR"; hint="Check SDA 7 / SCL 8 / power"; break;
            case AS5600::Status::Weak: title="MAGNET WEAK"; hint="Move magnet closer"; break;
            case AS5600::Status::Strong: title="MAGNET STRONG"; hint="Increase magnet gap"; break;
            default: break;
        }
        dot(18,23,4,amber);
        text(31,28,"AS5600",28,muted,2);
        text(13,71,title,50,white);
        text(14,101,hint,30,amber);
    }
    row = 0;
}
}

