/* main is tested as oc_unit_main: the program name and up to two arguments,
 * taken from the texts and from the literals main compares with */
#include <string.h>

int main(int argc, char **argv)
{
    if (argc < 2) {
        return 1;
    }
    if (strcmp(argv[1], "build") == 0) {
        return argc == 3 && strcmp(argv[2], "--fast") == 0 ? 3 : 2;
    }
    return 0;
}
