#ifndef MAYHEM_STUB_NDS_SYSTEM_H
#define MAYHEM_STUB_NDS_SYSTEM_H
#include <nds/ndstypes.h>
static inline bool isDSiMode(void) { return false; }
#define REG_SCFG_EXT 0
#define BUS_OWNER_ARM9 1
static inline void sysSetCartOwner(int owner) { (void)owner; }
#endif
