static unsigned char global_rx[64];
static unsigned char global_tx[64];

unsigned long global_spacing(void)
{
    return (unsigned long)(global_tx - global_rx);
}
