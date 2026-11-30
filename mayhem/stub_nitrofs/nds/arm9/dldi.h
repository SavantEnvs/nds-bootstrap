#ifndef MAYHEM_STUB_DLDI_H
#define MAYHEM_STUB_DLDI_H
#include <nds/ndstypes.h>
#ifndef FEATURE_SLOT_GBA
#define FEATURE_SLOT_GBA 0x00000010
#endif
typedef struct { u32 ioType; u32 features; } DISC_INTERFACE_STUB;
typedef struct { DISC_INTERFACE_STUB ioInterface; } DLDI_INTERFACE;
#define io_dldi_data ((DLDI_INTERFACE *)0)
#endif
