// OC-0260 and OC-0058: a variable or pointer parameter that code skipped by #if
// modifies is modified in another build of the same source; neither is reported.
// Only `scale`, never modified in any branch, is reported (OC-0260).
struct Box {
    float width;
};

float hit_width(Box *box, float width) {
    float wide = width;
    float scale = 2.0F;
#ifdef TOUCH_BUILD
    if (wide < 30.0F) { wide = 30.0F; }
    box->width = wide;
#endif
    return wide * scale + box->width;
}
