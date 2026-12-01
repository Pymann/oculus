// expect-compile-error
void send(int *data);

void run(void)
{
    unsigned int value = 3;
    send(&value);   /* pointer to a type of other signedness: a constraint violation */
}
