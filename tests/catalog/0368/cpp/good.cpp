#include <memory>

namespace example {

// A complete class: deleting a pointer to it runs its destructor.
class Engine {
};

void stop(Engine *engine)
{
    delete engine;
}

// Car owns an Engine; its destructor is defined where Engine is complete.
class Car {
public:
    Car();
    Car(const Car &) = delete;
    Car(Car &&) = delete;
    Car &operator=(const Car &) = delete;
    Car &operator=(Car &&) = delete;
    ~Car();   /* defined below, where Engine is complete */
private:
    std::unique_ptr<Engine> engine_;
};

Car::Car() : engine_(std::make_unique<Engine>()) {}
Car::~Car() = default;

}  // namespace example
