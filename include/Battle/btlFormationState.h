#ifndef BTL_FORMATION_STATE_H
#define BTL_FORMATION_STATE_H

#include "Utils.h"

struct MdlEffectRoot;
// Placement dispatch at 0x00696490. Slots 5 and 6 are null in the retail table;
// the entry update groups 6 with the unit-following modes.
typedef enum
{
    BTLFORMATION_PLACE_AROUND_UNIT = 0,
    BTLFORMATION_PLACE_HELPER_SLOT_1 = 1,
    BTLFORMATION_PLACE_AROUND_OWN_SIDE = 2,
    BTLFORMATION_PLACE_AROUND_OPPOSING_SIDE = 3,
    BTLFORMATION_PLACE_AROUND_ALL_UNITS = 4,
    BTLFORMATION_PLACE_HELPER_SLOT_7 = 7,
    BTLFORMATION_PLACE_WEAPON_HELPER_1_SLOT_8 = 8,
    BTLFORMATION_PLACE_WEAPON_HELPER_0_SLOT_9 = 9,
    BTLFORMATION_PLACE_WEAPON_HELPER_1_SLOT_10 = 10,
    BTLFORMATION_PLACE_WEAPON_HELPER_0_SLOT_11 = 11,
    BTLFORMATION_PLACE_CLEAR_VECTOR = 12,
} BtlFormationPlaceType;

/* 0x10 bytes. Timing and kind of one effect entry, handed to the per-kind placement routines. */
struct BtlFormationEffectParams {
    u8 type;                   /* 0x00. BtlFormationPlaceType */
    u8 pad01[3];
    u16 jointIndex;            /* 0x04. Joint of the unit's model (or weapon) the effect follows */
    u16 placeHalfChance;                /* 0x06. 0: placed every frame; nonzero: re-placed only when the packet's one-time roll is 50 or more and no placement flag 0x1e is set (btlFormationUpdateEntryEffects) */ // Provisional name: whether an entry that is not re-placed is hidden or left at its spawn position
    u32 startFrame;            /* 0x08. The entry starts once the packet's counter passes it */
    u8 pad0c[4];
};
typedef struct BtlFormationEffectParams BtlFormationEffectParams;

/* BtlFormationResourceEntry.kind */
typedef enum
{
    BTLFORMATION_ENTRY_NONOWNING = 0xfd, /* the entry borrows an effect it does not own (btlFormationDrawEntries skips it) */
    BTLFORMATION_ENTRY_ABSENT = 0xfe,    /* no effect */
    BTLFORMATION_ENTRY_REFERENCE = 0xff  /* the effect tree of another entry is cloned */
} BtlFormationEntryKind;

struct BtlFormationResourceEntry {
    u8 kind;                    /* See BtlFormationEntryKind: FE absent, FF reference, FD non-owning */
    u8 pad01[3];
    union { /* tagged: kind */
        u32 offset;                   /* file-relative offset of the effect data in the formation record, until btlFormationCopyRecord resolves it */
        u32 reference;                /* kind FF: block << 5 | entry of the entry whose effect tree is cloned */
        struct MdlEffectRoot* effect; /* the effect tree btlFormationCopyRecord built from either */
    } resource;
    BtlFormationEffectParams params; /* 0x08 */
};
typedef struct BtlFormationResourceEntry BtlFormationResourceEntry;

struct BtlFormationResourceBlock {
    u8 pad00[8];
    u32 unk08;
    u32 duration;
    u16 entryCount;
    u8 pad12[2];
    u32 unk14;
    u8 pad18[4];
    BtlFormationResourceEntry entries[31];
    u8 pad304[0x10];
};
typedef struct BtlFormationResourceBlock BtlFormationResourceBlock;

/* The placement work keeps a pointer 8 bytes into a block of BtlFormationState. */
typedef struct BtlFormationList {
  u32 unk_00;                 // 0x00
  u32 duration;               // 0x04
  u16 count;                  // 0x08. Entries in use
  u16 pad_000a;               // 0x0a. Zero in all 138 lists of the 69 BED files
  u32 unk_000c;               // 0x0c. Read through BtlFormationResourceBlock.unk14
  u8 fadeMode;                // 0x10. Nonzero: effects fade in with the unit's reach; 1 uses the source unit
  u8 pad_0011[3];
  BtlFormationResourceEntry entries[31]; // 0x14
  u8 unused02fc[0x18]; // 0x2fc. BED file data (the 32nd entry slot {0xfe, 0 x15} and 8 zero bytes in all 138 lists), never read: the entry loops stop at entryCount
} BtlFormationList;
typedef char BtlFormationListSizeCheck[(sizeof(BtlFormationList) == 0x314) ? 1 : -1];
/* Loaded formation resource (0x638 bytes): two 0x314-byte effect blocks, then the load flags
 * (2: effects instantiated, 8: reload on the first extra reference), the reference count and the
 * address of the file the blocks were copied from. btlFormationCopyRecord copies the first 0x630 bytes.
 * Each list starts at block +8: u16 count at list +8, entries at list +0x14 (stride 0x18). FE skips an
 * entry; FF clones an already built entry (unchecked reference at +4); otherwise +4 changes from a BED
 * offset to a built effect pointer. Across 512 skill BEDs all 879 counted entries are kind 7 (0..4 per list). */
typedef struct BtlFormationState {
  union { /* tagged: flags */
    BtlFormationResourceBlock blocks[2];  // 0x00
    struct {
      char magic[8];                      // 0x00. "BED400\0\0" in all 69 BED files; copied with the file head
      BtlFormationList lists[2];          // 0x08. The same bytes, seen from their timing words
    };
  };
  u16 flags;                  // 0x630
  u16 counter;                // 0x632
  void* value;                // 0x634. Source formation file
} BtlFormationState;

#endif
