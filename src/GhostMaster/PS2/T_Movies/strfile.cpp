// strfile.cpp -- the file of a film, which the sound's server loads. From Sony's sample code

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "SoundMgr.h"

static int nonBlockReadReq = 0;
static StrFile infile;

/*
================
strFileOpen

Opens a file. Without a device in front of its name it is on the development computer. BUG: it is always said to be there.
================
*/
int strFileOpen(char *filename)
{
    char *body;
    char fn[256];
    char devname[64];

    printf("open file! %s\n", filename);

    body = index(filename, ':');

    if (body) {
        int dlen;

        dlen = body - filename;
        strncpy(devname, filename, dlen);
        devname[dlen] = 0;

        body += 1;

        if (strcmp(devname, "cdrom0") == 0) {
            int i;
            int len;
            char *tail;

            len = strlen(body);

            infile.isOnCD = 1;

            printf("cd or dvd\n");

            for (i = 0; i < len; i++) {
                if (body[i] == '/') {
                    body[i] = '\\';
                }

                body[i] = toupper(body[i]);
            }

            tail = index(filename, ';') ? (char *) "" : (char *) ";1";

            sprintf(fn, "%s%s", body, tail);
        } else {
            infile.isOnCD = 0;
            sprintf(fn, "%s:%s", devname, body);
        }
    } else {
        strcpy(devname, "host0");
        infile.isOnCD = 0;
        sprintf(fn, "%s:%s", devname, filename);
    }

    printf("file: %s\n", fn);

    SOUND_CreateFileInfo(0, fn, 0);
    SOUND_FlushIOPCommand(0);

    nonBlockReadReq = 0;
    return 1;
}

/*
================
MS6_SeekToStartOfFile

The next read starts at the beginning again.
================
*/
void MS6_SeekToStartOfFile()
{
    nonBlockReadReq = 0;
}

/*
================
strFileClose

Closes the file.
================
*/
int strFileClose()
{
    SOUND_FreeFileID(0);
    SOUND_CloseStreamBuffer(0);
    SOUND_FlushIOPCommand(0);

    return 1;
}

int reqmade = 0;
int LastSize = 0;

/*
================
jpwait

Waits until the server wants to load something.
================
*/
void jpwait()
{
    int a;

    printf("do I ever get here?!\n");
    a = SOUND_GetLoadRequest();
    while (a == -1) {
        a = SOUND_GetLoadRequest();
        while (!SOUND_CheckForUpdate()) {
        }
        SOUND_FlushIOPCommand(1);
    }
}

/*
================
strFileRead

Reads the next piece of the file. The first time it waits for it. Later it returns 0 while the piece isn't there yet, and asks the server for it once.
================
*/
int strFileRead(void *buff, int size)
{
    int loadsize = 0;
    SOUND_FASTLOAD_INFO FastLoadInfo;

    if (nonBlockReadReq == 0) {
        SOUND_AllocateStreamBuffer(0, 0x5010, size);
        SOUND_LoadFile(SOUND_DEST_EE, 0, 0, (u_int) buff);
        SOUND_FlushIOPCommand(0);
        SOUND_SetWaitUpdate();

        LastSize = 0;
        while (loadsize != size) {
            SOUND_GetFastLoadInfo(&FastLoadInfo);

            if (FastLoadInfo.Counter == 1) {
                loadsize = FastLoadInfo.TotalSize;
            }
        }
        SOUND_SetFastLoadNext(0);

        nonBlockReadReq = 1;
        LastSize = FastLoadInfo.TotalSize;
        reqmade = 0;
        return loadsize;
    }

    SOUND_GetFastLoadInfo(&FastLoadInfo);

    if (FastLoadInfo.TotalSize != LastSize) {
        loadsize = FastLoadInfo.LoadSize;
        LastSize = FastLoadInfo.TotalSize;
        reqmade = 0;
    } else {
        if (SOUND_CheckForUpdate()) {
            if (reqmade == 0) {
                SOUND_ModifyEETransferAddress(0, (u_int) buff);
                reqmade = 1;
                SOUND_SetFastLoadNext(0);
            }
            SOUND_GetLoadRequest();

            SOUND_FlushIOPCommand(1);
        }
    }

    return loadsize;
}
