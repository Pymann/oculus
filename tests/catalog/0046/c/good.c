static unsigned int count(unsigned int items)
{
    const unsigned int limit = 3U;
    return (items < limit) ? items : limit;
}
