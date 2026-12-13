#include <stdio.h>
#include <unistd.h>

int literal_write_pid(void)
{
    FILE *pid_file;
    if (access("/tmp/worker.pid", F_OK) == 0) {
        return -1;
    }
    pid_file = fopen("/tmp/worker.pid", "w");
    if (pid_file == NULL) {
        return -1;
    }
    (void)fprintf(pid_file, "%ld\n", (long)getpid());
    return fclose(pid_file);
}
