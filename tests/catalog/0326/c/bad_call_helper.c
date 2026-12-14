static int read_level(int channel)
{
    return channel * 4;
}

int helper_level(int channel)
{
    int level = read_level(channel);
    level = read_level(channel + 1);
    return level;
}
