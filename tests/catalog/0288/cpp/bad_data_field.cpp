struct Registry {
    int copies;
    int moves;
};

static Registry registry = {0, 0};

struct Token {
    Token() = default;
    Token(Token &&other) noexcept : value(other.value) { registry.moves++; }
    int value = 0;
};
