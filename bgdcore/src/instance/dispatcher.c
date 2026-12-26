/*
 * libbgdcore - instancias y dispatcher.
 *
 * Port de bgdapps/bgdrtm/instance.c (listas, jerarquia, prioridad) e interpreter.c:instance_go_all
 * (pasadas) de BGD2, sin INSTANCE ni DCB. Especificacion: docs/bgd3/EXEC_CONTRACT.md.
 * Verificado contra la traza de un programa BGD2 real (tests/test_instance.c).
 */
#include <bgdcore/rterror.h>
#include <stdlib.h>
#include <string.h>
#include <bgdcore/bgdcore.h>
#include "../internal.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
double bgc__web_frame_due = 0;   /* set by bgc_gfx_wait_frame instead of sleeping */
#endif

#define HASH_SIZE   65536u
#define PRIO_BIAS   32768
#define ID_SPACE    ((size_t)(BGC_LAST_INSTANCE_ID - BGC_FIRST_INSTANCE_ID) + 1u)

#define HASH_TYPE(t) ((unsigned)((uint64_t)(t) & 0xffffu))
#define HASH_PRIO(p) ((unsigned)(((p) + PRIO_BIAS) & 0xffff))
#define HASH_PTR(p)  ((unsigned)((((uint64_t)(uintptr_t)(p)) >> 4) & 0xffffu))

void (*bgc__render_detach_hook)(bgc_instance *o) = NULL;
void (*bgc__render_pre_exec_hook)(bgc_instance *o) = NULL;

typedef struct { int64_t prio; bgc_hook_fn fn; void *ud; } hook_t;

/* Ejecuciones en curso (anidadas con bgc_instance_exec): destroy marca las de la instancia que retira. */
typedef struct running { bgc_instance *o; int gone; struct running *prev; } running;

static struct {
    int          ready;
    bgc_instance  *first;
    size_t       count;
    bgc_instance **by_id;      /* ID_SPACE */
    bgc_instance **by_prio;    /* HASH_SIZE cubos */
    bgc_instance **by_type;    /* HASH_SIZE */
    bgc_instance **by_ptr;     /* HASH_SIZE */
    bgc_instance  *iter;
    int64_t      iter_pos, min_prio, max_prio, next_id;
    int          must_exit, frame_completed, system_paused;
    int64_t      exit_value;
    hook_t      *hooks; int n_hooks, cap_hooks;
    bgc_stats    stats;
    uint64_t     serial;
    running     *run;
} S;

/* ---- init / shutdown --------------------------------------------------------------- */

int bgc__instance_init(void) {
    memset(&S, 0, sizeof S);
    S.by_id   = (bgc_instance **)calloc(ID_SPACE,  sizeof(bgc_instance *));
    S.by_prio = (bgc_instance **)calloc(HASH_SIZE, sizeof(bgc_instance *));
    S.by_type = (bgc_instance **)calloc(HASH_SIZE, sizeof(bgc_instance *));
    S.by_ptr  = (bgc_instance **)calloc(HASH_SIZE, sizeof(bgc_instance *));
    if (!S.by_id || !S.by_prio || !S.by_type || !S.by_ptr) {
        free(S.by_id); free(S.by_prio); free(S.by_type); free(S.by_ptr);
        memset(&S, 0, sizeof S);
        bgc__set_error("bgc_init: sin memoria");
        return -1;
    }
    S.iter_pos = BGC_MAX_PRIORITY;
    S.min_prio = BGC_MAX_PRIORITY;
    S.max_prio = BGC_MIN_PRIORITY;
    S.next_id  = BGC_FIRST_INSTANCE_ID;
    S.ready    = 1;
    return 0;
}

void bgc__instance_shutdown(void) {
    while (S.first) bgc_instance_destroy(S.first);
    free(S.by_id); free(S.by_prio); free(S.by_type); free(S.by_ptr); free(S.hooks);
    memset(&S, 0, sizeof S);
}

/* ---- listas por prioridad (copia de instance.c) ----------------------------------- */

