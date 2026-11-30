/* Host stand-in for libnds' <nds/ndstypes.h>: just the integer typedefs and
 * attribute macros the hardware-independent parsers use. Lets the FAT driver,
 * LZ decoders and NitroFS reader compile on x86_64 for fuzzing. */
#ifndef MAYHEM_STUB_NDSTYPES_H
#define MAYHEM_STUB_NDSTYPES_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
typedef uint8_t u8;   typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef int8_t s8;    typedef int16_t s16;  typedef int32_t s32;  typedef int64_t s64;
typedef volatile u8 vu8; typedef volatile u16 vu16; typedef volatile u32 vu32; typedef volatile u64 vu64;
typedef volatile s8 vs8; typedef volatile s16 vs16; typedef volatile s32 vs32; typedef volatile s64 vs64;
typedef u32 sec_t;
#ifndef BIT
#define BIT(n) (1u << (n))
#endif
#ifndef PACKED
#define PACKED __attribute__((packed))
#endif
#define ITCM_CODE
#define ITCM_DATA
#define DTCM_DATA
#define DTCM_BSS
#endif
