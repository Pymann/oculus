#include <stdio.h>
#include <stdlib.h>

void branch_editor(int graphical)
{
    if (graphical != 0) {
        const char *visual = getenv("VISUAL");
        (void)printf("visual: %s\n", (visual != NULL) ? visual : "none");
    } else {
        const char *editor = getenv("EDITOR");
        (void)printf("editor: %s\n", (editor != NULL) ? editor : "none");
    }
}
