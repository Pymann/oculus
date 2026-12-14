using Ticks = long;

long alias_ms(long ticks)
{
    Ticks per_ms = 1000;
    return ticks / per_ms;
}
