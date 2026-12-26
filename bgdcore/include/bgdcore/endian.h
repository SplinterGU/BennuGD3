/*
 * libbgdcore - endianness y conversion de datos binarios.
 *
 * Los ficheros de datos de Bennu (FPG, MAP, DCB...) son siempre little-endian. En hosts big-endian hay que
 * intercambiar bytes al leer/escribir. Derivado de bgdapps/include/arrange.h de BGD2 (con deteccion por compilador).
 */
#ifndef BGDCORE_ENDIAN_H
#define BGDCORE_ENDIAN_H

#include <stdint.h>
#include <string.h>
#include <bgdcore/export.h>

#define BGC_LIL_ENDIAN 1234
#define BGC_BIG_ENDIAN 4321

#if defined(BGC_FORCE_BIG_ENDIAN)          /* solo para tests: simula un host big-endian */
#  define BGC_BYTEORDER BGC_BIG_ENDIAN
#elif defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
#  define BGC_BYTEORDER BGC_BIG_ENDIAN
#elif defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
#  define BGC_BYTEORDER BGC_LIL_ENDIAN
#elif defined(__hppa__) || defined(__m68k__) || defined(mc68000) || defined(_M_M68K) || \
      (defined(__MIPS__) && defined(__MISPEB__)) || defined(__ppc__) || defined(__POWERPC__) || \
      defined(_M_PPC) || defined(__sparc__) || defined(__lv2ppu__)
#  define BGC_BYTEORDER BGC_BIG_ENDIAN
#else
#  define BGC_BYTEORDER BGC_LIL_ENDIAN
#endif

BGC_BEGIN_DECLS

/* Intercambian los bytes del valor apuntado (acceso no alineado seguro). */
static inline void bgc_swap16(void *p) { uint16_t v; memcpy(&v, p, 2); v = (uint16_t)((v << 8) | (v >> 8)); memcpy(p, &v, 2); }
static inline void bgc_swap32(void *p) {
    uint32_t v; memcpy(&v, p, 4);
    v = (v << 24) | ((v << 8) & UINT32_C(0x00FF0000)) | ((v >> 8) & UINT32_C(0x0000FF00)) | (v >> 24);
    memcpy(p, &v, 4);
}
static inline void bgc_swap64(void *p) {
    uint64_t v; memcpy(&v, p, 8);
    v = (v << 56) | ((v << 40) & UINT64_C(0x00FF000000000000)) | ((v << 24) & UINT64_C(0x0000FF0000000000)) |
        ((v << 8)  & UINT64_C(0x000000FF00000000)) | ((v >> 8)  & UINT64_C(0x00000000FF000000)) |
        ((v >> 24) & UINT64_C(0x0000000000FF0000)) | ((v >> 40) & UINT64_C(0x000000000000FF00)) | (v >> 56);
    memcpy(p, &v, 8);
}

/* "Arrange": pasan entre el formato de fichero (little-endian) y el del host. No hacen nada en hosts LE. */
#if BGC_BYTEORDER == BGC_LIL_ENDIAN
#  define BGC_ARRANGE_WORD(x)       ((void)(x))
#  define BGC_ARRANGE_DWORD(x)      ((void)(x))
#  define BGC_ARRANGE_QWORD(x)      ((void)(x))
#  define BGC_ARRANGE_WORDS(x, c)   ((void)(x), (void)(c))
#  define BGC_ARRANGE_DWORDS(x, c)  ((void)(x), (void)(c))
#  define BGC_ARRANGE_QWORDS(x, c)  ((void)(x), (void)(c))
#else
#  define BGC_ARRANGE_WORD(x)       bgc_swap16((void *)(x))
#  define BGC_ARRANGE_DWORD(x)      bgc_swap32((void *)(x))
#  define BGC_ARRANGE_QWORD(x)      bgc_swap64((void *)(x))
#  define BGC_ARRANGE_WORDS(x, c)   do { unsigned char *p_ = (unsigned char *)(void *)(x); int n_ = (int)(c); \
                                        for (; n_ > 0; --n_, p_ += 2) bgc_swap16(p_); } while (0)
#  define BGC_ARRANGE_DWORDS(x, c)  do { unsigned char *p_ = (unsigned char *)(void *)(x); int n_ = (int)(c); \
                                        for (; n_ > 0; --n_, p_ += 4) bgc_swap32(p_); } while (0)
#  define BGC_ARRANGE_QWORDS(x, c)  do { unsigned char *p_ = (unsigned char *)(void *)(x); int n_ = (int)(c); \
                                        for (; n_ > 0; --n_, p_ += 8) bgc_swap64(p_); } while (0)
#endif

BGC_END_DECLS

#endif
