#define UNCONST_INT(pointer) ((int *)(pointer))

static const int macro_max = 64;

void macro_grow(void)
{
    *UNCONST_INT(&macro_max) = 128;
}
