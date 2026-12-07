#include "vendor/shared.h"

int shared_count(int start) { return start + 1; }

int main() { return shared_count(-1); }
