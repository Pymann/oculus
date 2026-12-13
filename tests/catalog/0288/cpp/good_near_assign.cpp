static int assignments = 0;

struct Record {
    Record() = default;
    Record(const Record &) = default;
    Record &operator=(const Record &other) {   // not a constructor: never elided
        value = other.value;
        ++assignments;
        return *this;
    }
    int value = 0;
};
