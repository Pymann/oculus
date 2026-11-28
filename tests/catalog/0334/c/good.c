extern const int max_errors;
const int max_errors = 10;

static int note_error(int *error_count)
{
    (*error_count)++;
    return *error_count < max_errors;
}
