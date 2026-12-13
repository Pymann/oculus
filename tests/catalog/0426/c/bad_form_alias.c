typedef float alias_real;

alias_real alias_from_word(unsigned int word)
{
    return *(alias_real *)&word;
}
