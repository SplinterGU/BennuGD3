#include <stdio.h>
int trace_on = 0;
void __real_free(void *p);
void __wrap_free(void *p) {
    if (trace_on) { printf("probe: free %p from %p\n", p, __builtin_return_address(0)); fflush(stdout); }
    __real_free(p);
}
