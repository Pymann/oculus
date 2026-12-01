// expect-compile-error
void send(int *data);

void run(void)
{
    long value = 3;
    send(&value);   /* incompatible pointer type: a constraint violation */
}
