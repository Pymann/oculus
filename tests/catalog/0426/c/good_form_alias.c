typedef unsigned int alias_word;

alias_word alias_copy(unsigned int value)
{
    return *(alias_word *)&value;
}
