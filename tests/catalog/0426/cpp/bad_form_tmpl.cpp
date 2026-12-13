template <typename To, typename From>
To tmpl_pun(From value)
{
    return *reinterpret_cast<To *>(&value);
}

float tmpl_word_to_float(unsigned int word)
{
    return tmpl_pun<float>(word);
}
