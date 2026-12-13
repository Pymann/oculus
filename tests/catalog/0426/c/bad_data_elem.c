static unsigned int elem_words[4];

float elem_word_as_float(void)
{
    return *(float *)&elem_words[2];
}
