/* PSL1GHT newlib creates the master lock in a priority 105 constructor, but libstdc++ builds its
 * streams at priority 90 and needs it: replace __libc_auto_lock_allocate with one that is ready first. */
#include <stdlib.h>
#include <sys/lock.h>
#include <sys/mutex.h>

#define ATTR_PROTOCOL  0x0002
#define ATTR_RECURSIVE 0x0010

static sys_lwmutex_t meta;
static sys_lwmutex_attr_t meta_attr;

static void meta_init(void) __attribute__((constructor(80)));
static void meta_init(void) {
    meta_attr.attr_protocol = ATTR_PROTOCOL;
    meta_attr.attr_recursive = ATTR_RECURSIVE;
    if (sysLwMutexCreate(&meta, &meta_attr)) abort();
}

void __libc_auto_lock_allocate(sys_lwmutex_t *m) {
    if (sysLwMutexLock(&meta, 0)) abort();
    if (!m->attribute && sysLwMutexCreate(m, &meta_attr)) abort();
    if (sysLwMutexUnlock(&meta)) abort();
}