static void prio_add(bgc_instance *r, int64_t p) {
    if (p < BGC_MIN_PRIORITY) p = r->h->priority = BGC_MIN_PRIORITY;
    if (p > BGC_MAX_PRIORITY) p = r->h->priority = BGC_MAX_PRIORITY;
    unsigned hash = HASH_PRIO(p);
    r->_prev_prio = NULL;
    r->_next_prio = S.by_prio[hash];
    if (r->_next_prio) r->_next_prio->_prev_prio = r;
    S.by_prio[hash] = r;
    r->_last_priority = p;
    if (p < S.min_prio) S.min_prio = p;
    if (p > S.max_prio) S.max_prio = p;
}

/* Devuelve la instancia actual del iterador y avanza (igual que instance_next_by_priority). */
static bgc_instance *next_by_prio(void) {
    bgc_instance *r = S.iter;
    if (S.iter) S.iter = S.iter->_next_prio;
    if (!S.iter) {
        if (S.iter_pos < S.min_prio || S.iter_pos > S.max_prio) S.iter_pos = S.max_prio + 1;
        while (--S.iter_pos >= S.min_prio && !(S.iter = S.by_prio[S.iter_pos + PRIO_BIAS])) { }
    }
    return r;
}

static void prio_remove(bgc_instance *r) {
    unsigned hash = HASH_PRIO(r->_last_priority);
    if (S.iter == r) next_by_prio();               /* no dejar el iterador colgando */
    if (r->_prev_prio) r->_prev_prio->_next_prio = r->_next_prio;
    if (r->_next_prio) r->_next_prio->_prev_prio = r->_prev_prio;
    if (S.by_prio[hash] == r) S.by_prio[hash] = r->_next_prio;
    if (!S.by_prio[hash]) {
        if (r->_last_priority == S.min_prio)
            while (S.min_prio < S.max_prio && !S.by_prio[S.min_prio + PRIO_BIAS]) S.min_prio++;
        if (r->_last_priority == S.max_prio)
            while (S.max_prio > S.min_prio && !S.by_prio[S.max_prio + PRIO_BIAS]) S.max_prio--;
    }
}

void bgc_instance_reprioritize(bgc_instance *o) {
    if (!o || !S.ready) return;
    prio_remove(o);
    prio_add(o, o->h->priority);
}

/* ---- ids --------------------------------------------------------------------------- */

static int64_t alloc_id(void) {
    int64_t id = S.next_id++;
    if (id <= BGC_LAST_INSTANCE_ID && !S.by_id[id - BGC_FIRST_INSTANCE_ID]) return id;
    for (; S.next_id <= BGC_LAST_INSTANCE_ID; S.next_id++)
        if (!S.by_id[S.next_id - BGC_FIRST_INSTANCE_ID]) return S.next_id++;
    for (S.next_id = BGC_FIRST_INSTANCE_ID; S.next_id < id; S.next_id++)
        if (!S.by_id[S.next_id - BGC_FIRST_INSTANCE_ID]) return S.next_id++;
    return -1;
}

/* ---- consulta ---------------------------------------------------------------------- */

bgc_instance *bgc_instance_get(int64_t id) {
    if (!S.ready || id < BGC_FIRST_INSTANCE_ID || id > BGC_LAST_INSTANCE_ID) return NULL;
    return S.by_id[id - BGC_FIRST_INSTANCE_ID];
}

int bgc_instance_exists(const bgc_instance *o) {
    if (!S.ready || !o) return 0;
    for (const bgc_instance *i = S.by_ptr[HASH_PTR(o)]; i; i = i->_next_ptr)
        if (i == o) return 1;
    return 0;
}

size_t bgc_instance_count(void) { return S.count; }

bgc_instance *bgc_instance_father(const bgc_instance *o)   { return o ? bgc_instance_get(o->h->father)   : NULL; }
bgc_instance *bgc_instance_son(const bgc_instance *o)      { return o ? bgc_instance_get(o->h->son)      : NULL; }
bgc_instance *bgc_instance_bigbro(const bgc_instance *o)   { return o ? bgc_instance_get(o->h->bigbro)   : NULL; }
bgc_instance *bgc_instance_smallbro(const bgc_instance *o) { return o ? bgc_instance_get(o->h->smallbro) : NULL; }

bgc_instance *bgc_instance_first(void) { return S.first; }
bgc_instance *bgc_instance_next(const bgc_instance *o) { return o ? o->_next : NULL; }

bgc_instance *bgc_instance_first_by_type(int64_t type) {
    if (!S.ready) return NULL;
    for (bgc_instance *i = S.by_type[HASH_TYPE(type)]; i; i = i->_next_type)
        if (i->h->type == type) return i;
    return NULL;
}

