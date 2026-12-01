void send(long *data);

void run(void)
{
    long value = 3;
    send(&value);
}
