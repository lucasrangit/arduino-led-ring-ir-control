#include <Arduino.h>

#define IR_RECEIVE_PIN 2
#include "TinyIRReceiver.hpp"

constexpr uint8_t NEC_CMD_CODE_0 = 0x16;
constexpr uint8_t NEC_CMD_CODE_1 = 0x0C;
constexpr uint8_t NEC_CMD_CODE_2 = 0x18;
constexpr uint8_t NEC_CMD_CODE_3 = 0x5E;
constexpr uint8_t NEC_CMD_CODE_4 = 0x08;
constexpr uint8_t NEC_CMD_CODE_5 = 0x1C;
constexpr uint8_t NEC_CMD_CODE_6 = 0x5A;
constexpr uint8_t NEC_CMD_CODE_7 = 0x42;
constexpr uint8_t NEC_CMD_CODE_8 = 0x52;
constexpr uint8_t NEC_CMD_CODE_9 = 0x4A;

#include "NeoPattern.hpp"

#define NEOPIXEL_PIN 6
#define NUMPIXELS 24
#define PIXEL_INTERVAL_MS 50

void PixelPatternComplete(void);

NeoPattern pixels(NUMPIXELS, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800, PixelPatternComplete);

auto pixel_color1 = pixels.Color(150, 0, 0);
auto pixel_color2 = pixels.Color(0, 150, 0);
auto pixel_pattern = NeoPattern::SCANNER;

unsigned long pixel_off_interval_ms = 100; // how long to wait between patterns
unsigned long pixel_off_time_ms = 0; // when the pattern was last turned on

void PixelPatternComplete(void) {
    pixel_off_time_ms = millis();
    if (pixels.ActivePattern == NeoPattern::COLOR_WIPE) {
        pixels.TotalSteps = random(5, NUMPIXELS);
        pixels.clear();
    } else if (pixels.ActivePattern == NeoPattern::FADE) {
        pixels.Reverse();
    }
}

void setup()
{
    Serial.begin(115200);

    pixels.setBrightness(5);
    pixels.begin();
    pixels.Scanner(pixel_color1, PIXEL_INTERVAL_MS);

    initPCIInterruptForTinyReceiver(); // Enables the interrupt generation on change of IR input signal
}


void loop()
{
    auto current_ms = millis();

    // update pattern after persistence/hold time
    if (current_ms > pixel_off_interval_ms + pixel_off_time_ms && pixels.ActivePattern != NeoPattern::NONE) {
        pixels.Update();
    }
    // change pattern during the off time
    if (pixels.ActivePattern != pixel_pattern || pixels.Color1 != pixel_color1) {
        Serial.println("Changing pattern...");
        switch (pixel_pattern)
        {
        case NeoPattern::SCANNER:
            pixels.Scanner(pixel_color1, PIXEL_INTERVAL_MS);
            break;
        case NeoPattern::FADE:
            pixels.Fade(pixel_color1, pixel_color2, 50, PIXEL_INTERVAL_MS);
            break;
        case NeoPattern::COLOR_WIPE:
            pixels.ColorWipe(pixel_color1, PIXEL_INTERVAL_MS);
            break;
        case NeoPattern::NONE:
        default:
            pixels.ActivePattern = pixel_pattern;
            pixels.Color1 = pixel_color1;
            pixels.Color2 = pixel_color2;
            // clear the current pattern
            pixels.clear();
            pixels.show();
            pixels.Stop();
            break;
        }
    }

    // handle IR remote commands
    if (TinyReceiverDecode()) {
        printTinyReceiverResultMinimal(&Serial);
        switch (TinyIRReceiverData.Command)
        {
        case NEC_CMD_CODE_0:
            pixel_color1 = pixels.Color(0, 0, 0);
            pixel_pattern = NeoPattern::NONE;
            break;
        case NEC_CMD_CODE_1:
            pixel_color1 = pixels.Color(150, 0, 0);
            pixel_pattern = NeoPattern::SCANNER;
            break;
        case NEC_CMD_CODE_2:
            pixel_color1 = pixels.Color(150, 0, 0);
            pixel_color2 = pixels.Color(0, 150, 0);
            pixel_pattern = NeoPattern::FADE;
            break;
        case NEC_CMD_CODE_3:
            pixel_color1 = pixels.Color(150, 0, 0);
            pixel_pattern = NeoPattern::COLOR_WIPE;
            break;
        case NEC_CMD_CODE_4:
            pixel_color1 = pixels.Color(150, 150, 0);
            pixel_pattern = NeoPattern::COLOR_WIPE;
            break;
        case NEC_CMD_CODE_5:
            pixel_color1 = pixels.Color(0, 150, 150);
            pixel_pattern = NeoPattern::COLOR_WIPE;
            break;
        case NEC_CMD_CODE_6:
            pixel_color1 = pixels.Color(150, 0, 150);
            pixel_pattern = NeoPattern::COLOR_WIPE;
            break;
        case NEC_CMD_CODE_7:
            pixel_color1 = pixels.Color(150, 150, 150);
            pixel_pattern = NeoPattern::COLOR_WIPE;
            break;
        case NEC_CMD_CODE_8:
            pixel_color1 = pixels.Color(0, 0, 150);
            pixel_pattern = NeoPattern::COLOR_WIPE;
            break;
        case NEC_CMD_CODE_9:
            break;
        default:
            break;
        }
    }
}