bgc_instance *bgc_instance_next_by_type(const bgc_instance *o) {
    if (!o) return NULL;
    for (bgc_instance *i = o->_next_type; i; i = i->_next_type)
        if (i->h->type == o->h->type) return i;
    return NULL;
}

/* ---- GET_ID / EXISTS (port de libmod_misc/m_proc.c) -------------------------------- */

#define ALIVE(i) (((i)->h->status & (BGC_STATUS_RUNNING | BGC_STATUS_SLEEPING | BGC_STATUS_FROZEN)) != 0)

enum { SCAN_START = 0, SCAN_NEXT, SCAN_END };

/* siguiente del recorrido por tipo, como instance_get_by_type: tras el ultimo devuelve NULL una vez y reinicia */
static bgc_instance *scan_type(bgc_instance *me, int64_t type) {
    bgc_instance *i;
    if (me->_scan_state == SCAN_START) {
        i = bgc_instance_first_by_type(type);
    } else if (me->_scan_state == SCAN_NEXT && bgc_instance_exists(me->_scan_next)
               && me->_scan_next->_serial == me->_scan_serial) {
        i = me->_scan_next;
    } else {
        me->_scan_state = SCAN_START;
        return NULL;
    }
    if (!i) { me->_scan_state = SCAN_START; return NULL; }
    me->_scan_next = bgc_instance_next_by_type(i);
    if (me->_scan_next) { me->_scan_serial = me->_scan_next->_serial; me->_scan_state = SCAN_NEXT; }
    else me->_scan_state = SCAN_END;
    return i;
}

int64_t bgc_get_id(bgc_instance *me, int64_t type) {
    bgc_instance *i;
    if (!me || !S.ready) return 0;
    me->_scan_dirty = 1;

    if (!type) {
        i = S.first;
        me->_scan_type = 0;
        if (me->_scan_last) {
            i = bgc_instance_get(me->_scan_last);
            if (i) i = i->_next;
        }
        for (; i; i = i->_next)
            if (ALIVE(i)) return me->_scan_last = i->h->id;
        return 0;
    }

    me->_scan_last = 0;
    if (me->_scan_type != type) { me->_scan_state = SCAN_START; me->_scan_type = type; }
    while ((i = scan_type(me, type)))
        if (i != me && ALIVE(i)) return i->h->id;
    return 0;
}

int bgc_exists(int64_t target) {
    bgc_instance *i;
    if (!target) return 0;
    if (target >= BGC_FIRST_INSTANCE_ID) {
        i = bgc_instance_get(target);
        return i && ALIVE(i);
    }
    for (i = bgc_instance_first_by_type(target); i; i = bgc_instance_next_by_type(i))
        if (ALIVE(i)) return 1;
    return 0;
}

/* ---- ciclo de vida ----------------------------------------------------------------- */

