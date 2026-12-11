#ifndef EVT_MT_EVTMOVIE_H
#define EVT_MT_EVTMOVIE_H

#include "type.h"
#include "Event/mt_evtMessage.h"

typedef struct EvtSceneSource EvtSceneSource;

/* Polygon-movie file: a 0x20-byte header, then 0x10-byte section records. */
typedef struct EvtMovieSection
{
    s32 code;   // 0x00
    s32 elementSize; // 0x04. Size of ONE element of the section; a blob section (BMD message, TMX ...) has count 1 and the blob size here
    s32 count;  // 0x08
    s32 offset; // 0x0c. From the start of the file
} EvtMovieSection;

typedef struct EvtMovieFile
{
    u8 image[0x10];             // 0x00. Section offsets count from the start of the file
    s32 recordCount;            // 0x10
    s32 format;                 // 0x14: 4 selects the packed record table of the scene file
    u8 pad18[0x08];
    EvtMovieSection records[1]; // 0x20
} EvtMovieFile;

// Allocates and clears the scene source (the polygon-movie work block).
EvtSceneSource* evtSceneSourceCreate(void);

// Binds the section tables of a polygon movie's primary, secondary and overlay files to the scene source
// (evtSceneSourceCreate allocates it). Returns NULL when there is no primary file.
EvtSceneSource* evtSceneSourceBind(EvtMessageWindow* messageWindow, EvtSceneSource* source, EvtMovieFile* pm1, EvtMovieFile* pm2, EvtMovieFile* pm3);

// Builds the paths of the three movie files and of the archive that holds them for an event part.
void evtPMBuildFilePaths(int eventNo, int partNo, char* pm1Path, char* pm2Path, char* pm3Path, char* pakPath);

// Fresh copies of the default polygon-movie tables, used when a movie has no file of its own: the first and third table
// are 0x20 bytes, the second 0x54 bytes. Each allocates the block, stores it through the argument and returns it.
EvtMovieFile* evtPMCreateDefaultPm1(EvtMovieFile** outBlock);
EvtMovieFile* evtPMCreateDefaultPm2(EvtMovieFile** outBlock);
EvtMovieFile* evtPMCreateDefaultPm3(EvtMovieFile** outBlock);

#endif
