#ifndef ENGINE_HPP
#define ENGINE_HPP

#include <memory>

// A part needs its owner: no constructor without arguments.
class Part {
public:
    explicit Part(const char *owner) : owner_(owner) {}
    virtual ~Part() = default;

protected:
    const char *owner_;
};

// An engine behind a pointer to its implementation, defined in another unit.
class Engine : public Part {
public:
    Engine();
    ~Engine();
    int start(int speed);

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

#endif
