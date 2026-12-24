#ifndef TTF_FONTS_H
#define TTF_FONTS_H

#include <Arduino.h>

// All available TTF fonts
enum TTF_Font {
    NONE,
    ROBOTO_REGULAR
};

struct TTF_FontMetric {
    TTF_Font font;
    float scale;
};

// Set scaling factor for each font if necessary
const TTF_FontMetric ttfFontMetrics[] = {{ROBOTO_REGULAR, 1.37}};

// These symbols are generated from the files specified in platformio.ini under 'board_build.embed_files'
// See https://docs.platformio.org/en/latest/platforms/espressif32.html#embedding-binary-data for more info

extern const byte robotoRegular_start[] asm("_binary_fonts_RobotoRegular_ttf_start");
extern const byte robotoRegular_end[] asm("_binary_fonts_RobotoRegular_ttf_end");

#endif
