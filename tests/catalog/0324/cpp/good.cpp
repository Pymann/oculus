namespace example {

struct Header {
    int tag;
    int length;
};

constexpr int Header::*length_member = &Header::length;

}  // namespace example
