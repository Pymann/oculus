#include <cstdio>

using octet = unsigned char;

bool alias_read(std::FILE *stream, octet &out)
{
    octet value = static_cast<octet>(std::getc(stream));
    if (value == EOF) {
        return false;
    }
    out = value;
    return true;
}
