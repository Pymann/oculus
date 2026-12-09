// Range fixes of `oculus --fix` (tests/run_tests.sh): OC-0254 named casts and
// OC-0103 explicit comparisons, with the replacement the frontend chose.
#include <cstddef>
struct Base { virtual ~Base() {} };
struct Derived : Base {};
int convert(const char *text, double ratio, void *raw, Base *base, long wide)
{
    int whole = (int)ratio;
    unsigned char low = (unsigned char)(wide & 255);
    char *bytes = (char *)raw;
    char *mutable_text = (char *)text;
    long address = (long)raw;
    Derived *derived = (Derived *)base;
    int *ints = (int *)bytes;
    (void)ratio;
    int again = int(ratio * 2.0);
    const char *view = (const char *)bytes;
    void *opaque = (void *)text;  // drops const and converts: left alone
    return whole + low + mutable_text[0] + static_cast<int>(address) + (derived != nullptr) + ints[0] + again + view[0] + (opaque != nullptr);
}
int conditions(int *ptr, unsigned count, char letter, int number)
{
    int out = 0;
    if (ptr) { out = 1; }
    while (count--) { out++; }
    if (!letter) { out = 2; }
    if (number & 4) { out = 3; }
    if (!ptr && number) { out = 4; }
    bool flag = !number;
    return out + flag;
}
