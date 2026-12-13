#ifndef BTLSOUND_H
#define BTLSOUND_H

#include "Utils.h"
#include "Battle/btlPacket.h"

/* BTLSOUND_PACKET_SKILLSE work flag: skip the skill/%03X.se request at init. The update requests it if
 * cdvd is still NULL. */
#define BTLSOUND_SKILLSE_DEFER_REQUEST (1 << 0) // 0x01

typedef struct HCdvd HCdvd;
typedef struct BtlPacket BtlPacket;

typedef enum
{
    BTLSOUND_PACKET_BANKLOAD = 0x803, /* module 8 (BtlPacketModule has no name for it) */
    BTLSOUND_PACKET_CUE = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_SOUND, 1),
    BTLSOUND_PACKET_CHANNELCUE = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_SOUND, 2),
    BTLSOUND_PACKET_SKILLSE = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_SOUND, 3),
    BTLSOUND_PACKET_DYNAMIC_CUE = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_SOUND, 4), /* starts HSND_BANK_DYNAMIC sequence 0 or 1 at once (cast/hit cues, also the wheel motion); a throttled sequence 1 is dropped, not queued */
    BTLSOUND_PACKET_STREAM = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_SOUND, 5),
    BTLSOUND_PACKET_STREAMCUE = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_SOUND, 7),
    BTLSOUND_PACKET_UNITCUE = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_SOUND, 8),
    BTLSOUND_PACKET_SETCUEFLAG20 = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_SOUND, 9),
    BTLSOUND_PACKET_CLEARCUEFLAG20 = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_SOUND, 0xa)
} BtlSoundPacket;

// 16 bytes
typedef struct BtlSoundPacketSkillSE
{
    u32 timer;   // 0x00
    u16 skillId; // 0x04
    u16 state;   // 0x06
    HCdvd* cdvd; // 0x08
    u16 flags;   // 0x0c
} BtlSoundPacketSkillSE;

void btlSoundPlayBgm(void);

BtlPacket* btlSoundCreateStreamPacket(u16 channel, const char* streamName);
BtlPacket* btlSoundCreateSetCueFlag20Packet(BtlUnit* unit);
BtlPacket* btlSoundCreateClearCueFlag20Packet(BtlUnit* unit);

#endif