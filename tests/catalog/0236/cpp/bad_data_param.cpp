void clamp_level(int level)
{
    if (level > 100) {
        level = 100;
    }
    if (level < 0) {
        level = 0;
    }
}
