void xfile_note_copy(const void *object);

struct Frame {
    Frame() = default;
    Frame(const Frame &other) : index(other.index) { xfile_note_copy(this); }
    int index = 0;
};
