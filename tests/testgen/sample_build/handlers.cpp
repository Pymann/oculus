// Sample for testgen (tests/testgen/run_testgen.sh): lambdas.  A handler table
// filled by register_all (also through a macro), a closure that copies its
// capture, a lambda at namespace scope, one that captures by reference (called
// where it is made), and lambdas inside lambdas.
#include <functional>
#include <map>
#include <string>
#include <vector>

struct Value {
    virtual ~Value() = default;
    virtual int raw() = 0;
};

struct Item {
    int weight = 0;
};

struct Table {
    std::map<std::string, std::function<int(Table &, const std::vector<Value *> &)>> funcs;
    int base = 0;
};

static int raw_of(Value *value)
{
    return value != nullptr ? value->raw() : -1;
}

#define REGISTER_SCALED(table, name, factor) \
    (table).funcs[name] = [](Table &self, const std::vector<Value *> &args) { return self.base * (factor) + (int)args.size(); }

void register_all(Table &table)
{
    table.funcs["sum"] = [](Table &, const std::vector<Value *> &args) -> int {
        if (args.size() != 2) {
            return -1;
        }
        return raw_of(args[0]) + raw_of(args[1]);
    };
    table.funcs["base"] = [](Table &self, const std::vector<Value *> &args) { return self.base + (int)args.size(); };
    REGISTER_SCALED(table, "twice", 2);
    REGISTER_SCALED(table, "thrice", 3);
}

std::function<int(int)> make_adder(int step)
{
    return [step](int value) { return value > 100 ? 100 : value + step; };
}

static auto weigh = [](const std::vector<Item *> &items) {
    int sum = 0;
    for (const Item *item : items) {
        sum += item->weight + 1;
    }
    return sum;
};

int weigh_none()
{
    return weigh({});
}

int count_with(int limit)
{
    int seen = 0;
    auto bump = [&seen, limit](int step) {
        seen += step;
        return seen > limit ? limit : seen;
    };
    for (int idx = 0; idx < limit && idx < 3; idx++) {
        bump(1);
    }
    return seen;
}

int apply_twice(int start)
{
    auto outer = [start](int value) {
        auto inner = [value](int extra) { return value * 2 + extra; };
        return inner(start);
    };
    int total = 0;
    auto add = [&total](int value) {
        auto more = [&total](int step) { total += step; return total; };
        return more(value) + more(1);
    };
    return outer(1) + add(start);
}

// a lambda called where it is written: the copy wraps it in parentheses
int answer(int bias)
{
    return [bias] { return bias + 42; }();
}
