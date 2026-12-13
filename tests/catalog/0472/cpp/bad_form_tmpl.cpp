template <typename Char>
void tmpl_set_first(Char *text, Char value)
{
    text[0] = value;
}

void tmpl_patch()
{
    tmpl_set_first(const_cast<char *>("hello"), 'J');
}
