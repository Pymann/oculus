template <typename Value>
Value tmpl_reread(Value value)
{
    return *reinterpret_cast<const volatile Value *>(&value);
}

unsigned int tmpl_reread_word(unsigned int word)
{
    return tmpl_reread(word);
}