bgc_instance *bgc_instance_create(const bgc_instance_desc *d) {
    if (!S.ready)            { bgc__set_error("bgc_instance_create: core no inicializado"); return NULL; }
    if (!d || !d->exec)      { bgc__set_error("bgc_instance_create: falta exec"); return NULL; }
    if (d->father && !bgc_instance_exists(d->father)) {
        bgc__set_error("bgc_instance_create: el padre no es un objeto vivo");
        return NULL;
    }

    int64_t id = alloc_id();
    if (id == -1) { bgc__set_error("bgc_instance_create: sin ids libres (maximo 65536 objetos)"); return NULL; }

    int inherit = (d->flags & BGC_INSTANCE_INHERIT) != 0;
    if (inherit && (!d->header || !d->father)) {
        bgc__set_error("bgc_instance_create: BGC_INSTANCE_INHERIT requiere header y father");
        return NULL;
    }

    bgc_instance *o = (bgc_instance *)calloc(1, sizeof *o);
    if (!o) { bgc__set_error("bgc_instance_create: sin memoria"); return NULL; }

    o->h = d->header ? d->header : &o->_own;
    o->user = d->user;
    o->_manual = (d->flags & BGC_INSTANCE_MANUAL_EXIT) != 0;
    o->_free_header = (d->flags & BGC_INSTANCE_OWN_HEADER) != 0 && d->header != NULL;
    o->_serial = ++S.serial;
    o->exec = d->exec; o->on_exit = d->on_exit; o->on_create = d->on_create; o->on_pre_exec = d->on_pre_exec; o->on_destroy = d->on_destroy;

    bgc_header *h = o->h;
    h->id = id;
    h->son = 0; h->smallbro = 0; h->bigbro = 0; h->father = 0;
    if (inherit) {
        /* h ya trae la copia de la cabecera del padre: se conservan type, frame_percent, saved_*, priority */
        o->signal_mask = d->father->signal_mask;
    } else {
        h->type = d->type;
        h->frame_percent = 0;
        h->saved_status = 0; h->saved_priority = 0; h->priority = 0;
    }
    h->status = BGC_STATUS_RUNNING;

    if (d->father) {
        bgc_header *fh = d->father->h;
        h->father = fh->id;
        bgc_instance *bro = bgc_instance_get(fh->son);
        if (bro) { h->bigbro = bro->h->id; bro->h->smallbro = id; }
        fh->son = id;
    }

    S.by_id[id - BGC_FIRST_INSTANCE_ID] = o;
    o->_prev = NULL; o->_next = S.first;
    if (S.first) S.first->_prev = o;
    S.first = o;

    { unsigned t = HASH_TYPE(h->type);
      o->_prev_type = NULL; o->_next_type = S.by_type[t];
      if (o->_next_type) o->_next_type->_prev_type = o;
      S.by_type[t] = o; }

    { unsigned p = HASH_PTR(o);
      o->_prev_ptr = NULL; o->_next_ptr = S.by_ptr[p];
      if (o->_next_ptr) o->_next_ptr->_prev_ptr = o;
      S.by_ptr[p] = o; }

    prio_add(o, inherit ? h->priority : 0);
    S.count++;

    if (o->on_create) o->on_create(o);
    return o;
}

void bgc_instance_destroy(bgc_instance *r) {
    if (!r || !S.ready) return;
    bgc_header *h = r->h;

    h->status = BGC_STATUS_RUNNING;                 /* los hooks lo ven RUNNING (como instance_destroy) */
    if (r->on_destroy) r->on_destroy(r);
    if (r->render && bgc__render_detach_hook) bgc__render_detach_hook(r);

    bgc_instance *bigbro   = bgc_instance_get(h->bigbro);
    if (bigbro) bigbro->h->smallbro = h->smallbro;
    bgc_instance *smallbro = bgc_instance_get(h->smallbro);
    if (smallbro) smallbro->h->bigbro = h->bigbro;
    bgc_instance *father   = bgc_instance_get(h->father);
    if (father && bgc_instance_get(father->h->son) == r) father->h->son = h->bigbro;

    if (r->_prev) r->_prev->_next = r->_next;
    if (r->_next) r->_next->_prev = r->_prev;
    if (S.first == r) S.first = r->_next;

    S.by_id[h->id - BGC_FIRST_INSTANCE_ID] = NULL;

    if (r->_prev_type) r->_prev_type->_next_type = r->_next_type;
    if (r->_next_type) r->_next_type->_prev_type = r->_prev_type;
    if (S.by_type[HASH_TYPE(h->type)] == r) S.by_type[HASH_TYPE(h->type)] = r->_next_type;

    if (r->_prev_ptr) r->_prev_ptr->_next_ptr = r->_next_ptr;
    if (r->_next_ptr) r->_next_ptr->_prev_ptr = r->_prev_ptr;
    if (S.by_ptr[HASH_PTR(r)] == r) S.by_ptr[HASH_PTR(r)] = r->_next_ptr;

    prio_remove(r);
    S.count--;
    for (running *x = S.run; x; x = x->prev)
        if (x->o == r) x->gone = 1;
    free(r->_owned);
    int own_header = r->_free_header;
    free(r);
    if (own_header) free(h);
}

/* ---- ejecucion y muerte (contrato en instance.h) ----------------------------------- */

/* Pasa a on_exit. 0 = no tiene: queda destruida. */
static int begin_exit(bgc_instance *o) {
    if (!o->on_exit) { bgc_instance_destroy(o); return 0; }
    o->_exiting = 1;
    o->resume = NULL;                              /* on_exit empieza desde el principio */
    o->h->status = BGC_STATUS_DEAD | (o->h->status & BGC_STATUS_PAUSED_MASK);
    return 1;
}

