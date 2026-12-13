class Cache {
public:
    int lookups() const
    {
        ++lookups_;
        return lookups_;
    }

private:
    mutable int lookups_ = 0;
};

static const Cache mutable_cache;

int mutable_count()
{
    return mutable_cache.lookups();
}
