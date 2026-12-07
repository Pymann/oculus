#include <stdint.h>

float channel(uint32_t rgba, float scale) {
    float red = (rgba >> 24) & 0xFF;
    float green = ((rgba >> 16) & 0xFF) * scale;
    float alpha = (rgba & 0xFF) / 255.0f;
    float high = rgba >> 4;
    float whole = rgba;
    return red + green + alpha + high + whole;
}
