#include <stdio.h>

struct field_job {
    const char *path;
    FILE *in;
    FILE *out;
};

void field_start(struct field_job *job)
{
    job->in = fopen(job->path, "r");
    job->out = fopen(job->path, "w");
}
