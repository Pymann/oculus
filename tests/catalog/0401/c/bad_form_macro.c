#define HEADER_WORDS 2

int macro_payload(void)
{
    int header = 0x55;
    const int *payload = &header + HEADER_WORDS;
    return (payload != 0) ? 1 : 0;
}
