// Range fixes of `oculus --fix` (tests/run_tests.sh): OC-0254 named casts and
// OC-0103 explicit comparisons, with the replacement the frontend chose.
#include <cstddef>
struct Base { virtual ~Base() {} };
struct Derived : Base {};
int convert(const char *text, double ratio, void *raw, Base *base, long wide)
{
    int whole = static_cast<int>(ratio);
    unsigned char low = static_cast<unsigned char>(wide & 255);
    char *bytes = static_cast<char *>(raw);
    char *mutable_text = const_cast<char *>(text);
    long address = reinterpret_cast<long>(raw);
    Derived *derived = static_cast<Derived *>(base);
    int *ints = reinterpret_cast<int *>(bytes);
    (void)ratio;
    int again = static_cast<int>(ratio * 2.0);
    const char *view = static_cast<const char *>(bytes);
    void *opaque = (void *)text;  // drops const and converts: left alone
    return whole + low + mutable_text[0] + static_cast<int>(address) + (derived != nullptr) + ints[0] + again + view[0] + (opaque != nullptr);
}
int conditions(int *ptr, unsigned count, char letter, int number)
{
    int out = 0;
    if (ptr != nullptr) { out = 1; }
    while (count-- != 0U) { out++; }
    if (letter == '\0') { out = 2; }
    if ((number & 4) != 0) { out = 3; }
    if (ptr == nullptr && number != 0) { out = 4; }
    bool flag = (number == 0);
    return out + flag;
}
