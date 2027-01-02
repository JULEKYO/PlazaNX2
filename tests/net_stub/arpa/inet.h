#ifndef PLZ_STUB_INET_H
#define PLZ_STUB_INET_H
#include <stdint.h>
static inline uint32_t stub_swap32(uint32_t v) { return v >> 24 | (v >> 8 & 0xff00) | (v << 8 & 0xff0000) | v << 24; }
#define ntohl stub_swap32
#define htons(v) ((uint16_t)((uint16_t)(v) >> 8 | (uint16_t)(v) << 8))
#endif
