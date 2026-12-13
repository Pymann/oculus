#define MACRO_AS_WORD(object) (*(unsigned int *)&(object))

unsigned int macro_level_bits(float level)
{
    return MACRO_AS_WORD(level);
}
