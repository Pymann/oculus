typedef struct {
    unsigned char raw[16];
} block_t;

unsigned long block_size(void)
{
    return (unsigned long)sizeof(block_t);
}
