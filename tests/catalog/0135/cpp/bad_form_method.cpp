class Parser {
public:
    void parse(int limit)
    {
        int depth = limit;
        current_depth_ = &depth;
    }
    int depth() const { return *current_depth_; }

private:
    int *current_depth_ = nullptr;
};

int method_depth(Parser &parser)
{
    parser.parse(3);
    return parser.depth();
}
