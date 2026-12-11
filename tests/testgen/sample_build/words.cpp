// Sample for testgen (tests/testgen/run_testgen.sh): parameters by reference
// to text.  A vector of strings is filled from the words of a text, a
// reference to an array of char and a reference to a char pointer from a text.
#include <string>
#include <vector>

int count_long(const std::vector<std::string> &words, int min)
{
    int found = 0;
    for (const auto &word : words) {
        if ((int)word.size() >= min) {
            found++;
        }
    }
    return found;
}

int tag_score(const char (&tag)[8])
{
    return tag[0] == 'a' ? 1 : 0;
}

template <unsigned Size> int literal_size(const char (&text)[Size])
{
    return text[0] == 'a' ? (int)Size : -1;
}

int use_literal()
{
    return literal_size("abc");
}

int first_char(const char *&cursor)
{
    return cursor != nullptr ? cursor[0] : -1;
}
