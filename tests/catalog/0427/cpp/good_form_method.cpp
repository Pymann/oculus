class Buffer {
public:
    char *data() { return const_cast<char *>(static_cast<const Buffer *>(this)->data()); }
    const char *data() const { return bytes_; }

private:
    char bytes_[16] = {};
};

void method_clear_first(Buffer &buffer)
{
    buffer.data()[0] = '\0';
}