#define KILLED_NOW(o) (((o)->h->status & ~(int64_t)(BGC_STATUS_WAITING_MASK | BGC_STATUS_PAUSED_MASK)) == BGC_STATUS_KILLED)

static void run_instance(bgc_instance *o) {
    running r_;

    if (!o->_manual && !o->_exiting && KILLED_NOW(o) && !begin_exit(o)) return;

    r_.o = o; r_.gone = 0; r_.prev = S.run; S.run = &r_;
    for (;;) {
        int r = (o->_exiting ? o->on_exit : o->exec)(o);   /* puede destruir cualquier instancia, tambien esta */
        if (r_.gone) break;

        /* terminar, o haber sido matada mientras se ejecutaba: on_exit en esta misma pasada (como BGD2) */
        if (!o->_manual && !o->_exiting && (r == BGC_END || KILLED_NOW(o))) {
            if (!begin_exit(o)) break;
            continue;
        }
        if (r == BGC_END) bgc_instance_destroy(o);
        else o->h->frame_percent += r;
        break;
    }
    S.run = r_.prev;
}

int bgc_instance_exec(bgc_instance *o) {
    if (!o) return -1;
    run_instance(o);
    return 0;
}

int64_t bgc_instance_spawn(const bgc_instance_desc *d) {
    bgc_instance *o = bgc_instance_create(d);
    int64_t id;
    if (!o) return -1;
    id = o->h->id;                 /* antes de ejecutar: la instancia puede destruirse durante su primera ejecucion */
    run_instance(o);
    return id;
}

/* ---- senales, pausa (port de libmod_misc/m_proc.c) -------------------------------- */

#define ALIVE_MASK  (BGC_STATUS_RUNNING | BGC_STATUS_SLEEPING | BGC_STATUS_FROZEN)
#define KEEP_BITS   (BGC_STATUS_WAITING_MASK | BGC_STATUS_PAUSED_MASK)

int bgc_instance_is_alive(const bgc_instance *o) { return o && (o->h->status & ALIVE_MASK) != 0; }

/* sig valido: {0..3} + {0, 50 FORCE, 100 TREE, 150 TREE+FORCE}. Devuelve 0 si no lo es. */
static int sig_decode(int64_t sig, int64_t *base, int *tree, int *force) {
    if (sig < 0 || sig > 153 || (sig % 50) > 3) return 0;
    *base = sig % 50; *force = (sig / 50) & 1; *tree = (sig / 50) >= 2;
    return 1;
}
static int64_t sig_mask_bit(int64_t base, int tree) { return (int64_t)(tree ? 0x100 : 0x1) << base; }

int64_t bgc_signal(int64_t target, int64_t sig, const bgc_instance *caller) {
    if (!S.ready) return 1;

    if (target == BGC_ALL_INSTANCES) {                       /* todos menos yo; sin recursion por arbol */
        int64_t myid = caller ? caller->h->id : 0;
        int64_t s = sig >= BGC_SIGNAL_TREE ? sig - BGC_SIGNAL_TREE : sig;
        for (bgc_instance *i = S.first; i; i = i->_next)
            if (i->h->id != myid && bgc_instance_is_alive(i)) bgc_signal(i->h->id, s, caller);
        return 0;
    }
    if (target < BGC_FIRST_INSTANCE_ID) {                    /* por tipo */
        for (bgc_instance *i = bgc_instance_first_by_type(target); i; i = bgc_instance_next_by_type(i))
            bgc_signal(i->h->id, sig, caller);
        return 0;
    }

    bgc_instance *i = bgc_instance_get(target);
    if (i) {
        if (bgc_instance_is_alive(i)) {
            int64_t base; int tree, force;
            if (!sig_decode(sig, &base, &tree, &force)) return 1;     /* senal invalida: sin propagar */
            if (force || !(i->signal_mask & sig_mask_bit(base, tree))) {
                int64_t st = i->h->status;
                switch (base) {
                    case BGC_SIGNAL_KILL:   i->h->status = tree ? ((st & KEEP_BITS) | BGC_STATUS_KILLED)
                                                                : BGC_STATUS_KILLED; break;
                    case BGC_SIGNAL_WAKEUP: i->h->status = (st & KEEP_BITS) | BGC_STATUS_RUNNING;  break;
                    case BGC_SIGNAL_SLEEP:  i->h->status = (st & KEEP_BITS) | BGC_STATUS_SLEEPING; break;
                    default:                i->h->status = (st & KEEP_BITS) | BGC_STATUS_FROZEN;   break;
                }
            }
        }
        if (sig >= BGC_SIGNAL_TREE) {                      /* propaga a los hijos aunque yo la ignore */
            for (bgc_instance *c = bgc_instance_son(i); c; c = bgc_instance_bigbro(c))
                bgc_signal(c->h->id, sig, caller);
        }
    }
    return 1;
}

