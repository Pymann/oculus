extern "C" int rt_regex_match(int value) { return value + 1; }
extern "C" int rt_regex_split_fill(int value) { return value + 2; }
extern "C" void rt_list_handle_incref(int *count) { ++*count; }
extern "C" int rt_never_called(int value) { return value - 1; }
