using Handler = void (*)(int);

void dispatch_doubled(Handler handler, int value)
{
    int doubled = value * 2;
    handler(doubled);
}
