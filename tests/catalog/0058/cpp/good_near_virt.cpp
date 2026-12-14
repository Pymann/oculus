struct Visitor {
    virtual int visit(int &item) = 0;
    virtual ~Visitor() = default;
};

struct Printer : Visitor {
    int visit(int &item) override   // signature fixed by the base class
    {
        return item;
    }
};

int virt_visit(Visitor &visitor, int &item)
{
    return visitor.visit(item);
}
