#ifndef H_CDVD_H
#define H_CDVD_H

#include "Utils.h"
#include "rw/std/stddef.h"

#include "cri_adxf.h"

#define HCDVD_FILENORMAL  0
#define HCDVD_FILEARCHIVE 1 // Archive mode, supplied by the caller (not detected from the file suffix): used for padding and parsing. .PAC, .PAK, .BIN and .FPC files, and the extensionless lmap/lmap_dat and btleff.bin; itemtbl.bin is read in normal mode


typedef enum HCdvdReadState
{
    HCDVD_READ_QUEUED = 0,
    HCDVD_READ_OPENED = 1,
    HCDVD_READ_IN_PROGRESS = 2,
    HCDVD_READ_FINALIZING = 3,
    HCDVD_READ_COMPLETE = 4
} HCdvdReadState;

/* What func_0053db90 (the ADXF read poll) returns and how H_Cdvd_Read answers it: 3 = the read finished (the request moves to HCDVD_READ_FINALIZING),
 * 4 = requeue (close the file and put the request back to HCDVD_READ_QUEUED). These are poll codes, not request states, although the values coincide
 * with HCDVD_READ_FINALIZING / HCDVD_READ_COMPLETE. */
typedef enum HCdvdAdxfPollResult
{
    HCDVD_ADXF_POLL_FINISH = 3,
    HCDVD_ADXF_POLL_REQUEUE = 4
} HCdvdAdxfPollResult;
typedef struct HCdvd HCdvd;

/* No separate disc request: the file comes from the archive. Retail stores 1 at 001b2b04. */
#define HCDVD_REQUEST_ARCHIVE ((HCdvd*)1)

// 868 bytes
/* The archive parser and cache use this suffix, not the list node address. */
typedef struct HCdvdRequest
{
    u32 hasExternalMemory;          // 0x000
    u32 readState;                  // 0x004. See HCdvdReadState
    char path[256];                 // 0x008
    void* fileMemory;               // 0x108. 64-byte aligned loaded file buffer
    void* unalignedFileMemory;      // 0x10c. Allocation to pass to RwFree
    u32 fileSize;                   // 0x110. Exact file size in bytes
    u8 unused011c[8];                  // 0x114
    u32 readByteSize;               // 0x11c. Exact byte size reported by ADXFS
    u8 unused0128[0x28];               // 0x120
    u32 fileMode;                   // 0x148. See HCDVD_FILE*
    ADXF adxf;                      // 0x14c
    char fileName[256];             // 0x150
    char dir[256];                  // 0x250
    s16 cacheCandidateCount;           // 0x350
    s16 refCount;                   // 0x352
    s16 pendingDestroyCount;        // 0x354
    s16 readPollCount;              // 0x356
    u8 unused0360[4];                  // 0x358
} HCdvdRequest;

struct HCdvd
{
    HCdvd* prev;                    // 0x000
    HCdvd* next;                    // 0x004
    HCdvdRequest request;           // 0x008
};
typedef char HCdvdLayout[sizeof(HCdvd) == 0x364 && offsetof(HCdvd, request) == 8 &&
    offsetof(HCdvd, request.fileMemory) == 0x110 && offsetof(HCdvd, request.cacheCandidateCount) == 0x358 ? 1 : -1];

// 256 bytes. Header for an entry in an archive-mode file (HCDVD_FILEARCHIVE: the caller's mode, not the file suffix)
typedef struct ArchiveEntryHeader
{
    char fileName[252]; // 0x00
    u32 fileSize;       // 0xfc. Size in bytes
} ArchiveEntryHeader;

// 148 bytes
typedef struct HCdvdCache
{
    u32 isValid;      // 0x00
    void* ownerKey;  // 0x04. Identity key of the owner, kept as void*: the request pointer for archive entries, but the raw archive base is also used as a key (h_cutin.c removes entries via fileMemory, not the request address)
    char path[128];   // 0x08
    void* fileMemory; // 0x88
    u32 fileSize;     // 0x8c
    u32 fileOffset;   // 0x90
} HCdvdCache;

void H_Cdvd_Noop();
void H_Cdvd_Init();
/* Set after archive file system setup (H_Cdvd_InitFileSystems); K_VPad_DumpImageToHost clears it around the host write. */
extern u32 gHCdvdArchiveFsSetupFlag;
void H_Cdvd_Read(void);

