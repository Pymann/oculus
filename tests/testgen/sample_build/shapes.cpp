// testgen sample: a class whose objects only a static factory of a derived class
// makes, and a lambda in a function template (skipped).
#include <algorithm>
#include <memory>
#include <vector>

struct Context { int bits = 8; };

class Shape {
public:
    virtual ~Shape() = default;
    int width() const { return width_; }
protected:
    explicit Shape(int width) : width_(width) {}
private:
    int width_;
};

class Box : public Shape {
public:
    static Box *make(Context &ctx) { static Box box(ctx.bits); return &box; }
private:
    explicit Box(int width) : Shape(width) {}
};

int area(const Shape &shape, int height) { return shape.width() * height; }

template <typename T> void sort_numbers(std::vector<T> &items) {
    std::stable_sort(items.begin(), items.end(), [](const T &left, const T &right) { return left < right; });
}

void sort_all(std::vector<int> &items) { sort_numbers(items); }

// an abstract class through a pure method it inherits: its objects are those
// of its subclasses, picked by the leaf node.kind (Variable from the fixture
// Variable(nullptr))
class Node {
public:
    virtual ~Node() = default;
    virtual int rank() const = 0;
};

class Expr : public Node {
public:
    Expr() = default;
};

class Literal : public Expr {
public:
    explicit Literal(int value) : value_(value) {}
    int rank() const override { return value_; }
private:
    int value_;
};

class Variable : public Expr {
public:
    explicit Variable(const char *name) : name_(name) {}
    int rank() const override { return name_ != nullptr ? 100 : 7; }
private:
    const char *name_;
};

int weigh(const Expr &node, int scale) {
    if (dynamic_cast<const Literal *>(&node) != nullptr) {
        return scale;
    }
    return node.rank() + scale;
}

// private methods (an overload, a static one, a lambda in one) are called
// through pointers that an explicit instantiation opens
class Counter {
public:
    explicit Counter(int start) : count_(start) {}
    int total() const { return count_; }
private:
    int bump(int step) { count_ += step; return count_; }
    int bump(int step, int times) { count_ += step * times; return count_; }
    static int clamp(int value) { return value < 0 ? 0 : value; }
    int twice(int value) { auto doubled = [value]() { return value * 2; }; return doubled(); }
    int count_;
};

// vectors of structs and of smart pointers: their size is the leaf
struct Mask {
    int bits;
};

int count_masks(const std::vector<Mask> &masks) {
    int total = 0;
    for (const Mask &mask : masks) {
        total += mask.bits + 1;
    }
    return total;
}

int count_owned(const std::vector<std::unique_ptr<Mask>> &owned) {
    int found = 0;
    for (const auto &one : owned) {
        found += one ? one->bits + 10 : 0;
    }
    return found;
}

// a smart pointer to an abstract class: a new object of its fake subclass,
// whose rank is the stub Node::rank
int rank_of(const std::unique_ptr<Node> &node) {
    return node ? node->rank() : -1;
}

// a private method with a public type of its class in its signature is
// opened; one with a private type is skipped
class Holder {
public:
    enum Mode { slow, fast };
    Holder() = default;
private:
    struct Secret {
        int code;
    };
    int pick(Mode mode) { return mode == fast ? 2 : 1; }
    int peek(const Secret &secret) { return secret.code; }
};

// a stub that returns a pointer to a class returns the object of its fixture
// (a value-initialised Context: bits 8), not zeroed memory
Context *current_context();

int context_bits() {
    Context *ctx = current_context();
    return ctx != nullptr ? ctx->bits : -1;
}

// a reference to a pointer: the pointer leaf (object: the fixture's Box, width
// 8) and the pointer after the call (null)
int take_shape(Shape *&shape) {
    const int width = shape != nullptr ? shape->width() : -1;
    shape = nullptr;
    return width;
}

// a buffer of floats: the integer items of the buffer, converted
float sum_floats(const float *values, int count) {
    float total = 0.0f;
    if (values == nullptr) {
        return -1.0f;
    }
    for (int idx = 0; idx < count; idx++) {
        total += values[idx];
    }
    return total;
}

// a fixture's null members get objects: the fake of the abstract gen::Source
// (declared in namespace gen, where `Level` is found) for the unique_ptr
namespace gen {
struct Level {
    int value;
};
class Source {
public:
    Source() = default;
    virtual ~Source() = default;
    virtual int level(const Level *floor) = 0;
};
}

class Station {
public:
    explicit Station(int base) : base(base) {}
    int base;
    std::unique_ptr<gen::Source> source;
    // an empty vector of unique_ptr gets one element; the fake already owned
    // by `source` not again (it would be deleted twice)
    std::vector<std::unique_ptr<gen::Level>> levels;
    std::vector<std::unique_ptr<gen::Source>> spares;
};

int station_levels(Station &station) {
    return station.levels.size() == 1 && station.spares.empty() ? 1 : 0;
}

int station_reading(Station &station) {
    if (!station.source) {
        return -1;
    }
    return station.base + station.source->level(nullptr);
}

