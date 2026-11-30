/* Host stand-in for libnds' <nds.h>, only what retail/arm9/source/nitrofs.c names.
 * The fixed DS addresses below are used only by nitroFSInit (the GBA-slot /
 * in-RAM path), which the fuzz harness never calls. */
#ifndef MAYHEM_STUB_NDS_H
#define MAYHEM_STUB_NDS_H
#include <nds/ndstypes.h>
#include <nds/system.h>
typedef volatile uint16_t vuint16;
#define GBAROM ((u16 *)0x08000000)
typedef struct { char gameTitle[12]; char gameCode[4]; u16 headerCRC16; } tNDSHeader;
#define __NDSHeader ((tNDSHeader *)0x02FFFE00)
#endif
