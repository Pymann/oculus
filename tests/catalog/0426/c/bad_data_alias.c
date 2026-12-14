float alias_from_bits(unsigned int word)
{
    float *view = (float *)&word;
    return *view;
}
