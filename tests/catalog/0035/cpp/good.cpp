struct Meter {
    using value_type = int;
    value_type amount;
};

struct Gram {
    using value_type = double;
    value_type amount;
};

namespace left_side {
using Handle = int;
}

namespace right_side {
using Handle = long;
}

typedef struct Link Link;

struct Link {
    Link *next;
};

using Count = unsigned;
using Count = unsigned;

template <class T> struct Box {
    using value_type = T;
    T item;
};

Box<int> small_box;
Box<long> large_box;

long total(Meter meter, Gram gram, left_side::Handle left, right_side::Handle right, Count count)
{
    return meter.amount + static_cast<long>(gram.amount) + left + right + static_cast<long>(count);
}