int64_t bgc_signal_action(bgc_instance *o, int64_t sig, int64_t action) {
    if (o) {
        int64_t base; int tree, force;
        if (sig_decode(sig, &base, &tree, &force) && !force) {     /* solo las 8 senales base */
            int64_t bit = sig_mask_bit(base, tree);
            if (action == BGC_SIGNAL_IGN)      o->signal_mask |= bit;
            else if (action == BGC_SIGNAL_DFL) o->signal_mask &= ~bit;
        }
    }
    return 1;
}

int64_t bgc_signal_action_target(int64_t target, int64_t sig, int64_t action) {
    if (!S.ready) return 1;
    if (target == BGC_ALL_INSTANCES) {
        for (bgc_instance *i = S.first; i; i = i->_next) bgc_signal_action(i, sig, action);
        return 0;
    }
    if (target < BGC_FIRST_INSTANCE_ID) {
        for (bgc_instance *i = bgc_instance_first_by_type(target); i; i = bgc_instance_next_by_type(i))
            bgc_signal_action(i, sig, action);
        return 0;
    }
    bgc_instance *i = bgc_instance_get(target);
    if (i) bgc_signal_action(i, sig, action);
    return 1;
}

void bgc_let_me_alone(bgc_instance *me) {
    if (!S.ready) return;
    for (bgc_instance *i = S.first; i; i = i->_next)
        if (i != me && !(i->h->status & BGC_STATUS_DEAD))
            i->h->status = (i->h->status & BGC_STATUS_WAITING_MASK) | BGC_STATUS_KILLED;
    if (me && (me->h->status & ALIVE_MASK)) me->h->status = BGC_STATUS_RUNNING;
}

void bgc_pause_all(const bgc_instance *except) {
    if (!S.ready) return;
    int64_t myid = except ? except->h->id : 0;
    S.system_paused = 1;
    for (bgc_instance *i = S.first; i; i = i->_next)
        if (i->h->id != myid) i->h->status |= BGC_STATUS_PAUSED_MASK;
}

void bgc_resume_all(void) {
    if (!S.ready) return;
    S.system_paused = 0;
    for (bgc_instance *i = S.first; i; i = i->_next) i->h->status &= ~(int64_t)BGC_STATUS_PAUSED_MASK;
}

int bgc_system_paused(void) { return S.system_paused; }

/* ---- hooks de frame ---------------------------------------------------------------- */

int bgc_frame_hook_add(int64_t priority, bgc_hook_fn fn, void *ud) {
    if (!S.ready || !fn) return -1;
    if (S.n_hooks == S.cap_hooks) {
        int cap = S.cap_hooks ? S.cap_hooks * 2 : 8;
        hook_t *n = (hook_t *)realloc(S.hooks, (size_t)cap * sizeof *n);
        if (!n) { bgc__set_error("bgc_frame_hook_add: sin memoria"); return -1; }
        S.hooks = n; S.cap_hooks = cap;
    }
    /* insercion estable: despues del ultimo hook con prioridad >= */
    int pos = S.n_hooks;
    while (pos > 0 && S.hooks[pos - 1].prio < priority) pos--;
    memmove(&S.hooks[pos + 1], &S.hooks[pos], (size_t)(S.n_hooks - pos) * sizeof *S.hooks);
    S.hooks[pos].prio = priority; S.hooks[pos].fn = fn; S.hooks[pos].ud = ud;
    S.n_hooks++;
    return 0;
}

void bgc_frame_hook_remove(bgc_hook_fn fn, void *ud) {
    for (int i = 0; i < S.n_hooks; i++) {
        if (S.hooks[i].fn == fn && S.hooks[i].ud == ud) {
            memmove(&S.hooks[i], &S.hooks[i + 1], (size_t)(S.n_hooks - i - 1) * sizeof *S.hooks);
            S.n_hooks--;
            return;
        }
    }
}