#include <string>

// a std::string member is a text leaf with the texts the function compares
// it with ("map", the prefix "dyn_array<" also as a whole type, and "list",
// compared with a local copy of it); returned, an output text
struct Symbol {
    bool is_const;
    std::string type_name;
};

int classify(const Symbol *sym) {
    if (sym == nullptr) {
        return -1;
    }
    if (sym->type_name.rfind("dyn_array<", 0) == 0 && sym->type_name.back() == '>') {
        return 1;
    }
    std::string base = sym->type_name;
    if (base == "list") {
        return 3;
    }
    return sym->type_name == "map" ? 2 : 0;
}

// a class without a constructor without arguments: the fixture's object, its
// public fields set per case
class Command {
public:
    explicit Command(int start) : code(start) {}
    int code;
    std::string verb;
};

int run_command(const Command *cmd) {
    if (cmd->verb == "stop") {
        return 1;
    }
    return cmd->code > 10 ? 2 : 0;
}

// a class without public fields that a static method makes from a text: the
// parameter is a text leaf, the object made from it
#include <stdexcept>
class Document {
public:
    static Document parse(const std::string &text) {
        if (text == "bad") {
            throw std::runtime_error("bad document");
        }
        Document doc;
        doc.length = text.size();
        return doc;
    }
    std::size_t size() const { return length; }

private:
    std::size_t length = 0;
};

int document_size(const Document &doc) {
    return static_cast<int>(doc.size());
}

// a switch on a static_cast of a field: its case values are the field leaf's
// branches
enum NodeKind { NODE_INT = 3, NODE_TEXT = 9, NODE_LIST = 17 };
struct TypeNode {
    int kind;
    int size;
};

int node_width(const TypeNode *nodes, int count, int idx) {
    if (nodes == nullptr || idx < 0 || idx >= count) {
        return -1;
    }
    const TypeNode &node = nodes[idx];
    switch (static_cast<NodeKind>(node.kind)) {
    case NODE_INT:
        return 4;
    case NODE_TEXT:
        return 8;
    case NODE_LIST:
        return 16;
    default:
        return 0;
    }
}

// a member the function casts: its kind leaf puts an object of each subclass
// cast to there (stmt.head.kind: given, Word, Number)
class Token {
public:
    virtual ~Token() {}
    virtual int weight() const { return 0; }
};

class Word : public Token {
public:
    int letters = 4;
};

class Number : public Token {
public:
    int digits = 3;
};

class Statement {
public:
    explicit Statement(int at_line) : line(at_line) {}
    int line;
    std::unique_ptr<Token> head;
};

int classify_statement(const Statement *stmt) {
    if (dynamic_cast<const Word *>(stmt->head.get()) != nullptr) {
        return 1;
    }
    const Number *num = dynamic_cast<const Number *>(stmt->head.get());
    if (num != nullptr) {
        return num->digits > 2 ? 2 : 3;
    }
    return 0;
}

// a file to read: with testgen.text_files, the copies' paths are texts too
#include <cstdio>
int first_line_length(const char *filename) {
    std::FILE *file = std::fopen(filename, "r");
    if (file == nullptr) {
        return -1;
    }
    int count = 0;
    int got = std::fgetc(file);
    while (got != EOF && got != '\n') {
        count++;
        got = std::fgetc(file);
    }
    std::fclose(file);
    return count;
}

// a text followed by a length: the length is the text's (strlen), never more
int count_spaces(const char *text, unsigned long len) {
    int found = 0;
    for (unsigned long idx = 0; idx < len; idx++) {
        if (text[idx] == ' ') {
            found++;
        }
    }
    return found;
}

// a std::filesystem::path is a text like a std::string, with the literals it
// is compared with
#include <filesystem>

int is_readme(const std::filesystem::path &file) {
    return file.string() == "README.md" ? 1 : 0;
}

// a function that casts to a subclass declared after eight others: that
// subclass comes first among the values of op.kind
class StepBase {
public:
    virtual ~StepBase() = default;
    virtual int cost() const = 0;
};

class Step : public StepBase {
public:
    Step() = default;
};

class StepOne : public Step { public: int cost() const override { return 1; } };
class StepTwo : public Step { public: int cost() const override { return 2; } };
class StepThree : public Step { public: int cost() const override { return 3; } };
class StepFour : public Step { public: int cost() const override { return 4; } };
class StepFive : public Step { public: int cost() const override { return 5; } };
class StepSix : public Step { public: int cost() const override { return 6; } };
class StepSeven : public Step { public: int cost() const override { return 7; } };
class StepEight : public Step { public: int cost() const override { return 8; } };
class StepLast : public Step {
public:
    int cost() const override { return 9; }
    int extra() const { return 90; }
};

int step_total(const StepOne &one, const StepTwo &two, const StepThree &three, const StepFour &four) {
    return one.cost() + two.cost() + three.cost() + four.cost();
}

int step_more(const StepFive &five, const StepSix &six, const StepSeven &seven, const StepEight &eight) {
    return five.cost() + six.cost() + seven.cost() + eight.cost();
}

