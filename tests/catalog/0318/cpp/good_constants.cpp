#define BUFFER_SIZE 64
#define MASK ((unsigned int)0xffU)
#define GREETING "for (;;)"
#define HAS_FEATURE
#define WIDTH(x) ((x) * 2)

unsigned int masked(unsigned int value)
{
    return (value & MASK) + BUFFER_SIZE + sizeof(GREETING) + WIDTH(1);
}
