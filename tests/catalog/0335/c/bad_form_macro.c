#define READ_THROUGH(pointer) (*(pointer))

int macro_read_later(int seed)
{
    int *pointer;
    {
        int value = seed - 1;
        pointer = &value;
    }
    return READ_THROUGH(pointer);
}
