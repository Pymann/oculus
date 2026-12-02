struct Node { int id = 0; };
struct Named : virtual Node {};
struct Tagged : virtual Node {};

template <typename Extra>
struct Element : Extra, Tagged {};

Element<Named> element;
