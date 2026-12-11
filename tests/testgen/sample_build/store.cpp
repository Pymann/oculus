#include "store.hpp"

int Store::room(int wanted) const
{
    int left = arena_.size() < limit_ ? arena_.size() : limit_;
    return wanted <= left ? left - wanted : -1;
}

Registry &Registry::instance()
{
    static Registry one;
    return one;
}

int fits(const Store &store, int wanted)
{
    return store.room(wanted) >= 0 ? 1 : 0;
}

int Registry::count(int extra) const
{
    return base_ + extra;
}