void bgc_run_frame_hooks(void) {
    for (int i = 0; i < S.n_hooks; i++) S.hooks[i].fn(S.hooks[i].ud);
    bgc_rt_error_flush();                    /* un error de modulo que nadie trato (ONERROR) es fatal: nunca pasa en silencio */
}

/* ---- dispatcher (copia fiel de instance_go_all) ------------------------------------- */

void    bgc_quit(int64_t code)   { S.must_exit = 1; S.exit_value = code; }
int     bgc_quit_requested(void) { return S.must_exit; }
int     bgc_frame_completed(void){ return S.frame_completed; }
void    bgc_get_stats(bgc_stats *out) { if (out) *out = S.stats; }

/* Runs instances until a frame is complete (frame hooks included). Returns 0 when there is nothing left to run or
   bgc_quit() was called */
static inline int run_frame(void) {
    while (S.first) {
        S.frame_completed = 0;
        S.iter = S.by_prio[(S.iter_pos = S.max_prio) + PRIO_BIAS];
        bgc_instance *i = next_by_prio();
        int64_t i_count = 0;
        S.stats.passes++;

        while (i) {
            /* Por adelantado, los datos de la siguiente: con miles de procesos, el recorrido lo limita la memoria */
            bgc_instance *n = S.iter;
            if (n) {
                __builtin_prefetch(n->h, 1);
                __builtin_prefetch(n->render);
                __builtin_prefetch(n->_next_prio);
            }
            if (i->h->frame_percent < 100) {
                int64_t status = i->h->status;
                if (status == BGC_STATUS_RUNNING) {
                    if (i->_scan_dirty) { i->_scan_type = 0; i->_scan_last = 0; i->_scan_state = 0; i->_scan_dirty = 0; }  /* GET_ID empieza de nuevo */
                    if (i->collider && bgc__render_pre_exec_hook) bgc__render_pre_exec_hook(i);
                    if (i->on_pre_exec) i->on_pre_exec(i);
                } else if (status & ~(int64_t)(BGC_STATUS_KILLED | BGC_STATUS_DEAD)) {
                    i = next_by_prio();           /* SLEEPING/FROZEN/WAITING/PAUSED: se salta */
                    continue;
                }
                /* KILLED o DEAD: se ejecuta sin on_pre_exec */
                run_instance(i);                  /* puede destruir cualquier instancia, tambien i */
                i_count++; S.stats.execs++;
                if (S.must_exit) return 0;
            }
            i = next_by_prio();
        }

        if (!i_count) {                           /* frame completo */
            S.frame_completed = 1;
            S.stats.frames++;
            for (bgc_instance *o = S.first; o; o = o->_next) {
                if (o->_next) { __builtin_prefetch(o->_next->h, 1); __builtin_prefetch(o->_next->_next); }
                int64_t st = o->h->saved_status = o->h->status;
                if (st == BGC_STATUS_DEAD || st == BGC_STATUS_KILLED || st == BGC_STATUS_RUNNING)
                    o->h->frame_percent -= 100;
                if (o->_last_priority != o->h->priority) {
                    prio_remove(o);
                    prio_add(o, o->h->priority);
                    o->h->saved_priority = o->h->priority;
                }
            }
            if (!S.first) break;
            bgc_run_frame_hooks();
            S.frame_completed = 0;
            return !S.must_exit;
        }
    }
    return 0;
}

#ifdef __EMSCRIPTEN__
/* The browser draws and reads the input only when the program returns to it: one call per screen refresh */
static void web_frame(void) {
    if (bgc__web_frame_due > emscripten_get_now()) return;   /* the program asks for fewer frames than the screen */
    if (!run_frame()) {
        emscripten_cancel_main_loop();
        exit((int)S.exit_value);
    }
}
#endif

int64_t bgc_run(void) {
    if (!S.ready) { bgc__set_error("bgc_run: core no inicializado"); return -1; }
    S.must_exit = 0;
#ifdef __EMSCRIPTEN__
    if (S.first) emscripten_set_main_loop(web_frame, 0, 1);  /* does not return: web_frame ends the program */
#else
    while (run_frame()) ;
#endif
    return S.exit_value;
}
