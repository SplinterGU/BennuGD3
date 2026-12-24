#include <stdio.h>
#include <sys/process.h>
SYS_PROCESS_PARAM(1001, 0x100000);
int main(void) {
    int i;
    for (i = 0; i < 50; i++) { printf("probe: done\n"); fflush(stdout); }
    return 0;
}
