struct Span {
    Span() = default;
    Span(const Span &other) {
        int checked = other.length;     // a local, gone after the constructor
        if (checked < 0) {
            checked = 0;
        }
        length = checked;
    }
    int length = 0;
};