int step_cost(const Step &op) {
    if (const StepLast *last = dynamic_cast<const StepLast *>(&op)) {
        return last->extra();
    }
    return op.cost();
}

// an abstract parameter the function casts: the subclass objects instead of
// the fake subclass, so that the cast branch is reached
int base_cost(const StepBase *op) {
    if (op == nullptr) {
        return -1;
    }
    if (const StepLast *last = dynamic_cast<const StepLast *>(op)) {
        return last->extra();
    }
    return op->cost();
}

// a node with a list of children: slot leaves call.args[0].kind and
// call.args[1].kind put the subclass objects into the list
class Call {
public:
    explicit Call(const char *callee) : name(callee) {}
    const char *name;
    std::vector<std::unique_ptr<Token>> args;
};

int count_numbers(const Call *call) {
    int found = 0;
    for (const auto &arg : call->args) {
        if (dynamic_cast<const Number *>(arg.get()) != nullptr) {
            found += 1;
        }
    }
    return call->args.size() == 2 ? found + 10 : found;
}

// the same for an object the harness makes itself (a reference to a struct
// whose fields are set per case)
struct Block {
    int depth;
    std::vector<std::unique_ptr<Token>> items;
};

int block_weight(const Block &block) {
    int sum = block.depth > 3 ? 1 : 0;
    for (const auto &item : block.items) {
        sum += item->weight();
    }
    return sum;
}

// a dispatch on the two parts of a name: "sys.exe" and "gl.draw" are texts
// of name, joined from the comparisons of its parts
int dispatch_call(const std::string &name) {
    const std::size_t dot = name.find('.');
    if (dot == std::string::npos) {
        return -1;
    }
    const std::string base = name.substr(0, dot);
    const std::string method = name.substr(dot + 1);
    if (base == "sys" && method == "exe") {
        return 1;
    }
    if (method == "draw" && base == "gl") {
        return 2;
    }
    return 0;
}

// a reader of a small format: a corpus file (testgen.corpus) that holds its
// keys is one more text of its axis
int count_keys(const std::string &text) {
    int found = 0;
    if (text.find("pipeline") != std::string::npos) {
        found += 1;
    }
    if (text.find("stages") != std::string::npos) {
        found += 2;
    }
    if (text.find("timeout") != std::string::npos) {
        found += 4;
    }
    return found;
}

// an object a stub returns comes from its class's fixture: the std::string
// field the function compares is a leaf oc_fix_Binding().type_name
enum class BindKind { local, global };

struct Binding {
    std::string type_name;
    int slot = 0;
    bool owned = false;
    BindKind where = BindKind::local;
};

Binding *find_binding(const std::string &name);

int binding_kind(const std::string &name) {
    Binding *found = find_binding(name);
    if (found == nullptr) {
        return -1;
    }
    if (found->type_name == "process") {
        return 2;
    }
    if (found->type_name.rfind("list<", 0) == 0) {
        return 3;
    }
    if (found->owned) {
        return 4;
    }
    if (found->where == BindKind::global) {
        return 5;
    }
    return 1;
}

// a private nested class cannot be named by the harness: no fixture state
class Resolver {
    struct Entry {
        std::string kind;
    };
    Entry *lookup(const std::string &name);

public:
    int classify(const std::string &name) {
        Entry *found = lookup(name);
        if (found != nullptr && found->kind == "fn") {
            return 1;
        }
        return 0;
    }
};

// a class local to a function cannot be named by the harness either
int child_kinds(const std::vector<std::string> &types) {
    struct Kid {
        std::string type;
    };
    std::vector<Kid> kids;
    for (const auto &one : types) {
        kids.push_back(Kid{one});
    }
    if (!kids.empty() && kids.back().type == "bar") {
        return 1;
    }
    return 0;
}

// the fields a method reads of its own object, private ones too, are leaves
// this-><field> set on the object once it is built
enum class Speed { slow, fast };

class Builder {
public:
    explicit Builder(int start) : depth_(start) {}
    int finish() const {
        if (kind_ == "let") {
            return active_ ? 2 : 1;
        }
        if (depth_ > 3) {
            return 3;
        }
        if (speed == Speed::fast) {
            return 4;
        }
        if (mode_ == Mode::strict) {
            return 5;
        }
        return 0;
    }
    Speed speed = Speed::slow;

private:
    enum class Mode { plain, strict };
    Mode mode_ = Mode::plain;
    std::string kind_;
    bool active_ = false;
    int depth_;
};

// a member that is a reference to an object built from a fixture: its flags
// are leaves oc_fix_EmitContext().<field>
struct EmitContext {
    explicit EmitContext(int &level) : depth(level) {}
    int &depth;
    bool strict = false;
    bool drops = false;
};

class Emitter {
public:
    explicit Emitter(EmitContext &context) : ctx(context) {}
    int emit(int value) {
        if (ctx.strict) {
            return ctx.drops ? 3 : 2;
        }
        return value > 0 ? 1 : 0;
    }

private:
    EmitContext &ctx;
};
