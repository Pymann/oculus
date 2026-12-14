#include <cstdlib>

struct Entry {
    long key;
    long value;
};

class Pool {
public:
    Entry *take()
    {
        Entry *entry = static_cast<Entry *>(std::malloc(sizeof(long)));
        if (entry != nullptr) {
            ++taken_;
        }
        return entry;
    }

private:
    int taken_ = 0;
};
