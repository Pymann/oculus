int volatile_probe(int input)
{
    volatile int marker = input;   // kept for the debugger
    return input + 1;
}
