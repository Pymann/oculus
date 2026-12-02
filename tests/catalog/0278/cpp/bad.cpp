struct Base { int value = 0; };
struct Left : virtual Base {};
struct Final : Left {};