u32 H_Cdvd_FileExists(const char* path);
HCdvd* H_Cdvd_Request(const char* path, u32 fileMode);
u32 H_Cdvd_Destroy(HCdvd* cdvd);
void H_Cdvd_BuildPathUppercase(const char* src, char* dst);
s32 H_Cdvd_BuildVolumePaths(const char* path, char* fileNameDst, char* dirDst);
void H_Cdvd_NormalizePath(const char* src, char* dst);
u32 H_Cdvd_IsFileLoaded(HCdvd* cdvd);
void* H_Cdvd_ArchiveGetFile(HCdvd* cdvd, s32 fileIdx, u32* fileSize);
void* H_Cdvd_CacheFindFile(const char* path, u32* fileSize);
void H_Cdvd_ReadSync(HCdvd* cdvd);
void H_Cdvd_CacheAdd(void* requestData, void* fileMemory, u32 fileSize, const char* path);
void H_Cdvd_CacheRemove(void* requestData);
void H_Cdvd_SplitPath(const char* path, char* fileNameDst, char* dirDst);
void H_Cdvd_SelectDirectory(const char* dir);
s32 H_Cdvd_StreamAttachCacheEntry(void* unused, void* slot, uintptr_t pathOrMode);
u32 H_Cdvd_StreamReadChunk(void* slot, void* dst, u32 size);
void H_Cdvd_StreamSeek(void* result, void* slotData, u32 amount, s32 mode);
void H_Cdvd_StreamContextFree(void* context);
s32 H_Cdvd_IsCached(void* unused, const char* path);
void* H_Cdvd_CreateArchiveFileSystem(s32 count, void* slotSource, s32 slotStride,
                     void* prefix, void* name);
void H_Cdvd_InitFileSystems(void);
void H_Cdvd_ParseArchive(HCdvdRequest* request);
void H_Cdvd_CacheAddEntry(HCdvdRequest* requestData, void* fileMemory, u32 fileSize,
                   const char* path);
const char* H_Cdvd_ArchiveEntryName(HCdvd* cdvd, s32 entryIndex);
void H_Cdvd_StartPlayback(void* handle, const char* path, s32 synchronous);
void H_Cdvd_StartAfsLoad(s32 partitionId, const char* path, s32 flags, void* partitionInfo);
/* CRI AFS partition load and status. The caller supplies the partition info storage. */
s32 func_0053b868(s32 partitionId, const char* name, const char* table, void* partitionInfo);
s32 func_0053c268(s32 partitionId);
void H_Cdvd_StreamOpenByPath(void* handle, const char* path);
void H_Cdvd_StreamOpenHandle(void* handle, const char* path);
void H_Cdvd_CacheAddArchiveEntries(const char* pathPrefix, const void* archiveData);
void H_Cdvd_HddFileIsEofStub(void);
/* The `flags` of H_Cdvd_HddFileOpen (the 'hdd:' file system's open callback maps them to the PS2 open flags). The mapping onto the PS2 fio flags (O_RDONLY 1, O_WRONLY 2, O_CREAT 0x200, O_TRUNC 0x400) is read in the function; no caller names the bits.
 * Names and evidence: the w6-sys enum proposals and their review (docs/notes/recovery-inventory-64.md). */
#define RTFS_OPEN_READ        0x1 /* PS2 open flag 1; both read and write bits give 3 */
#define RTFS_OPEN_WRITE       0x2 /* PS2 open flag 2 */
#define RTFS_OPEN_CREATE      0x4 /* adds 0x200 (create) */
#define RTFS_OPEN_NO_TRUNCATE 0x8 /* a write open without it adds 0x400 (truncate) */
s32 H_Cdvd_HddFileOpen(void* unused, void* slot, const char* path, u32 flags);
void H_Cdvd_HddFileClose(void* slot);
s32 H_Cdvd_SlotRead(void* slot, void* dst, u32 size);
s32 H_Cdvd_SlotWrite(void* slot, void* dst, u32 size);
void H_Cdvd_SlotSeek(void* result, void* slot, s32 amount, s32 mode);
s32 H_Cdvd_HddFileExists(void* unused, const char* path);
void* H_Cdvd_FileContextSlot(void* contextData, u32 index);
void H_Cdvd_FileContextFree(void* context);
void* H_Cdvd_CreateHddFileSystem(s32 count, void* slotSource, s32 slotStride,
                    void* prefix, void* name);

#endif