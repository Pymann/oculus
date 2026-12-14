static int deep_copies = 0;

struct Blob {
    Blob() = default;
    Blob(const Blob &other) : size(other.size) {
        if (other.size > 64) {
            ++deep_copies;
        }
    }
    int size = 0;
};
