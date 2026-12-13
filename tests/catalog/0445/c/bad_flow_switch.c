unsigned int switch_blocks(unsigned int bytes, int kind)
{
    unsigned int block = 0U;
    switch (kind) {
    case 0:
        block = 512U;
        break;
    case 1:
        block = 4096U;
        break;
    default:
        break;
    }
    return bytes / block;
}
