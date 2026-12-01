template <typename T>
T smaller(T left, T right) { return left < right ? left : right; }

float smaller(float left, float right) { return left < right ? left : right; }

float use(float value, int count) { return smaller(value, count); }   /* T cannot be deduced */
