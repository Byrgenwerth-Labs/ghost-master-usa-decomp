// sound.cpp -- MultiStream, Sony's sound library: the side that runs on the main processor. It packs commands for the program on the I/O processor and
// keeps a copy of what that one reports

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "CameraMgr.h"
#include "List.h"
#include "SoundMgr.h"
#include "MiniFindpath.h"

static int IOP_Cnt = 0;
static u_int SOUND_CurrentMSUpdate = 0;
static volatile int SOUND_TransFlag[1] = { 0 };    // volatile: SOUND_JP clears it, which the library calls in an interrupt
static u_int SOUND_MCCore0 = 0;
static u_int SOUND_MCCore1 = 0;
static u_int SOUND_MCPitch = 0;
static u_int SOUND_MCStatus = 0;
static int SOUND_IOPThreadPriority = 40;
static int SOUND_STEREO_READY_FLAG = 0;
static int SOUND_CD_STATUS = 0;
static u_int SOUND_SPU_ADDR = 20496;
static u_int SOUND_IOP_ADDR = 0;
static u_int SOUND_EE_ADDR = 0;
static int SOUND_STREAM_CD_ACCESS = 0;
static int SOUND_STREAM_CD_ACCESS_CHAN = 0;
static int SOUND_IOP_REQUEST_LOAD = -1;
static int SOUND_IOP_COUNTER = 0;
static short SOUND_STREAM_SPU_PITCH[48] = { 0 };
static unsigned short SOUND_STREAM_PRIORITY[48] = { 0 };
static unsigned char SOUND_StreamType[48] = { 0 };
static unsigned int SOUND_SFXID[48] = { 0 };
static unsigned int SOUND_IOPInitialBufferSizes[48] = { 0 };
static unsigned int SOUND_IOPCurrentBufferSizes[48] = { 0 };
static unsigned int SOUND_SPUBufferSizes[48] = { 0 };
static u_int SOUND_IOP_DATA_ADDRESS = 0;
static u_int SOUND_IOP_DATA_CHECK = 0;
static unsigned int SOUND_EffectBuffer[2] = { 2097151, 1966079 };
static unsigned int SOUND_CurrentReverb[2] = { 0 };
static unsigned int SOUND_CurrentReverbAddr[2] = { 0 };
static unsigned int SOUND_CurrentReverbSize[2] = { 0 };
static unsigned int ReverbSizes[10] = { 0, 9920, 8000, 18496, 28640, 44512, 63168, 98368, 98368, 15360 };
static u_char SOUND_CD_ERROR = 0;
static u_char SOUND_CD_IERROR = 0;
static u_char SOUND_CD_STAT = 0;
static u_int SOUND_FILE_LSN = 0;
static u_int SOUND_FILE_SIZE = 0;
static int SOUND_FILE_SOURCE = 0;
static int SOUND_FILE_COUNTER = 255;
static u_int SOUND_MAX_IOP_RAM = 0;
static u_int SOUND_IOP_LOAD_TYPE = 0;
static int SOUND_LastStream = 0;
static char SOUND_GETSTATUS_FLAG = 0;
static u_int SOUND_LAST_EE_TRAN_SIZE = 0;
static u_int SOUND_EE_TRAN_COUNT = 0;
static int SOUND_DTS_STATUS = 0;
static u_int SOUND_PCM_IOP_ADDR = 0;
static u_int SOUND_PCM_SIZE = 0;
static u_int SOUND_PCM_CURRENT_ADDR = 0;
static u_int SOUND_PCM_STATUS = 2;
static u_int SOUND_USER_TRANSFER_STATUS = 0;
static u_int SOUND_TempCounter = 39321;
static short SOUND_BufferFull = 0;
static int SOUND_LastCounter = 4660;
static u_char SOUND_SPUAddrSet = 0;
static u_char SOUND_EEAddrSet = 0;
static u_char SOUND_IOPAddrSet = 0;
unsigned char SOUND_SPUKeyStatus[48] = { 0 };
static char SOUND_SPU2StreamRef[48] = {
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
};
static short SOUND_VolL[48] = { 0 };
static short SOUND_VolR[48] = { 0 };
static unsigned int SOUND_SPU_MasterVol[48] = { 0 };
static unsigned int SOUND_SPU_NAX[48] = { 0 };
static short SOUND_MasterVolumeLeft[4] = { 4096, 4096, 4096, 4096 };
static short SOUND_MasterVolumeRight[4] = { 4096, 4096, 4096, 4096 };
static u_int SOUND_DataCounter = 0;
static int SOUND_Command = -1;
static u_int SOUND_COMMAND_COUNTER = 0;
static SOUND_RPCFunc SOUND_UserRPC_Callback = NULL;
static int SOUND_FastLoadInCallback = 0;
static volatile char SOUND_FLoad = 0;    // volatile: the thread of SOUND_FASTLOAD_RPC sets it
static int SOUND_SetFileIDCounter = 0;
static u_char SOUND_GetInfoCounter = 0;
static unsigned short senddata[1024];
unsigned short senddata2[1024];
static unsigned short IOPCommandData[1024];
static unsigned int sbuff2[512];
static int SOUND_StreamInit;
static int SOUND_STREAM_ID[48];
static char SOUND_STREAM_STATUS[48];
static char SOUND_STREAM_TYPE[48];
static unsigned char SOUND_STREAM_SPU_CHAN[48];
static char SOUND_STREAM_ACTIVE[48];
static char SOUND_STREAM_PLAY_HALF[48];
static unsigned short SOUND_STREAM_ENV[48];
static int SOUND_STREAM_SPU_ADDR[48];
static u_int SOUND_IOP_DATA_SIZE;
static unsigned int SOUND_IOP_DATA_SEEK[9];
static int SOUND_IOP_DATA_ID[9];
static unsigned int SOUND_IOP_DATA_LSN[9];
static unsigned int SOUND_IOP_DATA_PLAYSIZE[9];
static unsigned int SOUND_STREAM_IOP_BUFFER_ADDR[48];
static u_int SOUND_IOP_DATA_CHAIN_COUNT;
static u_int SOUND_IOP_DATA_CHAIN_POS;
static u_int SOUND_IOP_DATA_REMAIN;
static u_int SOUND_IOP_DATA_OFFSET;
static unsigned int SOUND_STREAM_WADDR[48];
static unsigned int SOUND_STREAM_POFFSET[48];
static unsigned int SOUND_STREAM_EE_SIZE[48];
static int SOUND_TempStream;
static unsigned int SOUND_MSUpdate[32];
static sceSifClientData jgCd;
static int SOUND_MasterL;
static int SOUND_MasterR;
volatile SOUND_FASTLOAD_INFO SOUND_FastLoad;    // volatile: a thread of its own writes it when the I/O processor calls SOUND_FASTLOAD_RPC
static sceSifQueueData SOUND_rpcqd;
static sceSifServeData SOUND_rpcsd;
static unsigned int SOUND_packet[16];
static unsigned int SOUND_rpcarg[64];
static char *SOUND_INTERNALStack;
static int SOUND_RPC_th;
int SOUND_did;
int permanentsize;
sceVu0FVECTOR ACC;
static u_short SOUND_MemAllocCounter;
static u_int SOUND_MemNextFree;
static u_int SOUND_MemAllocMax;

/*
================
SOUND_InitIOP

Resets the stream, channel and master volume state and binds the EE client to the IOP sound RPC server. Halts if binding fails.
================
*/
int SOUND_InitIOP()
{
    int i;

    SOUND_MSUpdate[0] = 0;

    SOUND_StreamInit = 0;
    SOUND_IOPThreadPriority = 40;
    SOUND_FastLoad.EEStatus = 0;
    SOUND_FastLoad.IOPStatus = 0;
    SOUND_SetFileIDCounter = 0;
    SOUND_GetInfoCounter = 0;

    SOUND_SPU_ADDR = 0x5010;

    for (i = 0; i < 48; i++) {
        SOUND_STREAM_STATUS[i] = 0;
        SOUND_STREAM_ACTIVE[i] = 0;
        SOUND_STREAM_TYPE[i] = 0;
        SOUND_SPUKeyStatus[i] = 0;
        SOUND_VolL[i] = 0;
        SOUND_VolR[i] = 0;
        SOUND_SPU_MasterVol[i] = 0;
        SOUND_SPU2StreamRef[i] = -1;
    }
    for (i = 0; i < 4; i++) {
        SOUND_MasterVolumeLeft[i] = 4096;
        SOUND_MasterVolumeRight[i] = 4096;
    }

    sceSifInitRpc(0);

    while (1) {
        if (sceSifBindRpc(&jgCd, 0x12345, 0) < 0) {
            scePrintf("error: sceSifBindRpc \n");
            while (1) {
            }
        }
        i = 10000;
        while (i--) {
        }
        if (jgCd.serve) {
            break;
        }
    }

    return 0;
}

/*
================
SOUND_JP

SIF RPC completion callback that copies the reply buffer returned by the IOP.
================
*/
void SOUND_JP(void *data)
{
    SOUND_CopyIOPBuffer();
}

/*
================
SOUND_SIFTransfer

Sends a command buffer to the IOP sound server over SIF RPC, using SOUND_JP as the completion callback.
================
*/
int SOUND_SIFTransfer(int command, int data, int flag)
{
    sceSifCallRpc(&jgCd, command, flag, (void *) data, 2048, sbuff2, 2048, SOUND_JP, NULL);
    return 0;
}

/*
================
SOUND_StartCommand

Opens a new IOP command packet if none is currently open, resetting the argument buffer.
================
*/
void SOUND_StartCommand(short command)
{
    if (SOUND_Command != -1) {
        scePrintf(">>>>> ERROR: SOUND_StartCommand\n");
        scePrintf("Previous command (%d) not completed\n", SOUND_Command);
        scePrintf("To complete a command, it must end with SOUND_EndCommand\n");
        return;
    }
    SOUND_DataCounter = 0;
    SOUND_Command = command;
}

/*
================
SOUND_EndCommand

Appends the open command and its arguments to the IOP send buffer, flushing the buffer first if there is no room left.
================
*/
void SOUND_EndCommand()
{
    int i;

    if (SOUND_Command == -1) {
        scePrintf(">>>>> ERROR: SOUND_EndCommand\n");
        scePrintf("This function is called before a SOUND_StartCommand has\n");
        scePrintf("been called. Exiting\n");
        return;
    }

    if (IOP_Cnt + SOUND_DataCounter + 3 >= 1024) {
        scePrintf("*** Function:SOUND_EndCommand - IOP Buffer full ***\n");

        SOUND_GETSTATUS_FLAG = 1;
        i = SOUND_CheckRPCStatus();
        while (i == 1) {
            i = SOUND_CheckRPCStatus();
        }
        i = SOUND_FlushIOPCommand(0);
        SOUND_GETSTATUS_FLAG = 0;
        if (i == -1) {
            SOUND_BufferFull = 1;
            scePrintf("SOUND_FlushIOPCommand busy. Could not flush\n");
            return;
        } else {
            scePrintf("SOUND_FlushIOPCommand called. Buffer now empty\n");
        }
    }

    SOUND_BufferFull = 0;
    senddata[IOP_Cnt + 2] = SOUND_Command;
    senddata[IOP_Cnt + 3] = SOUND_DataCounter;

    for (i = 0; i < SOUND_DataCounter; i++) {
        senddata[IOP_Cnt + 4 + i] = IOPCommandData[i];
    }

    IOP_Cnt += 2;
    IOP_Cnt += SOUND_DataCounter;
    SOUND_COMMAND_COUNTER++;
    SOUND_DataCounter = 0;
    SOUND_Command = -1;
}

/*
================
SOUND_AddData

Appends a 16-bit argument to the open IOP command packet unless the send buffer is full.
================
*/
void SOUND_AddData(short data)
{
    if (SOUND_BufferFull == 1) {
        scePrintf("Error: SOUND_AddData\n");
        scePrintf("RPC buffer full. Call SOUND_FlushIOPCommand\n");
        return;
    }
    IOPCommandData[SOUND_DataCounter++] = data;
}

/*
================
SOUND_AddLongData

Appends a 32-bit argument as two 16-bit halves, high word first, to the open IOP command packet unless the send buffer is full.
================
*/
void SOUND_AddLongData(u_int address)
{
    if (SOUND_BufferFull == 1) {
        scePrintf("Error: SOUND_AddLongData\n");
        scePrintf("RPC buffer full. Call SOUND_FlushIOPCommand\n");
        return;
    }
    IOPCommandData[SOUND_DataCounter++] = address >> 16;
    IOPCommandData[SOUND_DataCounter++] = address & 0xFFFF;
}

/*
================
SOUND_AddString

Appends a null-terminated string to the open IOP command packet and returns the 16-bit word count used, or 0 if the send buffer is full.
================
*/
int SOUND_AddString(const char *string)
{
    int i;
    char *ptr;

    if (SOUND_BufferFull == 1) {
        scePrintf("Error: SOUND_AddString\n");
        scePrintf("RPC buffer full. Call SOUND_FlushIOPCommand\n");
        return 0;
    }

    ptr = (char *) IOPCommandData;
    ptr += SOUND_DataCounter * 2;
    strcpy(ptr, string);
    i = strlen(string);
    ptr += i;
    *ptr = 0;
    i += 2;
    i /= 2;
    SOUND_DataCounter += i;
    return i;
}

/*
================
SOUND_PlayStream

Lets the server play or load a file. StrmChan is the number of a stream or one of the SOUND_ANY_ values; the upper half of Channel is the group for the
volume. flag is 0 or 1 for a sound that is played once or again and again, or one of the SOUND_DEST_ values, if the file is only loaded.
Returns the stream's number, or -1.
================
*/
int SOUND_PlayStream(int Stream, int StrmChan, int Channel, int VL, int VR, int Spd, int flag, int at, int rl)
{
    int adsr;
    int group;
    int a = 0;

    // BUG: if no stream is free, the search for one with or without a parent never ends; and if none is of the right kind, the last free one is taken
    if (StrmChan == SOUND_ANY_STREAM) {
        StrmChan = SOUND_FindFreeStream();
    } else if (StrmChan == SOUND_ANY_STREAM_TYPE_1) {
        do {
            StrmChan = SOUND_FindFreeStreamRange(a, SOUND_LastStream - 1);
            if (StrmChan != -1 && SOUND_StreamType[StrmChan] == 1) {
                break;
            }
            a = StrmChan + 1;
        } while (a != SOUND_LastStream);
    } else if (StrmChan == SOUND_ANY_STREAM_TYPE_0) {
        do {
            StrmChan = SOUND_FindFreeStreamRange(a, SOUND_LastStream - 1);
            if (StrmChan != -1 && SOUND_StreamType[StrmChan] == 0) {
                break;
            }
            a = StrmChan + 1;
        } while (a != SOUND_LastStream);
    }

    if (StrmChan < 0) {
        scePrintf("SOUND_PlayStream\n");
        scePrintf("No free stream channels\n");
        return -1;
    }

    if (StrmChan >= SOUND_LastStream) {
        scePrintf(">>>>>ERROR: SOUND_PlayStream\n");
        scePrintf("Stream (%d) out of range\n", StrmChan);
        scePrintf("Call SOUND_SetMaxStreamLimit to allow more\n");
        return -1;
    }

    SOUND_STREAM_STATUS[StrmChan] = 2;
    SOUND_STREAM_PRIORITY[StrmChan] = 0x8080;
    SOUND_STREAM_ACTIVE[StrmChan] = 0;

    group = Channel & 0xFFFF0000;
    Channel &= 0xFFFF;

    if (Channel < 0 || Channel >= 48) {
        return -1;
    }

    if (flag == 0 || flag == 1) {
        SOUND_SPUKeyStatus[Channel] = 3;

        SOUND_SetChannelMasterVolumeGroup(Channel, group);
        SOUND_SetSPUChannelVolume(Channel, VL, VR);
        VL = SOUND_MasterL;
        VR = SOUND_MasterR;
    }
    SOUND_SPU2StreamRef[Channel] = StrmChan;

    adsr = at + (rl << 8);
    Channel += StrmChan << 8;

    if (flag == SOUND_DEST_EE) {
        SOUND_STREAM_EE_SIZE[StrmChan] = 0;
    }
    SOUND_StartCommand(1);
    SOUND_AddLongData(Stream);
    SOUND_AddData(Channel);
    SOUND_AddData(VL);
    SOUND_AddData(VR);
    SOUND_AddData(Spd);
    SOUND_AddData(flag);
    SOUND_AddData(adsr);
    SOUND_EndCommand();

    return StrmChan;
}

/*
================
SOUND_LoadFile

Lets the server load a file to address, or behind what it loaded last, if that is 0. dest is one of the SOUND_DEST_ values.
Returns the stream's number, -1 if none is free, or -2 for another dest.
================
*/
int SOUND_LoadFile(u_int dest, u_int stream, int FileID, u_int address)
{
    if (dest != SOUND_DEST_EE && dest != SOUND_DEST_SPU && dest != SOUND_DEST_IOP) {
        scePrintf("Error: SOUND_LoadFile\n");
        scePrintf("Destination flag not found\n");
        return -2;
    }

    if (address != 0) {
        if (dest == SOUND_DEST_EE) {
            SOUND_SetEEWriteAddress(address);
        } else if (dest == SOUND_DEST_SPU) {
            SOUND_SetSPUWriteAddress(address);
        } else if (dest == SOUND_DEST_IOP) {
            SOUND_SetIOPWriteAddress(address);
        }
    }

    return SOUND_PlayStream(FileID, stream, 0, 0, 0, 0, dest, 0, 0);
}

/*
================
SOUND_PlayStreamFromSFX

Starts an audio stream on a sound effect channel with default volume, pitch and envelope.
Returns -1 if flag is neither one-shot (0) nor looping (1).
================
*/
int SOUND_PlayStreamFromSFX(int FileID, int StrmChan, int Channel, int flag)
{
    if (flag != 0 && flag != 1) {
        scePrintf("SOUND_PlayStreamFromSFX\n");
        scePrintf("flag type is neither STREAM_LOOPING or STREAM_ONCE_OFF\n");
        scePrintf("aborting..\n");
        return -1;
    }

    return SOUND_PlayStream(FileID, StrmChan, Channel, 0, 0, 0, flag, 0, 128);
}

/*
================
SOUND_FindFreeStream

Finds the first available stream slot, or returns -1 when none is free.
================
*/
int SOUND_FindFreeStream()
{
    int i;

    for (i = 0; i < SOUND_LastStream; i++) {
        if (SOUND_STREAM_STATUS[i] == 0 || SOUND_STREAM_STATUS[i] == 3) {
            return i;
        }
    }

    scePrintf("SOUND_FindFreeStream\n");
    scePrintf("No Spare streams free\n");
    return -1;
}

/*
================
SOUND_FindFreeStreamRange

Finds the first available stream slot between iMin and iMax inclusive, or returns -1 when none is free or iMax is out of range.
================
*/
int SOUND_FindFreeStreamRange(int iMin, int iMax)
{
    int i;

    if (iMax >= SOUND_LastStream) {
        scePrintf("SOUND_FindFreeStreamRange(): Error, maximum exceeds available streams.\n");
        return -1;
    }

    for (i = iMin; i <= iMax; i++) {
        if (SOUND_STREAM_STATUS[i] == 0 || SOUND_STREAM_STATUS[i] == 3) {
            return i;
        }
    }

    scePrintf("SOUND_FindFreeStream\n");
    scePrintf("No Spare streams free\n");
    return -1;
}

/*
================
SOUND_PlaySFX

Starts a one-shot sound effect on an SPU channel, with optional master volume group bits in the upper half of Chan.
Returns 0 on success or -1 if the channel is out of range.
================
*/
int SOUND_PlaySFX(u_int ID, int Chan, int VL, int VR, int Spd, int at, int rl)
{
    int adsr;
    u_int group;

    group = Chan & 0xFFFF0000;
    Chan &= 0xFFFF;

    if (Chan < 0 || Chan >= 48) {
        return -1;
    }

    SOUND_SPUKeyStatus[Chan] = 3;
    adsr = at + (rl << 8);
    SOUND_SFXID[Chan] = ID;

    SOUND_SetChannelMasterVolumeGroup(Chan, group);
    SOUND_SetSPUChannelVolume(Chan, VL, VR);

    SOUND_StartCommand(0);
    SOUND_AddLongData(ID);
    SOUND_AddData(Chan);
    SOUND_AddData(SOUND_MasterL);
    SOUND_AddData(SOUND_MasterR);
    SOUND_AddData(Spd);
    SOUND_AddData(adsr);
    SOUND_EndCommand();

    return 0;
}

/*
================
SOUND_PlaySFXLoop

Starts a looping sound effect on an SPU channel with the given loop offset and optional master volume group bits in Chan.
Returns 0 on success, -1 for an invalid channel, or -2 if Loop exceeds 16 bits.
================
*/
int SOUND_PlaySFXLoop(u_int ID, int Chan, int VL, int VR, int Spd, int at, int rl, u_int Loop)
{
    int adsr;
    u_int group;

    group = Chan & 0xFFFF0000;
    Chan &= 0xFFFF;

    if (Chan < 0 || Chan >= 48) {
        return -1;
    }

    if (Loop > 0xFFFF) {
        return -2;
    }

    SOUND_SPUKeyStatus[Chan] = 3;
    adsr = at + (rl << 8);
    SOUND_SFXID[Chan] = ID;

    SOUND_SetChannelMasterVolumeGroup(Chan, group);
    SOUND_SetSPUChannelVolume(Chan, VL, VR);

    SOUND_StartCommand(57);
    SOUND_AddLongData(ID);
    SOUND_AddData(Chan);
    SOUND_AddData(SOUND_MasterL);
    SOUND_AddData(SOUND_MasterR);
    SOUND_AddData(Spd);
    SOUND_AddData(adsr);
    SOUND_AddData(Loop);
    SOUND_EndCommand();

    return 0;
}

/*
================
SOUND_SetChannelVolume

Updates the left and right volume of an SPU channel, applying its master volume group.
Returns 0 on success or -1 if the channel is out of range.
================
*/
int SOUND_SetChannelVolume(int Chan, int VL, int VR)
{
    Chan &= 0xFFFF;

    if (Chan < 0 || Chan >= 48) {
        return -1;
    }

    SOUND_SetSPUChannelVolume(Chan, VL, VR);

    SOUND_StartCommand(2);
    SOUND_AddData(Chan);
    SOUND_AddData(SOUND_MasterL);
    SOUND_AddData(SOUND_MasterR);
    SOUND_EndCommand();

    return 0;
}

/*
================
SOUND_SetChannelPitch

Updates the playback pitch of an SPU channel.
Returns 0 on success or -1 if the channel is out of range.
================
*/
int SOUND_SetChannelPitch(int Chan, int Pch)
{
    if (Chan < 0 || Chan >= 48) {
        return -1;
    }

    SOUND_StartCommand(3);
    SOUND_AddData(Chan);
    SOUND_AddData(Pch);
    SOUND_EndCommand();

    return 0;
}

/*
================
SOUND_StopStream

Stops a stream by stream index, or by SPU channel number offset by 64, and marks it ready to reuse.
Returns 0 on success or -1 if the channel is invalid.
================
*/
int SOUND_StopStream(int Chan)
{
    int a;

    if (Chan < 0) {
        return -1;
    }

    if (Chan >= 64) {
        Chan -= 64;
        a = SOUND_GetStreamChannel(Chan);
        if (a >= 0) {
            SOUND_SPU2StreamRef[Chan] = -1;
            SOUND_STREAM_STATUS[a] = 3;
            Chan = a;
        } else {
            return -1;
        }
    } else {
        SOUND_STREAM_STATUS[Chan] = 3;
    }

    SOUND_StartCommand(5);
    SOUND_AddData(Chan);
    SOUND_EndCommand();

    return 0;
}

/*
================
SOUND_StopSound

Stops playback on a hardware SPU2 channel. Returns -1 if the channel index is outside 0 to 47.
================
*/
int SOUND_StopSound(int SPUChannel)
{
    if (SPUChannel < 0 || SPUChannel >= 48) {
        return -1;
    }

    SOUND_StartCommand(4);
    SOUND_AddData(SPUChannel);
    SOUND_EndCommand();

    return 0;
}

/*
================
SOUND_GetStatus

Requests a sound status update from the IOP. When AllowLoad is not -1, marks CD loading active and clears any pending load request.
================
*/
void SOUND_GetStatus(int AllowLoad, int reqcheck)
{
    if (AllowLoad != -1) {
        SOUND_CD_STATUS = 1;
        SOUND_IOP_REQUEST_LOAD = -1;
    }

    SOUND_StartCommand(9);
    SOUND_AddData(AllowLoad);
    SOUND_AddData(reqcheck);
    SOUND_EndCommand();

    SOUND_GETSTATUS_FLAG = 1;
}

/*
================
SOUND_Pause

Pauses all sound playback on the IOP.
================
*/
void SOUND_Pause()
{
    SOUND_StartCommand(10);
    SOUND_EndCommand();
}

/*
================
SOUND_Resume

Resumes sound playback on the IOP after a pause.
================
*/
void SOUND_Resume()
{
    SOUND_StartCommand(11);
    SOUND_EndCommand();
}

/*
================
SOUND_InitSPU

Initialises the SPU2 sound hardware on the IOP.
================
*/
void SOUND_InitSPU()
{
    SOUND_StartCommand(7);
    SOUND_EndCommand();
}

/*
================
SOUND_InitStreamData

Initialises the IOP streaming system with the load mode, file table limit, sound-effect limit and current IOP thread priority.
================
*/
void SOUND_InitStreamData(int loadtype, int maxfiles, int maxsfx)
{
    SOUND_StartCommand(12);
    SOUND_AddData(loadtype);
    SOUND_AddData(maxfiles);
    SOUND_AddData(maxsfx);
    SOUND_AddData(SOUND_IOPThreadPriority);
    SOUND_EndCommand();
    SOUND_StreamInit = 1;
}

/*
================
SOUND_CloseStreamBuffer

Releases a stream buffer and its IOP/SPU2 allocations. Logs an error and returns -1 if the stream index is outside 0 to 47.
================
*/
int SOUND_CloseStreamBuffer(int strm)
{
    if (strm < 0 || strm >= 48) {
        scePrintf("ERROR: SOUND_CloseStreamBuffer\n");
        scePrintf("Stream channel %d out of range\n", strm);
        scePrintf("Must range from 0-47\n");
        return -1;
    }

    SOUND_IOPInitialBufferSizes[strm] = 0;
    SOUND_IOPCurrentBufferSizes[strm] = 0;
    SOUND_SPUBufferSizes[strm] = 0;

    SOUND_StreamType[strm] = 0;
    SOUND_StartCommand(15);
    SOUND_AddData(strm);
    SOUND_EndCommand();
    return 0;
}

/*
================
SOUND_SetMaxStreamLimit

Sets the upper limit on active stream channels. Logs an error and returns -1 if the limit is outside 0 to 47.
================
*/
int SOUND_SetMaxStreamLimit(u_int limit)
{
    if (limit >= 48) {
        scePrintf("ERROR: SOUND_SetMaxStreamLimit\n");
        scePrintf("Limit (0x%x) out of range (must be 0-47)\n", limit);
        return -1;
    }

    SOUND_LastStream = limit;
    SOUND_StartCommand(16);
    SOUND_AddData(limit);
    SOUND_EndCommand();

    return 0;
}

/*
================
SOUND_AllocateStreamBuffer

Allocates IOP and SPU stream buffers for a stream slot and queues the command for the IOP.
Passing 1 for spuaddr marks the stream as type 1 and uses SPU address 0x5010 instead. Returns 0 on success or -1 if strm is out of range.
================
*/
int SOUND_AllocateStreamBuffer(int strm, u_int spuaddr, u_int size)
{
    if (strm >= 48) {
        scePrintf(">>>>>ERROR: SOUND_AllocateStreamBuffer\n");
        scePrintf("Stream out of range. (%d)\n", strm);
        scePrintf("Stream must range from 0-47\n");
        return -1;
    }

    SOUND_IOPInitialBufferSizes[strm] = size;
    SOUND_IOPCurrentBufferSizes[strm] = size;
    SOUND_SPUBufferSizes[strm] = size;

    if (spuaddr == 1) {
        spuaddr = 0x5010;
        SOUND_StreamType[strm] = 1;
    } else {
        SOUND_StreamType[strm] = 0;
    }

    SOUND_StartCommand(13);
    SOUND_AddData(strm);
    SOUND_AddLongData(spuaddr);
    SOUND_AddLongData(size);
    SOUND_EndCommand();
    return 0;
}

/*
================
SOUND_ResizeStreamBuffer

Changes the active IOP buffer size of a stream, clamping its SPU buffer size if needed, and notifies the IOP.
Returns 0 on success, or -1 if strm is out of range or size exceeds the stream's initial IOP buffer.
================
*/
int SOUND_ResizeStreamBuffer(int strm, u_int size)
{
    if (strm >= SOUND_LastStream) {
        scePrintf(">>>>>ERROR: SOUND_ResizeStreamBuffer\n");
        scePrintf("Stream (%d) out of range\n", strm);
        scePrintf("Call SOUND_SetMaxStreamLimit to allow more\n");
        return -1;
    }

    if (size > SOUND_IOPInitialBufferSizes[strm]) {
        scePrintf(">>>>>ERROR: SOUND_ResizeStreamBuffer\n");
        scePrintf("Size (0x%x) is larger than original stream IOP buffer size (0x%x)\n", size, SOUND_IOPInitialBufferSizes[strm]);
        return -1;
    }

    SOUND_IOPCurrentBufferSizes[strm] = size;
    if (size < SOUND_SPUBufferSizes[strm]) {
        SOUND_SPUBufferSizes[strm] = size;
    }

    SOUND_StartCommand(71);
    SOUND_AddData(strm);
    SOUND_AddLongData(size);
    SOUND_EndCommand();
    return 0;
}

/*
================
SOUND_ResizeSPUBuffer

Changes a stream's SPU buffer size, rounding up to a 64-byte multiple, and notifies the IOP.
Returns 0 on success, -2 if size is nonzero and below 1024 bytes, or -1 if the stream is invalid, unallocated or exceeds its IOP buffer.
================
*/
int SOUND_ResizeSPUBuffer(int strm, u_int size)
{
    u_int a;

    if (strm >= SOUND_LastStream) {
        scePrintf(">>>>>ERROR: SOUND_ResizeSPUBuffer\n");
        scePrintf("Stream (%d) out of range\n", strm);
        scePrintf("Call SOUND_SetMaxStreamLimit to allow more\n");
        return -1;
    }

    if (size > 0 && size < 1024) {
        scePrintf(">>>>>Error: SOUND_ResizeSPUBuffer\n");
        scePrintf("size 0x%x is too small\n", size);
        scePrintf("Size must be at least 0x400 (1024)\n");
        return -2;
    }

    if (SOUND_IOPInitialBufferSizes[strm] == 0) {
        scePrintf(">>>>>Error: SOUND_ResizeSPUBuffer\n");
        scePrintf("SOUND_AllocateStreamBuffer has not been called for stream 0x%x\n", strm);
        return -1;
    }

    a = (size + 63) & 0xFFFFFFC0;
    if (size != a) {
        scePrintf(">>>>>WARNING: SOUND_ResizeSPUBuffer\n");
        scePrintf("Size (0x%x) is not a multiple of 64\n", size);
        scePrintf("Setting size as 0x%x\n", a);
    }

    if (a > SOUND_IOPCurrentBufferSizes[strm]) {
        scePrintf(">>>>>Error: SOUND_ResizeSPUBuffer\n");
        scePrintf("SPU buffer size (0x%x) would be larger than current IOP buffer size (0x%x)\n", size, SOUND_IOPCurrentBufferSizes[strm]);
        return -1;
    }

    SOUND_SPUBufferSizes[strm] = a;

    SOUND_StartCommand(82);
    SOUND_AddData(strm);
    SOUND_AddLongData(a);
    SOUND_EndCommand();
    return 0;
}

/*
================
SOUND_SetSPUWriteAddress

Sets the current SPU write address on both EE and IOP for subsequent sound uploads.
================
*/
void SOUND_SetSPUWriteAddress(u_int spuaddr)
{
    SOUND_SPUAddrSet = 1;
    SOUND_SPU_ADDR = spuaddr;

    SOUND_StartCommand(14);
    SOUND_AddLongData(spuaddr);
    SOUND_EndCommand();
}

/*
================
SOUND_CopyIOPBuffer

Takes over what the server has reported, once its answer has arrived; the library calls it in an interrupt. The answer begins with the number of streams
that are playing, with eight words for each of them, and a counter that tells whether it is a new one.
================
*/
void SOUND_CopyIOPBuffer()
{
    int i;
    int j;
    int k;
    int l;
    char spuchan;
    int streams;
    u_char streamnum;
    int count;

    SOUND_TransFlag[0] = 0;

    SOUND_STREAM_CD_ACCESS = 0;
    streams = sbuff2[0];

    SOUND_IOP_COUNTER = sbuff2[streams * 8 + 1];

    if (SOUND_IOP_COUNTER == SOUND_LastCounter) {
        return;
    }
    SOUND_LastCounter = SOUND_IOP_COUNTER;

    for (i = 0; i < 48; i++) {
        if (SOUND_STREAM_STATUS[i] == 1) {
            SOUND_STREAM_STATUS[i] = 0;
        }
        SOUND_SPU2StreamRef[i] = -1;
    }

    count = 0;
    for (i = 0; i < streams; i++) {
        j = sbuff2[count + 1];
        streamnum = (j >> 4) & 0x3F;

        if (SOUND_STREAM_STATUS[streamnum] != 3) {
            SOUND_STREAM_STATUS[streamnum] = 1;
        } else {
            SOUND_STREAM_STATUS[streamnum] = 4;
        }

        spuchan = (j >> 10) & 0x3F;
        SOUND_STREAM_PLAY_HALF[streamnum] = (j >> 2) & 3;
        if (j & 3) {
            SOUND_STREAM_CD_ACCESS = j & 3;
            SOUND_STREAM_CD_ACCESS_CHAN = streamnum;
        }
        SOUND_STREAM_ENV[streamnum] = j >> 16;
        SOUND_STREAM_SPU_ADDR[streamnum] = sbuff2[count + 2] & 0xFFFFFF;
        SOUND_STREAM_ID[streamnum] = sbuff2[count + 3];

        SOUND_STREAM_TYPE[streamnum] = sbuff2[count + 4];
        SOUND_STREAM_ACTIVE[streamnum] = (sbuff2[count + 4] >> 31) & 1;
        if (SOUND_STREAM_TYPE[streamnum] == 0) {
            SOUND_SPU2StreamRef[SOUND_STREAM_SPU_CHAN[streamnum]] = streamnum;
        }
        SOUND_STREAM_SPU_CHAN[streamnum] = spuchan;

        SOUND_STREAM_WADDR[streamnum] = sbuff2[count + 5];
        SOUND_STREAM_POFFSET[streamnum] = sbuff2[count + 6];

        if (SOUND_STREAM_STATUS[streamnum] == 1) {
            SOUND_STREAM_EE_SIZE[streamnum] = sbuff2[count + 7];
        } else {
            SOUND_STREAM_EE_SIZE[streamnum] = 0;
        }
        k = (short) sbuff2[count + 8];
        SOUND_STREAM_SPU_PITCH[streamnum] = k;
        k = (sbuff2[count + 8] >> 16) & 0xFFFF;

        // 0x8000: the priority was set here a moment ago, and the server doesn't know it yet
        if (!(SOUND_STREAM_PRIORITY[streamnum] & 0x8000)) {
            SOUND_STREAM_PRIORITY[streamnum] = k;
        } else {
            SOUND_STREAM_PRIORITY[streamnum] &= 0x7FFF;
        }

        count += 8;
    }

    for (i = 0; i < 48; i++) {
        if (SOUND_STREAM_STATUS[i] == 4) {
            SOUND_STREAM_STATUS[i] = 3;
        } else if (SOUND_STREAM_STATUS[i] == 3) {
            SOUND_STREAM_STATUS[i] = 0;
        }
    }

    SOUND_IOP_REQUEST_LOAD = sbuff2[count + 2];
    SOUND_CD_STATUS = sbuff2[count + 3];

    if (!SOUND_SPUAddrSet) {
        SOUND_SPU_ADDR = sbuff2[count + 4];
    } else {
        SOUND_SPUAddrSet = 0;
    }

    SOUND_STEREO_READY_FLAG = sbuff2[count + 5];

    // Two bits for each of the 48 channels
    for (i = 0; i < 3; i++) {
        for (k = 0; k < 16; k++) {
            l = sbuff2[count + 6 + i];
            l >>= 30 - k * 2;
            l &= 3;
            if (l == 0 && SOUND_SPUKeyStatus[i * 16 + k] == 3) {
                SOUND_SPUKeyStatus[i * 16 + k] = 4;
            } else {
                SOUND_SPUKeyStatus[i * 16 + k] = l;
            }
        }
    }

    SOUND_IOP_DATA_ADDRESS = sbuff2[count + 9];
    SOUND_IOP_DATA_SIZE = sbuff2[count + 10];
    SOUND_IOP_DATA_CHECK = sbuff2[count + 11];

    j = count + 12;
    for (i = 0; i < 9; i++) {
        SOUND_IOP_DATA_SEEK[i] = sbuff2[j + i];
        SOUND_IOP_DATA_ID[i] = sbuff2[j + 9 + i];
        SOUND_IOP_DATA_PLAYSIZE[i] = sbuff2[j + 18 + i];
        SOUND_IOP_DATA_LSN[i] = sbuff2[j + 27 + i];
    }
    j += 36;

    SOUND_IOP_DATA_CHAIN_COUNT = sbuff2[j];
    SOUND_IOP_DATA_CHAIN_POS = sbuff2[j + 1];

    SOUND_MAX_IOP_RAM = sbuff2[j + 2];

    SOUND_FILE_COUNTER = (int) sbuff2[j + 3] >> 8;
    SOUND_FILE_SOURCE = sbuff2[j + 3] & 0xFF;
    SOUND_FILE_SIZE = sbuff2[j + 4];
    SOUND_FILE_LSN = sbuff2[j + 5];
    SOUND_IOP_DATA_REMAIN = sbuff2[j + 6];
    SOUND_IOP_DATA_OFFSET = sbuff2[j + 7];

    if (!SOUND_EEAddrSet) {
        SOUND_EE_ADDR = sbuff2[j + 8];
    } else {
        SOUND_EEAddrSet = 0;
    }
    if (!SOUND_IOPAddrSet) {
        SOUND_IOP_ADDR = sbuff2[j + 9];
    } else {
        SOUND_IOPAddrSet = 0;
    }

    SOUND_CD_ERROR = sbuff2[j + 10] & 1;
    SOUND_CD_IERROR = (sbuff2[j + 10] >> 1) & 1;
    SOUND_CD_STAT = (sbuff2[j + 10] >> 2) & 1;

    SOUND_IOP_LOAD_TYPE = sbuff2[j + 11];

    SOUND_DTS_STATUS = sbuff2[j + 12];

    SOUND_LAST_EE_TRAN_SIZE = sbuff2[j + 13];
    SOUND_EE_TRAN_COUNT = sbuff2[j + 14];

    SOUND_PCM_IOP_ADDR = sbuff2[j + 15];
    SOUND_PCM_SIZE = sbuff2[j + 16];
    SOUND_PCM_CURRENT_ADDR = sbuff2[j + 17];
    SOUND_PCM_STATUS = sbuff2[j + 18];

    k = sbuff2[j + 19];
    for (i = 0; i < k; i++) {
        SOUND_STREAM_IOP_BUFFER_ADDR[i] = sbuff2[j + 20 + i];
    }
    j += i;
    SOUND_USER_TRANSFER_STATUS = sbuff2[j + 21];

    for (i = 0; i < 48; i++) {
        SOUND_SPU_NAX[i] = sbuff2[j + 22 + i];
    }
}

/*
================
SOUND_FindFreeSPUChannel

Finds the first unused SPU channel between start and end inclusive and reserves it.
Returns the channel index, -1 if none is free, -2 if start is out of range, or -3 if end is below start or out of range.
================
*/
int SOUND_FindFreeSPUChannel(int start, int end)
{
    int i;

    if (start < 0 || start >= 48) {
        return -2;
    }
    if (end < start || end >= 48) {
        return -3;
    }

    for (i = start; i <= end; i++) {
        if (SOUND_SPUKeyStatus[i] == 0) {
            SOUND_SPUKeyStatus[i] = 3;
            return i;
        }
    }

    return -1;
}

/*
================
SOUND_GetKeyStatus

Returns the cached key status of an SPU channel, or -1 if channel is out of range.
================
*/
int SOUND_GetKeyStatus(int channel)
{
    if (channel < 0 || channel >= 48) {
        return -1;
    }

    return SOUND_SPUKeyStatus[channel];
}

/*
================
SOUND_CheckAndStartStereo

Queues a command to synchronise and start playback on a stereo pair of SPU channels at the given pitch.
Returns 0 on success, -1 if spuchannel1 is out of range, or -2 if spuchannel2 is out of range.
================
*/
int SOUND_CheckAndStartStereo(u_int spuchannel1, u_int spuchannel2, u_int pitch)
{
    if (spuchannel1 >= 48) {
        return -1;
    }
    if (spuchannel2 >= 48) {
        return -2;
    }

    SOUND_StartCommand(17);
    SOUND_AddData(spuchannel1);
    SOUND_AddData(spuchannel2);
    SOUND_AddData(pitch);
    SOUND_EndCommand();

    return 0;
}

/*
================
SOUND_CancelCheckStereo

Queues a command to cancel a pending stereo channel start check on the IOP.
================
*/
void SOUND_CancelCheckStereo()
{
    SOUND_StartCommand(18);
    SOUND_EndCommand();
}

/*
================
FlushIOPCommand

Sends the queued IOP commands to the sound server by forwarding to SOUND_FlushIOPCommand.
================
*/
int FlushIOPCommand(int type)
{
    return SOUND_FlushIOPCommand(type);
}

/*
================
SOUND_FlushIOPCommand

Copies the queued command buffer and sends it to the IOP sound server over SIF RPC if no transfer is active.
Returns the number of 16-bit words sent, or -1 if the RPC channel is busy.
================
*/
int SOUND_FlushIOPCommand(int type)
{
    int oldcnt;
    int a;

    a = SOUND_CheckRPCStatus();
    if (a == 1) {
        return -1;
    }

    a = sceSifCheckStatRpc(&jgCd.rpcd);
    if (a != 0) {
        return -1;
    }

    if (SOUND_GETSTATUS_FLAG == 0) {
        SOUND_GetStatus(-1, 0);
    }
    SOUND_GETSTATUS_FLAG = 0;

    senddata[0] = 62;
    senddata[1] = SOUND_COMMAND_COUNTER;

    for (a = 0; a < IOP_Cnt + 2; a++) {
        senddata2[a] = senddata[a];
    }

    SOUND_TransFlag[0] = 1;

    SOUND_SIFTransfer(0, (int) senddata2, type);
    oldcnt = IOP_Cnt;
    IOP_Cnt = 0;
    SOUND_COMMAND_COUNTER = 0;
    return oldcnt;
}

/*
================
SOUND_EnableEffects

Enables hardware reverb of the given type on an SPU2 core, assigning it an unused effect buffer and sending the effect parameters to the IOP.
Returns 0 on success or -1 if core or type is out of range.
================
*/
int SOUND_EnableEffects(int core, int type, int depl, int depr, int delay, int feedback)
{
    int b;

    if (core < 0 || core >= 2) {
        scePrintf("SOUND_EnableEffects\n");
        scePrintf("Core (0x%x) out of range\n", core);
        return -1;
    }

    if (type >= 10) {
        scePrintf("SOUND_EnableEffects\n");
        scePrintf("Invalid type (0x%x)\n", type);
        return -1;
    }

    b = 1 - core;

    if (SOUND_CurrentReverb[b] == 0) {
        SOUND_CurrentReverbAddr[core] = SOUND_EffectBuffer[0];
    } else {
        if (SOUND_CurrentReverbAddr[b] == SOUND_EffectBuffer[0]) {
            SOUND_CurrentReverbAddr[core] = SOUND_EffectBuffer[1];
        } else {
            SOUND_CurrentReverbAddr[core] = SOUND_EffectBuffer[0];
        }
    }
    SOUND_CurrentReverb[core] = type;
    SOUND_CurrentReverbSize[core] = ReverbSizes[type];

    SOUND_StartCommand(19);
    SOUND_AddData(core);
    SOUND_AddData(type);
    SOUND_AddData(depl);
    SOUND_AddData(depr);
    SOUND_AddData(delay);
    SOUND_AddData(feedback);
    SOUND_EndCommand();

    return 0;
}

/*
================
SOUND_DisableEffects

Turns off hardware reverb on the given SPU2 core and clears its recorded reverb type and buffer size.
================
*/
void SOUND_DisableEffects(int core)
{
    SOUND_CurrentReverb[core] = 0;
    SOUND_CurrentReverbSize[core] = 0;
    SOUND_StartCommand(20);
    SOUND_AddData(core);
    SOUND_EndCommand();
}

/*
================
SOUND_SetEffectMasterVolume

Sets the left and right wet effect master volume for the given SPU2 core.
================
*/
void SOUND_SetEffectMasterVolume(int core, int voll, int volr)
{
    SOUND_StartCommand(21);
    SOUND_AddData(core);
    SOUND_AddData(voll);
    SOUND_AddData(volr);
    SOUND_EndCommand();
}

/*
================
SOUND_SetChannelEffectOn

Enables routing of the given SPU channel into the hardware effect processor.
================
*/
void SOUND_SetChannelEffectOn(int channel)
{
    SOUND_StartCommand(24);
    SOUND_AddData(channel);
    SOUND_EndCommand();
}

/*
================
SOUND_SetChannelEffectOff

Disables routing of the given SPU channel into the hardware effect processor.
================
*/
void SOUND_SetChannelEffectOff(int channel)
{
    SOUND_StartCommand(25);
    SOUND_AddData(channel);
    SOUND_EndCommand();
}

/*
================
SOUND_AllChannelEffectsOn

Enables hardware effect routing on all SPU channels belonging to the given core.
================
*/
void SOUND_AllChannelEffectsOn(int core)
{
    SOUND_StartCommand(22);
    SOUND_AddData(core);
    SOUND_EndCommand();
}

/*
================
SOUND_AllChannelEffectsOff

Turns off audio effects on all channels of the given SPU core.
================
*/
void SOUND_AllChannelEffectsOff(int core)
{
    SOUND_StartCommand(23);
    SOUND_AddData(core);
    SOUND_EndCommand();
}

/*
================
SOUND_ChainStreams

Queues a chain of stream segments to play in sequence on a stream channel.
Returns 0 on success, -1 if Chan is out of range, or -2 if Count is not between 1 and 8.
================
*/
int SOUND_ChainStreams(u_int Chan, int Count, const SOUND_CHAIN_INFO *data)
{
    int i;

    if (Chan >= SOUND_LastStream) {
        scePrintf(">>>>> Error: SOUND_ChainStreams\n");
        scePrintf("Stream Channel (%d) out of range\n", Chan);
        scePrintf("Call SOUND_SetMaxStreamLimit to allow more\n");
        return -1;
    }

    if (Count < 1 || Count > 8) {
        scePrintf(">>>>> Error: SOUND_ChainStreams\n");
        scePrintf("Count value (%d) out of range\n", Count);
        scePrintf("Must range from 1-8\n");
        return -2;
    }

    SOUND_StartCommand(27);
    SOUND_AddData(Chan);
    SOUND_AddData(Count);

    for (i = 0; i < Count; i++) {
        SOUND_AddLongData(data->FileID);
        SOUND_AddLongData(data->PlaySize);
        SOUND_AddLongData(data->Offset);
        data++;
    }

    SOUND_EndCommand();

    return 0;
}

/*
================
SOUND_PatchSFX

Binds a sound effect ID to its sample address in SPU memory.
================
*/
void SOUND_PatchSFX(u_int ID, u_int SPUAddr)
{
    SOUND_StartCommand(28);
    SOUND_AddLongData(ID);
    SOUND_AddLongData(SPUAddr);
    SOUND_EndCommand();
}

/*
================
SOUND_HzToSPU

Converts a playback sample rate in Hz to the corresponding SPU pitch value.
================
*/
u_int SOUND_HzToSPU(u_int hz)
{
    return (hz * 4096) / 48000;
}

/*
================
SOUND_GetFileInfo

Requests file information from the IOP for a filename and returns the counter value tagging the request.
================
*/
u_char SOUND_GetFileInfo(const char *filename)
{
    const u_char counter = SOUND_GetNextInfoCounter();    // our name

    SOUND_StartCommand(29);
    SOUND_AddData(counter);
    SOUND_AddString(filename);
    SOUND_EndCommand();

    return counter;
}

/*
================
SOUND_SetFileInfo

Registers a file entry on the IOP with its disc sector, size, load source and byte offset, allocating an ID when ID is 0xFFFFFFFF.
Returns the file ID.
================
*/
u_int SOUND_SetFileInfo(int ID, u_int LSN, u_int size, int source, u_int offset)
{
    if (ID == 0xFFFFFFFF) {
        ID = SOUND_GetNextFileIDCounter();
    }

    SOUND_StartCommand(30);
    SOUND_AddLongData(ID);
    SOUND_AddLongData(LSN);
    SOUND_AddLongData(size);
    SOUND_AddData(source);
    SOUND_AddLongData(offset);
    SOUND_EndCommand();

    return ID;
}

/*
================
SOUND_CreateFileInfo

Creates a file entry on the IOP from a filename and byte offset, allocating an ID when ID is 0xFFFFFFFF.
Returns the file ID.
================
*/
u_int SOUND_CreateFileInfo(int ID, const char *filename, u_int offset)
{
    if (ID == 0xFFFFFFFF) {
        ID = SOUND_GetNextFileIDCounter();
    }

    SOUND_StartCommand(31);
    SOUND_AddLongData(ID);
    SOUND_AddLongData(offset);
    SOUND_AddString(filename);
    SOUND_EndCommand();

    return ID;
}

/*
================
SOUND_StoreHOST0FileName

Stores a host0 filename against a file ID on the IOP for loading from the development host.
================
*/
void SOUND_StoreHOST0FileName(int id, const char *filename)
{
    SOUND_StartCommand(34);
    SOUND_AddLongData(id);
    SOUND_AddString(filename);
    SOUND_EndCommand();
}

/*
================
SOUND_FreeFileID

Tells the IOP sound server to release a registered file ID so its slot can be reused.
================
*/
void SOUND_FreeFileID(int id)
{
    SOUND_StartCommand(32);
    SOUND_AddLongData(id);
    SOUND_EndCommand();
}

/*
================
SOUND_FreeAllFileIDs

Tells the IOP sound server to release all registered file IDs and resets the EE file ID counter.
================
*/
void SOUND_FreeAllFileIDs()
{
    SOUND_SetFileIDCounter = 0;
    SOUND_StartCommand(33);
    SOUND_EndCommand();
}

/*
================
SOUND_AllocateFileMemory

Tells the IOP sound server to allocate table space for up to maxfiles registered file entries.
================
*/
void SOUND_AllocateFileMemory(int maxfiles)
{
    SOUND_StartCommand(35);
    SOUND_AddData(maxfiles);
    SOUND_EndCommand();
}

/*
================
SOUND_FreeFileMemory

Tells the IOP sound server to free the registered file table and resets the EE file ID counter.
================
*/
void SOUND_FreeFileMemory()
{
    SOUND_SetFileIDCounter = 0;
    SOUND_StartCommand(36);
    SOUND_EndCommand();
}

/*
================
SOUND_AllocateSpotFXMemory

Tells the IOP sound server to allocate table space for up to maxfx spot sound effects.
================
*/
void SOUND_AllocateSpotFXMemory(int maxfx)
{
    SOUND_StartCommand(37);
    SOUND_AddData(maxfx);
    SOUND_EndCommand();
}

/*
================
SOUND_FreeSpotFXMemory

Tells the IOP sound server to free the spot sound effect table.
================
*/
void SOUND_FreeSpotFXMemory()
{
    SOUND_StartCommand(38);
    SOUND_EndCommand();
}

/*
================
SOUND_FreeAllSpotFXIDs

Tells the IOP sound server to release all registered spot sound effect IDs.
================
*/
void SOUND_FreeAllSpotFXIDs()
{
    SOUND_StartCommand(39);
    SOUND_EndCommand();
}

/*
================
SOUND_FreeSpotFXID

Tells the IOP sound server to release a registered spot sound effect ID.
================
*/
void SOUND_FreeSpotFXID(u_int ID)
{
    SOUND_StartCommand(40);
    SOUND_AddLongData(ID);
    SOUND_EndCommand();
}

/*
================
SOUND_SetFileOffsetAndPlaySize

Sets the starting byte offset and playback size for a registered file on the IOP.
================
*/
void SOUND_SetFileOffsetAndPlaySize(int ID, u_int offset, u_int size)
{
    SOUND_StartCommand(41);
    SOUND_AddLongData(ID);
    SOUND_AddLongData(offset);
    SOUND_AddLongData(size);
    SOUND_EndCommand();
}

/*
================
SOUND_InitCD

Initialises the CD/DVD drive mode on the IOP sound server.
================
*/
void SOUND_InitCD(u_int type)
{
    SOUND_StartCommand(42);
    SOUND_AddData(type);
    SOUND_EndCommand();
}

/*
================
SOUND_DisableCDCallback

Disables the CD/DVD callback on the IOP sound server.
================
*/
void SOUND_DisableCDCallback()
{
    SOUND_StartCommand(58);
    SOUND_EndCommand();
}

/*
================
SOUND_DisableSPUCallback

Disables the SPU2 interrupt callback on the IOP sound server.
================
*/
void SOUND_DisableSPUCallback()
{
    SOUND_StartCommand(59);
    SOUND_EndCommand();
}

/*
================
SOUND_EnableSPUCallback

Enables the SPU2 interrupt callback on the IOP sound server.
================
*/
void SOUND_EnableSPUCallback()
{
    SOUND_StartCommand(60);
    SOUND_EndCommand();
}

/*
================
SOUND_GetStreamChannel

Returns the stream slot currently bound to an SPU channel, -1 if none is bound, or -2 if channel is out of range.
================
*/
int SOUND_GetStreamChannel(u_int channel)
{
    int stat;

    if (channel >= 48) {
        return -2;
    }

    stat = SOUND_SPU2StreamRef[channel];
    if (stat == 0xFF) {
        stat = -1;
    }

    return stat;
}

/*
================
SOUND_GetMSHSampleCount

Returns the number of sample entries in an MSH header buffer.
================
*/
int SOUND_GetMSHSampleCount(u_int HeaderInfo)
{
    return ((u_int *) HeaderInfo)[2];
}

/*
================
SOUND_PatchMSH

Binds a sample entry from an MSH header to a sound effect ID using its SPU base address.
Returns 0 on success, or -1 if offset is outside the header's sample count.
================
*/
int SOUND_PatchMSH(u_int offset, u_int ID, u_int HeaderInfo, u_int SPUAddr)
{
    u_int *HeaderPtr;
    u_int NumberOfSamples;

    HeaderPtr = (u_int *) HeaderInfo;
    NumberOfSamples = HeaderPtr[2];
    HeaderPtr += 3;
    if (offset >= NumberOfSamples) {
        scePrintf(">>>> Error: SOUND_PatchMSH\n");
        scePrintf("Header file contains %d sample data packets\n", NumberOfSamples);
        return -1;
    }

    HeaderPtr += offset * 4;
    SOUND_PatchSFX(ID, SPUAddr + HeaderPtr[2]);
    return 0;
}

/*
================
SOUND_GetMSHInfo

Reads an MSH sample bank header and fills buffer with the header fields and metadata for sample index offset.
Returns 0 on success, or -1 if offset is out of range.
================
*/
int SOUND_GetMSHInfo(u_int HeaderInfo, SOUND_MSH_INFO *buffer, u_int offset)
{
    u_int *HeaderPtr;

    HeaderPtr = (u_int *) HeaderInfo;

    buffer->MSHSize = *HeaderPtr++;
    buffer->MSHPad = *HeaderPtr++;
    buffer->NumberOfSamples = *HeaderPtr++;

    if (offset >= buffer->NumberOfSamples) {
        scePrintf(">>>> Error: SOUND_GetMSHInfo\n");
        scePrintf("Header file contains %d sample data packets\n", buffer->NumberOfSamples);
        return -1;
    }

    HeaderPtr += offset * 4;

    buffer->Size = *HeaderPtr++;
    buffer->ID = *HeaderPtr++;
    buffer->Offset = *HeaderPtr++;
    buffer->Pitch = *HeaderPtr++;
    return 0;
}

/*
================
SOUND_SetStreamParent_Int

Configures a stream channel as an interleaved multi-track parent stream on the IOP with the given track index and track size.
================
*/
void SOUND_SetStreamParent_Int(int StrmChan, int Track, u_int TrackSize)
{
    if (StrmChan >= SOUND_LastStream) {
        scePrintf(">>>>>ERROR: SOUND_SetStreamParent_Int\n");
        scePrintf("StrmChan (%d) out of range (0-%d)\n", StrmChan, SOUND_LastStream - 1);
        scePrintf("use SOUND_SetMaxStreamLimit to allow more streams\n");
        return;
    }

    SOUND_StartCommand(43);
    SOUND_AddData(StrmChan);
    SOUND_AddData(Track);
    SOUND_AddLongData(TrackSize);
    SOUND_EndCommand();
}

/*
================
SOUND_SetStreamChild_Int

Attaches a child stream channel to a parent interleaved stream on the IOP and assigns its SPU channel, track, volume and SPU buffer address.
The upper 16 bits of SPUChan specify the master volume group.
================
*/
void SOUND_SetStreamChild_Int(u_int StrmChan, u_int Parent, u_int SPUChan, u_int Track, int VolL, int VolR, u_int SPUAddr)
{
    u_int group;

    group = SPUChan & 0xFFFF0000;
    SPUChan &= 0xFFFF;

    if (StrmChan >= SOUND_LastStream) {
        scePrintf(">>>>>ERROR: SOUND_SetStreamChild_Int\n");
        scePrintf("StrmChan (%d) out of range (0-%d)\n", StrmChan, SOUND_LastStream - 1);
        scePrintf("use SOUND_SetMaxStreamLimit to allow more streams\n");
        return;
    }

    if (Parent >= 48) {
        scePrintf(">>>>>ERROR: SOUND_SetStreamChild_Int\n");
        scePrintf("Parent (%d) out of range (0-47)\n", Parent);
        return;
    }

    if (SPUChan >= 48) {
        scePrintf(">>>>>ERROR: SOUND_SetStreamChild_Int\n");
        scePrintf("SPUChan (%d) out of range (0-47)\n", SPUChan);
        return;
    }

    SOUND_STREAM_STATUS[StrmChan] = 2;
    SOUND_SPUKeyStatus[SPUChan] = 3;

    SOUND_SetChannelMasterVolumeGroup(SPUChan, group);
    SOUND_SetSPUChannelVolume(SPUChan, VolL, VolR);

    SOUND_StartCommand(44);
    SOUND_AddData((StrmChan << 8) | Parent);
    SOUND_AddData(SPUChan);
    SOUND_AddData(Track);
    SOUND_AddData(SOUND_MasterL);
    SOUND_AddData(SOUND_MasterR);
    SOUND_AddLongData(SPUAddr);
    SOUND_EndCommand();
}

/*
================
SOUND_GetMaxIOPRAM

Requests the largest contiguous free IOP memory block size from the IOP sound server.
================
*/
void SOUND_GetMaxIOPRAM()
{
    SOUND_StartCommand(45);
    SOUND_EndCommand();
}

/*
================
SOUND_GetMIHInfo

Reads an MIH interleaved stream header and fills buffer with the header fields and file ID for file index offset.
Returns 0 on success, or -1 if offset is out of range.
================
*/
int SOUND_GetMIHInfo(u_int HeaderInfo, SOUND_MIH_INFO *buffer, u_int offset)
{
    u_int *HeaderPtr;

    HeaderPtr = (u_int *) HeaderInfo;

    buffer->MIHSize = *HeaderPtr++;
    buffer->MIHPad = *HeaderPtr & 0xFF;
    buffer->EndOffset = *HeaderPtr++ >> 8;
    buffer->NumberOfFiles = *HeaderPtr++;
    buffer->Pitch = *HeaderPtr++;
    buffer->TrackSize = *HeaderPtr++;
    buffer->Tracks = *HeaderPtr++;

    if (offset >= buffer->NumberOfFiles) {
        scePrintf(">>>> Error: SOUND_GetMIHInfo\n");
        scePrintf("Header file contains %d files\n", buffer->NumberOfFiles);
        scePrintf("You requested ID info for file %d\n", offset);
        return -1;
    }

    HeaderPtr += offset;
    buffer->ID = *HeaderPtr;
    return 0;
}

/*
================
SOUND_SetMIBEndOffset

Sets the playback end byte offset for an interleaved MIB stream on the IOP.
Returns 0 on success, or -1 if stream channel i is out of range.
================
*/
int SOUND_SetMIBEndOffset(u_int i, u_int Offset)
{
    if (i >= SOUND_LastStream) {
        scePrintf(">>>>>ERROR: SOUND_SetMIBEndOffset\n");
        scePrintf("Stream Channel (%d) out of range (0-%d)\n", i, SOUND_LastStream - 1);
        scePrintf("use SOUND_SetMaxStreamLimit to allow more streams\n");
        return -1;
    }

    SOUND_StartCommand(99);
    SOUND_AddData(i);
    SOUND_AddLongData(Offset);
    SOUND_EndCommand();
    return 0;
}

/*
================
SOUND_GetMIHFileID

Returns the file ID for track index file from an MIH header, or -1 if file is out of range.
================
*/
int SOUND_GetMIHFileID(u_int file, u_int HeaderInfo)
{
    u_int *HeaderPtr;
    u_int FileCount;

    HeaderPtr = (u_int *) HeaderInfo;
    HeaderPtr += 2;
    FileCount = *HeaderPtr++;
    if (file >= FileCount) {
        scePrintf(">>>> Error: SOUND_GetMIHFileID\n");
        scePrintf("Header file contains %d files\n", FileCount);
        scePrintf("You requested ID info for file %d\n", file);
        return -1;
    }

    HeaderPtr += 3 + file;
    return *HeaderPtr;
}

int SOUND_Previous = 0;

/*
================
SOUND_TransferDataToIOP

Transfers up to 1 MB of data from EE memory at source to IOP memory at dest over SIF DMA.
Waits for any previous transfer first, and blocks until completion when wait is 1.
Returns 0 on success, or -1 if wait is invalid, size exceeds 0xFFFFF bytes, or DMA submission fails.
================
*/
int SOUND_TransferDataToIOP(unsigned int source, unsigned int dest, unsigned int size, int wait)
{
    sceSifDmaData JDMA;

    if (wait != 0 && wait != 1) {
        scePrintf("SOUND_TransferDataToIOP\n");
        scePrintf("Incorrect WAIT flag\n");
        scePrintf("Needs to be SOUND_DMA_WAIT or SOUND_DMA_NO_WAIT\n");
        return -1;
    }

    if (size > 0xFFFFF) {
        scePrintf("SOUND_TransferDataToIOP\n");
        scePrintf("size (%d) too large. Has to be less than 1Meg (1048576)\n", size);
        return -1;
    }

    FlushCache(0);
    if (SOUND_Previous != 0) {
        while (sceSifDmaStat(SOUND_did) >= 0) {
        }
    }

    SOUND_Previous = 1;
    FlushCache(0);

    JDMA.data = source;
    JDMA.addr = dest;
    JDMA.size = size;
    JDMA.mode = 0;

    SOUND_did = sceSifSetDma(&JDMA, 1);
    if (SOUND_did == 0) {
        scePrintf("SOUND_TransferDataToIOP\n");
        scePrintf("Transfer to IOP Failed\n");
        SOUND_Previous = 0;
        return -1;
    }

    if (wait == 1) {
        while (sceSifDmaStat(SOUND_did) >= 0) {
        }
    }

    return 0;
}

/*
================
SOUND_CheckIOPTransfer

Checks whether the previous SIF DMA transfer to the IOP is still in progress.
Returns 1 while the transfer is active, or 0 once it has finished or when none is pending.
================
*/
int SOUND_CheckIOPTransfer()
{
    if (SOUND_Previous != 0) {
        if (sceSifDmaStat(SOUND_did) >= 0) {
            return 1;
        }
        SOUND_Previous = 0;
    }

    return 0;
}

/*
================
SOUND_StreamAllowKeyOn

Allows the IOP sound server to key on a stream channel. Returns 0 on success, or -1 if channel is out of range.
================
*/
int SOUND_StreamAllowKeyOn(u_int channel)
{
    if (channel >= SOUND_LastStream) {
        return -1;
    }

    SOUND_StartCommand(46);
    SOUND_AddData(channel);
    SOUND_EndCommand();

    return 0;
}

/*
================
SOUND_StreamDisableKeyOn

Prevents the IOP sound server from keying on a stream channel. Returns 0 on success, or -1 if channel is out of range.
================
*/
int SOUND_StreamDisableKeyOn(u_int channel)
{
    if (channel >= SOUND_LastStream) {
        return -1;
    }

    SOUND_StartCommand(47);
    SOUND_AddData(channel);
    SOUND_EndCommand();

    return 0;
}

/*
================
SOUND_SetStreamTrack_Int

Selects the active track for a multi-track stream channel on the IOP. Returns 0 on success, or -1 if channel is out of range.
================
*/
int SOUND_SetStreamTrack_Int(u_int channel, u_int track)
{
    if (channel >= SOUND_LastStream) {
        return -1;
    }

    SOUND_StartCommand(48);
    SOUND_AddData(channel);
    SOUND_AddData(track);
    SOUND_EndCommand();

    return 0;
}

/*
================
SOUND_GetStreamInfo

Fills buffer with cached CD, transfer and stream status from the IOP.
Returns 0 on success, or -1 if stream is out of range, leaving only the non-stream fields populated.
================
*/
int SOUND_GetStreamInfo(u_int stream, SOUND_STREAM_INFO *buffer)
{
    buffer->MaxIOPRAM = SOUND_MAX_IOP_RAM;
    buffer->CDChannel = SOUND_STREAM_CD_ACCESS_CHAN;
    buffer->CDAccess = SOUND_STREAM_CD_ACCESS;
    buffer->CDStatus = SOUND_CD_STATUS;
    buffer->CDError = SOUND_CD_ERROR;
    buffer->CDReady = SOUND_CD_STAT;
    buffer->CDInternalError = SOUND_CD_IERROR;
    buffer->EETranSize = SOUND_LAST_EE_TRAN_SIZE;
    buffer->EETranCount = SOUND_EE_TRAN_COUNT;
    buffer->UserTransferStatus = SOUND_USER_TRANSFER_STATUS;

    if (stream >= SOUND_LastStream) {
        scePrintf(">>>>>ERROR: SOUND_GetStreamInfo\n");
        scePrintf("Stream (%d) out of range\n", stream);
        scePrintf("Call SOUND_SetMaxStreamLimit to allow more\n");
        scePrintf("Only NON-STREAM related info is valid\n");
        scePrintf("(such as CD status etc..)\n");
        return -1;
    }

    if (SOUND_STREAM_STATUS[stream] == 0 || SOUND_STREAM_STATUS[stream] == 3) {
        buffer->Status = 0;
        buffer->SPUPitch = 0;
    } else {
        buffer->Status = 1;
        buffer->SPUPitch = SOUND_STREAM_SPU_PITCH[stream];
    }

    buffer->Priority = SOUND_STREAM_PRIORITY[stream] & 0x7FFF;

    buffer->IOPAddress = SOUND_STREAM_IOP_BUFFER_ADDR[stream];
    buffer->WriteAddress = SOUND_STREAM_WADDR[stream];
    buffer->Type = SOUND_STREAM_TYPE[stream];
    buffer->Active = SOUND_STREAM_ACTIVE[stream];
    buffer->SPUChannel = SOUND_STREAM_SPU_CHAN[stream];
    buffer->FileID = SOUND_STREAM_ID[stream];

    buffer->SPUAddress = SOUND_STREAM_SPU_ADDR[stream];
    buffer->DestinationAddress = SOUND_STREAM_SPU_ADDR[stream];
    buffer->PlayHalf = SOUND_STREAM_PLAY_HALF[stream];
    buffer->Envelope = SOUND_STREAM_ENV[stream];
    buffer->PlayOffset = SOUND_STREAM_POFFSET[stream];
    buffer->EEDataSize = SOUND_STREAM_EE_SIZE[stream];
    return 0;
}

/*
================
SOUND_GetEXTERNALInfo

Copies the cached IOP external load request parameters and chain table entries into EXT_Info.
================
*/
void SOUND_GetEXTERNALInfo(SOUND_EXTERNAL_INFO *EXT_Info)
{
    int i;

    EXT_Info->Buffer = SOUND_IOP_DATA_ADDRESS;
    EXT_Info->Destination = SOUND_IOP_LOAD_TYPE;
    EXT_Info->BufferSize = SOUND_IOP_DATA_SIZE;
    EXT_Info->FirstSeek = SOUND_IOP_DATA_OFFSET;
    EXT_Info->ChainPos = SOUND_IOP_DATA_CHAIN_POS;
    EXT_Info->ChainCount = SOUND_IOP_DATA_CHAIN_COUNT;
    EXT_Info->FirstSize = SOUND_IOP_DATA_REMAIN;

    for (i = 0; i < 9; i++) {
        EXT_Info->PlaySize[i] = SOUND_IOP_DATA_PLAYSIZE[i];
        EXT_Info->LSN[i] = SOUND_IOP_DATA_LSN[i];
        EXT_Info->FileID[i] = SOUND_IOP_DATA_ID[i];
        EXT_Info->FileSeek[i] = SOUND_IOP_DATA_SEEK[i];
    }
}

/*
================
SOUND_GetNextInfoCounter

Returns the next 8-bit request tag counter for IOP file info queries and advances it.
================
*/
u_char SOUND_GetNextInfoCounter()
{
    u_char a;    // our name

    a = SOUND_GetInfoCounter;
    SOUND_GetInfoCounter++;
    return a;
}

/*
================
SOUND_GetNextFileIDCounter

Returns the next auto-allocated file ID and advances the counter, wrapping past 0xFFFFFFFF back to 0.
================
*/
u_int SOUND_GetNextFileIDCounter()
{
    int a;

    a = SOUND_SetFileIDCounter;
    SOUND_SetFileIDCounter++;
    if (SOUND_SetFileIDCounter == 0xFFFFFFFF) {
        SOUND_SetFileIDCounter = 0;
    }

    return a;
}

/*
================
SOUND_ReturnFileInfo

Copies the latest file metadata returned by the IOP into FileInfo and returns its request counter.
================
*/
u_char SOUND_ReturnFileInfo(SOUND_FILE_INFO *FileInfo)
{
    FileInfo->LSN = SOUND_FILE_LSN;
    FileInfo->Size = SOUND_FILE_SIZE;
    FileInfo->Source = SOUND_FILE_SOURCE;
    FileInfo->Counter = SOUND_FILE_COUNTER;
    return SOUND_FILE_COUNTER;
}

/*
================
SOUND_SetEEWriteAddress

Sets the current EE memory write address on both EE and IOP for subsequent sound transfers.
================
*/
void SOUND_SetEEWriteAddress(u_int eeaddr)
{
    SOUND_EEAddrSet = 1;
    SOUND_EE_ADDR = eeaddr;

    SOUND_StartCommand(49);
    SOUND_AddLongData(eeaddr);
    SOUND_EndCommand();
}

/*
================
SOUND_SetIOPWriteAddress

Sets the current IOP memory write address on both EE and IOP for subsequent sound transfers.
================
*/
void SOUND_SetIOPWriteAddress(u_int iopaddr)
{
    SOUND_IOPAddrSet = 1;
    SOUND_IOP_ADDR = iopaddr;

    SOUND_StartCommand(50);
    SOUND_AddLongData(iopaddr);
    SOUND_EndCommand();
}

/*
================
SOUND_GetFileIDInfo

Requests file information from the IOP for a registered file ID and returns the counter value tagging the request.
================
*/
u_char SOUND_GetFileIDInfo(int FileID)
{
    const u_char counter = SOUND_GetNextInfoCounter();    // our name

    SOUND_StartCommand(51);
    SOUND_AddData(counter);
    SOUND_AddLongData(FileID);
    SOUND_EndCommand();

    return counter;
}

/*
================
SOUND_TransIOPToSPU

Marks a user transfer as pending and queues a command to copy audio data from IOP memory to SPU2 memory.
================
*/
void SOUND_TransIOPToSPU(u_int IOPAddress, u_int SPUAddress, u_int Size)
{
    SOUND_USER_TRANSFER_STATUS = 2;
    SOUND_StartCommand(52);
    SOUND_AddLongData(IOPAddress);
    SOUND_AddLongData(SPUAddress);
    SOUND_AddLongData(Size);
    SOUND_EndCommand();
}

/*
================
SOUND_RestartFromCDError

Queues a command telling the IOP sound server to resume loading after a CD/DVD error.
================
*/
void SOUND_RestartFromCDError()
{
    SOUND_StartCommand(53);
    SOUND_EndCommand();
}

/*
================
SOUND_CheckCDError

Queues a command asking the IOP sound server to check for CD/DVD errors.
================
*/
void SOUND_CheckCDError()
{
    SOUND_StartCommand(55);
    SOUND_EndCommand();
}

/*
================
SOUND_EXTERNAL_CDErrorPause

Queues a command telling the IOP sound server to pause external loading while handling a CD/DVD error.
================
*/
void SOUND_EXTERNAL_CDErrorPause()
{
    SOUND_StartCommand(54);
    SOUND_EndCommand();
}

/*
================
SOUND_EXTERNAL_CDErrorRestart

Tells the IOP sound server to resume external loading after a CD error.
================
*/
void SOUND_EXTERNAL_CDErrorRestart()
{
    SOUND_StartCommand(56);
    SOUND_EndCommand();
}

int ierror = 0;
int eerror = 0;

/*
================
SOUND_HandleCDErrors

Monitors IOP CD error flags, logs error and recovery notices, and restarts streaming once the disc is valid again.
Returns -1 while a CD error is active, -2 while an internal CD recovery error is pending, or 0 otherwise.
================
*/
int SOUND_HandleCDErrors()
{
    if (SOUND_CD_ERROR == 1) {
        if (eerror == 0) {
            scePrintf("\nMultiStream CD Error detected. All audio streams are now paused\n");
        }
        eerror = SOUND_CD_ERROR;

        SOUND_CheckCDError();

        SOUND_GetStatus(-1, 0);

        while (SOUND_FlushIOPCommand(0) < 0) {
        }
        if (SOUND_CD_STAT == 0) {
            scePrintf("CD is valid. IOP will now request last stream again..\n");

            SOUND_RestartFromCDError();
            SOUND_FlushIOPCommand(0);
        }
    } else {
        eerror = 0;
    }

    if (ierror == 1 && SOUND_CD_IERROR == 0) {
        scePrintf("Data requested during CD error is loaded\n");
        scePrintf("MultiStream fully functional again\n");
    }

    ierror = SOUND_CD_IERROR;

    if (SOUND_CD_ERROR == 1) {
        return -1;
    }
    if (SOUND_CD_IERROR == 1) {
        return -2;
    }

    return 0;
}

/*
================
SOUND_ModifyEETransferAddress

Updates the EE destination address for transfers on a stream channel on the IOP.
Returns 0 on success, or -1 if channel is out of range.
================
*/
int SOUND_ModifyEETransferAddress(int channel, u_int addr)
{
    if (channel < 0 || channel >= SOUND_LastStream) {
        return -1;
    }

    SOUND_StartCommand(66);
    SOUND_AddData(channel);
    SOUND_AddLongData(addr);
    SOUND_EndCommand();

    return 0;
}

/*
================
SOUND_SFXDisableKeyOn

Tells the IOP sound server not to key on sound effects automatically when they are started.
================
*/
void SOUND_SFXDisableKeyOn()
{
    SOUND_StartCommand(62);
    SOUND_AddData(1);
    SOUND_EndCommand();
}

/*
================
SOUND_SFXEnableKeyOn

Re-enables automatic key-on for sound effects on the IOP sound server.
================
*/
void SOUND_SFXEnableKeyOn()
{
    SOUND_StartCommand(62);
    SOUND_AddData(0);
    SOUND_EndCommand();
}

/*
================
SOUND_KeyOnChannel

Keys on a hardware SPU2 channel on the IOP. Returns 0 on success, or -1 if SPUChan is outside 0 to 47.
================
*/
int SOUND_KeyOnChannel(int SPUChan)
{
    if (SPUChan < 0 || SPUChan >= 48) {
        return -1;
    }

    SOUND_StartCommand(63);
    SOUND_AddData(SPUChan);
    SOUND_EndCommand();

    return 0;
}

/*
================
SOUND_SetOutputPCM

Switches the IOP digital audio output mode to PCM.
================
*/
void SOUND_SetOutputPCM()
{
    SOUND_StartCommand(65);
    SOUND_AddData(0);
    SOUND_EndCommand();
}

/*
================
SOUND_SetOutputBitStream

Switches the IOP digital audio output mode to bitstream.
================
*/
void SOUND_SetOutputBitStream()
{
    SOUND_StartCommand(65);
    SOUND_AddData(1);
    SOUND_EndCommand();
}

/*
================
SOUND_AppendStream

Appends a registered file to a stream channel on the IOP.
Returns 0 on success, -1 if stream is out of range, or -2 if flag is neither 0 nor 1.
================
*/
int SOUND_AppendStream(int stream, int fileID, int flag)
{
    if (stream < 0 || stream >= SOUND_LastStream) {
        return -1;
    }

    if (flag != 0 && flag != 1) {
        return -2;
    }

    SOUND_StartCommand(67);
    SOUND_AddData(stream);
    SOUND_AddLongData(fileID);
    SOUND_AddData(flag);
    SOUND_EndCommand();
    return 0;
}

/*
================
SOUND_StreamAddSPUChannel

Attaches an additional SPU channel with the given left and right volumes to an active stream channel on the IOP.
Returns 0 on success, -1 if SPUChan is out of range, or -2 if StrmChan is out of range.
================
*/
int SOUND_StreamAddSPUChannel(int StrmChan, int SPUChan, int VolL, int VolR)
{
    if (SPUChan < 0 || SPUChan >= 48) {
        return -1;
    }

    if (StrmChan < 0 || StrmChan >= SOUND_LastStream) {
        return -2;
    }

    SOUND_StartCommand(64);
    SOUND_AddData(StrmChan);
    SOUND_AddData(SPUChan);
    SOUND_AddData(VolL);
    SOUND_AddData(VolR);
    SOUND_EndCommand();
    return 0;
}

/*
================
SOUND_SetStreamLoadSource

Selects the data load source (0 or 1) for a stream channel on the IOP.
Returns 0 on success, -1 if stream is out of range, or -2 if source is neither 0 nor 1.
================
*/
int SOUND_SetStreamLoadSource(int stream, int source)
{
    if (stream < 0 || stream >= SOUND_LastStream) {
        return -1;
    }

    if (source != 0 && source != 1) {
        return -2;
    }

    SOUND_StartCommand(68);
    SOUND_AddData(stream);
    SOUND_AddData(source);
    SOUND_EndCommand();
    return 0;
}

/*
================
SOUND_InitPCMPlayback

Initialises PCM playback on the IOP using a stream channel, data format and mono or stereo setting. Always returns 0.
================
*/
int SOUND_InitPCMPlayback(int stream, int format, int stereo)
{
    SOUND_StartCommand(69);
    SOUND_AddData(stream);
    SOUND_AddData(format);
    SOUND_AddData(stereo);
    SOUND_EndCommand();
    return 0;
}

/*
================
SOUND_InitPCMPlaybackNoStream

Initialises unstreamed PCM or bitstream playback on the IOP with a buffer size that is a multiple of 2048 bytes and at least 2048 bytes.
Returns 0 on success, or -1 if size is invalid or mode is neither 0 (PCM) nor 2 (bitstream).
================
*/
int SOUND_InitPCMPlaybackNoStream(u_int size, u_int mode)
{
    if (size < 2048) {
        scePrintf("SOUND_InitPCMPlayBackNoStream\n");
        scePrintf("Size 0x%x is too small. Must be 2048 or greater\n", size);
        return -1;
    }

    if ((size & 0x7FF) != 0) {
        scePrintf("SOUND_InitPCMPlayBackNoStream\n");
        scePrintf("Size 0x%x is not a multiple of 2048\n", size);
        return -1;
    }

    if (mode != 0 && mode != 2) {
        scePrintf("SOUND_InitPCMPlayBackNoStream\n");
        scePrintf("Mode (0x%x) is neither SOUND_PCM or SOUND_BITSTREAM\n", mode);
        return -1;
    }

    SOUND_StartCommand(77);
    SOUND_AddLongData(size);
    SOUND_AddData(mode);
    SOUND_EndCommand();
    return 0;
}

/*
================
SOUND_ClosePCMPlayback

Closes PCM playback on the IOP sound server.
================
*/
void SOUND_ClosePCMPlayback()
{
    SOUND_StartCommand(79);
    SOUND_EndCommand();
}

/*
================
SOUND_PlayPCM

Starts PCM playback on the IOP sound server.
================
*/
void SOUND_PlayPCM()
{
    SOUND_StartCommand(75);
    SOUND_EndCommand();
}

/*
================
SOUND_StopPCM

Stops PCM playback on the IOP sound server.
================
*/
void SOUND_StopPCM()
{
    SOUND_StartCommand(76);
    SOUND_EndCommand();
}

/*
================
SOUND_GetPCMInfo

Copies the cached IOP PCM playback status, buffer address, size and current position into PCMInfo.
================
*/
void SOUND_GetPCMInfo(SOUND_PCM_INFO *PCMInfo)
{
    PCMInfo->Status = SOUND_PCM_STATUS;
    PCMInfo->IOPAddress = SOUND_PCM_IOP_ADDR;
    PCMInfo->Size = SOUND_PCM_SIZE;
    PCMInfo->IOPCurrent = SOUND_PCM_CURRENT_ADDR;
}

/*
================
SOUND_SetPCMType

Sets the sample format and mono or stereo mode for PCM playback on the IOP sound server.
================
*/
void SOUND_SetPCMType(int Format, int Stereo)
{
    SOUND_StartCommand(70);
    SOUND_AddData(Format);
    SOUND_AddData(Stereo);
    SOUND_EndCommand();
}

/*
================
SOUND_SetPCMVolume

Sets the left and right playback volumes for PCM audio on the IOP sound server.
================
*/
void SOUND_SetPCMVolume(int VolL, int VolR)
{
    SOUND_StartCommand(72);
    SOUND_AddData(VolL);
    SOUND_AddData(VolR);
    SOUND_EndCommand();
}

/*
================
SOUND_SetGroupMasterVolume

Sets the left and right master volumes for a sound group and updates all active channels in that group.
Returns 0 on success, -1 if group is invalid, -2 if VolL exceeds 4096, or -3 if VolR exceeds 4096.
================
*/
int SOUND_SetGroupMasterVolume(u_int group, u_int VolL, u_int VolR)
{
    if ((group >> 16) > 4 || group == 0) {
        scePrintf("SOUND_SetGroupMasterVolume\n");
        scePrintf("Group 0x%x out of range\n", group >> 16);
        return -1;
    }

    if (VolL > 4096) {
        scePrintf("SOUND_SetGroupMasterVolume\n");
        scePrintf("Left Volume (0x%x) out of range\n", VolL);
        return -2;
    }

    if (VolR > 4096) {
        scePrintf("SOUND_SetGroupMasterVolume\n");
        scePrintf("Right Volume (0x%x) out of range\n", VolR);
        return -3;
    }

    SOUND_MasterVolumeLeft[(group >> 16) - 1] = VolL;
    SOUND_MasterVolumeRight[(group >> 16) - 1] = VolR;
    SOUND_MixVolumes(group);
    return 0;
}

/*
================
SOUND_GetGroupMasterVolume

Returns the master volume for a group with the left channel in the upper 16 bits and the right in the lower 16 bits, or -1 if group is invalid.
================
*/
int SOUND_GetGroupMasterVolume(u_int group)
{
    int VolLR;

    if ((group >> 16) > 4 || group == 0) {
        scePrintf("Error: SOUND_GetGroupMasterVolume\n");
        scePrintf("Group value 0x%x not a master group number\n", group);
        return -1;
    }

    VolLR = SOUND_MasterVolumeLeft[(group >> 16) - 1] << 16;
    VolLR |= SOUND_MasterVolumeRight[(group >> 16) - 1];
    return VolLR;
}

/*
================
SOUND_MixVolumes

Recomputes and sends the scaled volume to the IOP for every active SPU channel belonging to the given master volume group.
================
*/
void SOUND_MixVolumes(int group)
{
    int i;

    for (i = 0; i < 48; i++) {
        if (SOUND_SPU_MasterVol[i] == group && SOUND_SPUKeyStatus[i] != 0) {
            SOUND_MixVol(group, i);
            SOUND_StartCommand(2);
            SOUND_AddData(i);
            SOUND_AddData(SOUND_MasterL);
            SOUND_AddData(SOUND_MasterR);
            SOUND_EndCommand();
        }
    }
}

/*
================
SOUND_SetChannelMasterVolumeGroup

Assigns an SPU channel to a master volume group.
================
*/
void SOUND_SetChannelMasterVolumeGroup(int SPUChan, u_int group)
{
    SOUND_SPU_MasterVol[SPUChan] = group;
}

/*
================
SOUND_MixVol

Scales the left and right volumes of SPU channel i by the master volume of group, storing the results in SOUND_MasterL and SOUND_MasterR.
================
*/
void SOUND_MixVol(int group, int i)
{
    group >>= 16;
    group--;

    SOUND_MasterL = SOUND_ScaleVol(SOUND_MasterVolumeLeft[group], SOUND_VolL[i]);
    SOUND_MasterR = SOUND_ScaleVol(SOUND_MasterVolumeRight[group], SOUND_VolR[i]);
}

/*
================
SOUND_SetSPUChannelVolume

Sets the left and right volumes for an SPU channel, scaling them through its master volume group when one is assigned.
================
*/
void SOUND_SetSPUChannelVolume(int SPUChan, short VolL, short VolR)
{
    int group;

    group = SOUND_SPU_MasterVol[SPUChan];
    if (group == 0) {
        SOUND_MasterL = VolL;
        SOUND_MasterR = VolR;
        return;
    }

    SOUND_VolL[SPUChan] = VolL;
    SOUND_VolR[SPUChan] = VolR;
    SOUND_MixVol(group, SPUChan);
}

/*
================
SOUND_ScaleVol

Scales a channel volume by a 12-bit master mix volume, preserving SPU phase inversion for values at or above 0x4000.
================
*/
int SOUND_ScaleVol(int MixVol, int ChanVol)
{
    int phaseflag = 0;

    if (ChanVol >= 0x4000) {
        ChanVol = 0x7FFF - ChanVol;
        phaseflag = 1;
    }

    ChanVol = (ChanVol * MixVol) / 4096;
    if (phaseflag == 1) {
        ChanVol = 0x7FFF - ChanVol;
    }

    return ChanVol;
}

/*
================
SOUND_GetWAVHeaderInfo

Reads the data size, header offset and stereo flag from a WAV header at addr into WAVInfo.
================
*/
void SOUND_GetWAVHeaderInfo(u_int addr, SOUND_WAV_INFO *WAVInfo)
{
    int st;

    WAVInfo->Size = ((SOUND_WAV_HEADER *) addr)->dataHdr.chunkSize;
    WAVInfo->Offset = 44;
    st = ((SOUND_WAV_HEADER *) addr)->fmtHdr.channel;
    if (st == 1) {
        WAVInfo->Stereo = 0;
    } else if (st == 2) {
        WAVInfo->Stereo = 1;
    } else {
        scePrintf("SOUND_GetWAVHeaderinfo\n");
        scePrintf("Not sure if data is Stereo or Mono\n");
        scePrintf("May not be a valid WAV header?\n");
        WAVInfo->Stereo = 0x1234;
    }
}

/*
================
SOUND_SetStreamStartPosition

Sets the starting byte offset for stream i on the IOP. Returns 0 on success or -1 if the stream index is out of range.
================
*/
int SOUND_SetStreamStartPosition(int i, u_int offset)
{
    if (i >= SOUND_LastStream) {
        scePrintf(">>>>> Error: SOUND_SetStreamStartPosition\n");
        scePrintf("Stream Channel (%d) out of range\n", i);
        scePrintf("Call SOUND_SetMaxStreamLimit to allow more\n");
        return -1;
    }

    SOUND_StartCommand(74);
    SOUND_AddData(i);
    SOUND_AddLongData(offset);
    SOUND_EndCommand();
    return 0;
}

/*
================
SOUND_SetWaitUpdate

Records the current IOP update counter from uncached memory so SOUND_CheckForUpdate can detect when the IOP finishes an update.
================
*/
void SOUND_SetWaitUpdate()
{
    int *ssp = (int *) ((u_int) SOUND_MSUpdate | 0x20000000);

    SOUND_CurrentMSUpdate = *ssp;
}

/*
================
SOUND_CheckForUpdate

Checks whether the IOP has advanced its update counter in uncached memory.
Updates the saved counter and returns 1 if so, or 0 otherwise.
================
*/
int SOUND_CheckForUpdate()
{
    // volatile: the I/O processor writes this counter; the address leads past the cache
    volatile int *ssp = (volatile int *) ((u_int) SOUND_MSUpdate | 0x20000000);

    if (*ssp != SOUND_CurrentMSUpdate) {
        SOUND_CurrentMSUpdate = *ssp;
        return 1;
    }

    return 0;
}

/*
================
SOUND_InitWaitUpdate

Tells the IOP sound server where to write its update counter in EE memory.
================
*/
void SOUND_InitWaitUpdate()
{
    SOUND_StartCommand(73);
    SOUND_AddLongData((u_int) SOUND_MSUpdate);
    SOUND_EndCommand();
}

/*
================
SOUND_WaitForFileToLoad

Waits until a stream finishes loading, servicing IOP load requests and CD errors on each update.
When flag is 0 it enables and later disables the IOP update counter; a non-zero upper byte in chan restricts servicing to that stream.
Returns 0 when done, or -1 if the stream channel is out of range.
================
*/
int SOUND_WaitForFileToLoad(u_int chan, int flag)
{
    SOUND_STREAM_INFO buffer;
    SOUND_STREAM_INFO *StreamInfo;
    int a;
    int chanflag;

    chanflag = (chan & 0xFF00) >> 8;
    chan &= 0xFF;

    if (chan >= SOUND_LastStream) {
        scePrintf(">>>>> ERROR: SOUND_WaitforFileToLoad\n");
        scePrintf("Stream channel 0x%x out of range\n", chan);
        return -1;
    }

    StreamInfo = &buffer;

    a = SOUND_CheckRPCStatus();
    while (a == 1) {
        a = SOUND_CheckRPCStatus();
    }

    if (flag == 0) {
        SOUND_InitWaitUpdate();
        SOUND_FlushIOPCommand(0);
    }

    SOUND_SetWaitUpdate();
    SOUND_GetStreamInfo(chan, StreamInfo);
    while (StreamInfo->Status == 1) {
        if (SOUND_CheckForUpdate() == 1) {
            a = SOUND_GetLoadRequest();
            if (a != -1) {
                if (chanflag == 0 || a == chan) {
                    SOUND_GetStatus(a, 0);
                }
            }
            SOUND_FlushIOPCommand(0);
            SOUND_HandleCDErrors();
            SOUND_GetStreamInfo(chan, StreamInfo);
        }
    }
    if (flag == 0) {
        SOUND_CloseWaitUpdate();
        SOUND_FlushIOPCommand(0);
    }

    return 0;
}

/*
================
SOUND_CloseWaitUpdate

Clears the EE update counter address on the IOP sound server so it stops writing updates.
================
*/
void SOUND_CloseWaitUpdate()
{
    SOUND_StartCommand(73);
    SOUND_AddLongData(0);
    SOUND_EndCommand();
}

/*
================
SOUND_StreamIgnoreVAGPitch

Tells the IOP sound server to ignore the VAG header pitch for a stream channel.
Returns 0 on success, or -1 if the channel is out of range.
================
*/
int SOUND_StreamIgnoreVAGPitch(int i)
{
    if (i >= SOUND_LastStream) {
        scePrintf(">>>>> Error: SOUND_StreamIgnoreVAGPitch\n");
        scePrintf("Stream Channel (%d) out of range\n", i);
        scePrintf("Call SOUND_SetMaxStreamLimit to allow more\n");
        return -1;
    }

    SOUND_StartCommand(78);
    SOUND_AddData(i);
    SOUND_EndCommand();
    return 0;
}

/*
================
SOUND_ReadyToLoad

Checks whether the IOP has a pending external load request ready to be served.
Returns 0 when the destination is 124, 1 for a new load request, or -1 if none is pending.
================
*/
int SOUND_ReadyToLoad()
{
    SOUND_EXTERNAL_INFO buf;

    if (SOUND_IOP_REQUEST_LOAD == -1) {
        SOUND_TempStream = SOUND_IOP_REQUEST_LOAD;
        return -1;
    }

    SOUND_GetEXTERNALInfo(&buf);
    if (buf.Destination == 124) {
        SOUND_TempStream = SOUND_IOP_REQUEST_LOAD;
        SOUND_TempCounter = SOUND_IOP_DATA_CHECK;
        return 0;
    }

    if (SOUND_TempCounter == SOUND_IOP_DATA_CHECK) {
        return -1;
    }

    SOUND_TempStream = SOUND_IOP_REQUEST_LOAD;
    SOUND_TempCounter = SOUND_IOP_DATA_CHECK;
    return 1;
}

/*
================
SOUND_LoadComplete

Checks whether the IOP's current external load request still matches the one recorded by SOUND_ReadyToLoad.
Fills EXT_Info and returns 0 when they match, or returns -1 otherwise.
================
*/
int SOUND_LoadComplete(SOUND_EXTERNAL_INFO *EXT_Info)
{
    SOUND_GetEXTERNALInfo(EXT_Info);

    if (SOUND_IOP_REQUEST_LOAD == SOUND_TempStream && SOUND_IOP_DATA_CHECK == SOUND_TempCounter) {
        EXT_Info->StreamRequest = SOUND_IOP_REQUEST_LOAD;
        EXT_Info->RequestCount = SOUND_IOP_DATA_CHECK;
        return 0;
    }

    return -1;
}

/*
================
SOUND_Init_EE_DTS

Reports that DTS encoding is disabled in this build instead of initialising it.
================
*/
int SOUND_Init_EE_DTS(u_int DTSMode, int quality)
{
    SOUND_DisplayDTSMessage();
    return 0;
}

/*
================
SOUND_SetDTSMode

Reports that DTS mode cannot be changed because DTS encoding is disabled in this build.
================
*/
void SOUND_SetDTSMode(int mode, int flag)
{
    scePrintf("ERROR: SOUND_SetDTSMode\n");
    SOUND_DisplayDTSMessage();
}

/*
================
SOUND_GetDTSStatus

Reports that DTS status is unavailable because DTS encoding is disabled in this build.
================
*/
int SOUND_GetDTSStatus()
{
    scePrintf("ERROR: SOUND_GetDTSStatus\n");
    SOUND_DisplayDTSMessage();
    return 0;
}

/*
================
SOUND_DTS_Thread

Entry point for the DTS RPC thread; reports an error because DTS encoding is disabled in this build.
================
*/
void SOUND_DTS_Thread()
{
    scePrintf("ERROR: SOUND_DTS_Thread\n");
    SOUND_DisplayDTSMessage();
}

/*
================
SOUND_CreateDTS_RPCThread

Reports that the DTS RPC thread cannot be created because DTS encoding is disabled in this build.
================
*/
int SOUND_CreateDTS_RPCThread()
{
    scePrintf("ERROR: SOUND_CreateDTS_RPCThread\n");
    SOUND_DisplayDTSMessage();
    return 1;
}

/*
================
DTS_RPC

RPC server callback for DTS requests; does nothing and returns NULL because DTS encoding is disabled in this build.
================
*/
void *DTS_RPC(unsigned int command, void *pdata, int size)
{
    return NULL;
}

/*
================
SOUND_DisplayDTSMessage

Prints the notice explaining that DTS encoding is disabled and requires a DTS SDK license.
================
*/
void SOUND_DisplayDTSMessage()
{
    scePrintf("ERROR: SOUND_Init_EE_DTS\n");
    scePrintf("DTS not enabled. Set SOUND_DTS_ENABLE to 1 (in Sound.C)\n");
    scePrintf("The DTS encode routine that you are attempting to call\n");
    scePrintf("is a propriety technology. In order to utilize this\n");
    scePrintf("technology a licensing agreement is required.\n");
    scePrintf("The DTS SDK can be obtained from DTS.\n");
}

/*
================
SOUND_InitFastLoad_RPC

Registers the fast-load SIF RPC server on the current thread and enters the RPC service loop.
================
*/
void SOUND_InitFastLoad_RPC()
{
    int id;    // our name

    id = GetThreadId();
    sceSifSetRpcQueue(&SOUND_rpcqd, id);
    sceSifRegisterRpc(&SOUND_rpcsd, 0x12344321, SOUND_FASTLOAD_RPC, SOUND_rpcarg, NULL, NULL, &SOUND_rpcqd);
    sceSifRpcLoop(&SOUND_rpcqd);
}

/*
================
SOUND_InitFastLoad

Creates and starts the EE fast-load RPC thread using the given stack buffer and tells the IOP to initialise fast loading.
Returns 0 on success or -1 if thread creation fails.
================
*/
int SOUND_InitFastLoad(int ThreadPriority, int addr, int size)
{
    ThreadParam param;

    SOUND_INTERNALStack = (char *) addr;

    param.entry = SOUND_InitFastLoad_RPC;
    param.initPriority = ThreadPriority;
    param.stack = SOUND_INTERNALStack;
    param.stackSize = size;
    param.gpReg = &_gp;

    SOUND_FastLoad.EEStatus = 0;
    SOUND_RPC_th = CreateThread(&param);

    if (SOUND_RPC_th > 0) {
        SOUND_FastLoad.EEStatus = 1;
        StartThread(SOUND_RPC_th, NULL);
        SOUND_FastLoad.IOPStatus = 0;

        SOUND_StartCommand(81);
        SOUND_AddData(0);
        SOUND_AddData(0);
        SOUND_EndCommand();
        return 0;
    }

    scePrintf("SOUND_InitINTERNALFastLoad\n");
    scePrintf("Failed to create thread\n");
    return -1;
}

/*
================
SOUND_SetFastLoadCallback

Registers the user callback invoked when the IOP sends a fast-load RPC request.
================
*/
void SOUND_SetFastLoadCallback(SOUND_RPCFunc callback)
{
    SOUND_UserRPC_Callback = callback;
}

/*
================
SOUND_FASTLOAD_RPC

SIF RPC server handler for IOP fast-load requests. Updates the shared fast-load state, invalidates the data cache on completion notices,
invokes any user callback and returns the reply packet indicating whether the next load may proceed.
================
*/
void *SOUND_FASTLOAD_RPC(unsigned int command, void *pdata, int size)
{
    int ret;
    int addr;

    SOUND_FLoad = 1;

    SOUND_FastLoad.StreamChannel = ((u_int *) pdata)[0];
    SOUND_FastLoad.TotalSize = ((u_int *) pdata)[1];
    SOUND_FastLoad.LoadSize = ((u_int *) pdata)[2];
    SOUND_FastLoad.Status = ((u_int *) pdata)[3];
    SOUND_FastLoad.EEAddress = ((u_int *) pdata)[4];
    SOUND_FastLoad.Counter = ((u_int *) pdata)[5];

    if (SOUND_FastLoad.StreamChannel == 999) {
        InvalidDCache((void *) SOUND_FastLoad.EEAddress, (void *) (SOUND_FastLoad.EEAddress + SOUND_FastLoad.LoadSize - 1));
        return SOUND_packet;
    }

    if (SOUND_UserRPC_Callback != NULL) {
        SOUND_FastLoadInCallback = 1;
        ret = SOUND_UserRPC_Callback();
        addr = ret & 0xFFFFFFF0;
        ret &= 0xF;
        SOUND_packet[1] = addr;
        SOUND_FastLoadInCallback = 0;

        if (ret == 2 || ret == 4) {
            SOUND_FastLoad.AllowLoad = ret;
        }
    }

    if (SOUND_FastLoad.AllowLoad != 2) {
        SOUND_packet[0] = 1;
    } else {
        SOUND_packet[0] = 0;
    }

    if (SOUND_FastLoad.AllowLoad == 3) {
        SOUND_FastLoad.AllowLoad = 2;
    }

    return SOUND_packet;
}

/*
================
SOUND_SetFastLoadMode

Switches the IOP fast-load mode (0, 1, 6 or 7) or updates the local load-permission state (2, 3 or 4).
Returns 0 on success, or -1 if the mode is invalid or the EE fast-load thread has not been initialised.
================
*/
int SOUND_SetFastLoadMode(int type)
{
    if (type == 0 || type == 1 || type == 7 || type == 6) {
        if (SOUND_FastLoad.EEStatus == 1) {
            SOUND_FastLoad.IOPStatus = type;
            SOUND_StartCommand(81);
            SOUND_AddData(1);
            SOUND_AddData(type);
            SOUND_EndCommand();
            if (type != 6 && type != 7) {
                SOUND_FastLoad.AllowLoad = 4;
            }
            return 0;
        } else {
            scePrintf("SOUND_SetINTERNALFastLoad\n");
            scePrintf("EE Thread not initialised\n");
            return -1;
        }
    } else {
        if (type != 2 && type != 3 && type != 4) {
            scePrintf("SOUND_SetINTERNALFastLoad\n");
            scePrintf("type (0x%x) not valid\n", type);
            return -1;
        }

        SOUND_FastLoad.AllowLoad = type;
        return 0;
    }
}

/*
================
SOUND_CloseFastLoad

Stops fast loading on the IOP, removes the SIF RPC server and terminates and deletes the EE fast-load thread.
Returns 0 on success or -1 if fast loading was not active or any teardown step fails.
================
*/
int SOUND_CloseFastLoad()
{
    if (SOUND_FastLoad.EEStatus == 1) {
        SOUND_SetFastLoadMode(0);
        SOUND_FlushIOPCommand(0);
        if (sceSifRemoveRpc(&SOUND_rpcsd, &SOUND_rpcqd) == NULL) {
            scePrintf(">>>>>Error: SOUND_CloseFastLoad\n");
            scePrintf("sceSifRemoveRPC FAILED\n");
            return -1;
        }

        if (TerminateThread(SOUND_RPC_th) == -1) {
            scePrintf(">>>>>Error: SOUND_CloseFastLoad\n");
            scePrintf("TermainateThread FAILED\n");
            return -1;
        }

        if (DeleteThread(SOUND_RPC_th) == -1) {
            scePrintf(">>>>>Error: SOUND_CloseFastLoad\n");
            scePrintf("DeleteThread FAILED\n");
            return -1;
        }

        SOUND_FastLoad.EEStatus = 0;
        return 0;
    }

    scePrintf(">>>>>Error: SOUND_CloseFastLoad\n");
    scePrintf("Can not close FastLoad as it hasn't been started.\n");
    return -1;
}

/*
================
SOUND_GetFastLoadInfo

Copies the current fast-load state into info, retrying if the RPC thread updates it mid-copy when called outside the callback.
Returns the previous value of SOUND_FLoad.
================
*/
int SOUND_GetFastLoadInfo(SOUND_FASTLOAD_INFO *info)
{
    int ret;

    ret = SOUND_FLoad;
    if (SOUND_FastLoadInCallback == 0) {
        do {
            SOUND_FLoad = 0;
            SOUND_CopyFastLoadInfo(info);
        } while (SOUND_FLoad == 1);
    } else {
        SOUND_CopyFastLoadInfo(info);
    }
    return ret;
}

/*
================
SOUND_CopyFastLoadInfo

Copies the fields of SOUND_FastLoad into info, mapping AllowLoad to LoadStatus.
================
*/
void SOUND_CopyFastLoadInfo(SOUND_FASTLOAD_INFO *info)
{
    info->EEStatus = SOUND_FastLoad.EEStatus;
    info->IOPStatus = SOUND_FastLoad.IOPStatus;
    info->StreamChannel = SOUND_FastLoad.StreamChannel;
    info->TotalSize = SOUND_FastLoad.TotalSize;
    info->LoadSize = SOUND_FastLoad.LoadSize;
    info->Status = SOUND_FastLoad.Status;
    info->LoadStatus = SOUND_FastLoad.AllowLoad;
    info->EEAddress = SOUND_FastLoad.EEAddress;
    info->Counter = SOUND_FastLoad.Counter;
}

/*
================
SOUND_AllChannelOutputsOff

Turns off audio output on all channels of the given SPU core.
================
*/
void SOUND_AllChannelOutputsOff(int core)
{
    SOUND_StartCommand(84);
    SOUND_AddData(core);
    SOUND_EndCommand();
}

/*
================
SOUND_AllChannelOutputsOn

Enables audio output on all SPU channels belonging to the given core.
================
*/
void SOUND_AllChannelOutputsOn(int core)
{
    SOUND_StartCommand(83);
    SOUND_AddData(core);
    SOUND_EndCommand();
}

/*
================
SOUND_SetChannelOutputOff

Disables audio output for the given SPU channel.
================
*/
void SOUND_SetChannelOutputOff(int channel)
{
    SOUND_StartCommand(86);
    SOUND_AddData(channel);
    SOUND_EndCommand();
}

/*
================
SOUND_SetChannelOutputOn

Enables audio output for the given SPU channel.
================
*/
void SOUND_SetChannelOutputOn(int channel)
{
    SOUND_StartCommand(85);
    SOUND_AddData(channel);
    SOUND_EndCommand();
}

/*
================
SOUND_IsFreeSPUChannel

Checks whether an SPU channel is currently free. Returns 1 if free, 0 if in use, or -1 if channel is out of range.
================
*/
int SOUND_IsFreeSPUChannel(u_int channel)
{
    if (channel >= 48) {
        return -1;
    }

    if (SOUND_SPUKeyStatus[channel] == 0) {
        return 1;
    }

    return 0;
}

/*
================
SOUND_SetTVOutputOn

Enables audio output to the television on the IOP sound server.
================
*/
void SOUND_SetTVOutputOn()
{
    SOUND_StartCommand(87);
    SOUND_EndCommand();
}

/*
================
SOUND_SetTVOutputOff

Disables audio output to the television on the IOP sound server.
================
*/
void SOUND_SetTVOutputOff()
{
    SOUND_StartCommand(88);
    SOUND_EndCommand();
}

/*
================
SOUND_PausePCM

Pauses PCM audio playback on the IOP sound server.
================
*/
void SOUND_PausePCM()
{
    SOUND_StartCommand(89);
    SOUND_EndCommand();
}

/*
================
SOUND_ResumePCM

Resumes PCM audio playback on the IOP sound server after a pause.
================
*/
void SOUND_ResumePCM()
{
    SOUND_StartCommand(90);
    SOUND_EndCommand();
}

/*
================
SOUND_IOPProcess

Requests an IOP sound status update by forwarding to SOUND_GetStatus.
================
*/
void SOUND_IOPProcess(int AllowLoad, int reqcheck)
{
    SOUND_GetStatus(AllowLoad, reqcheck);
}

/*
================
SOUND_SetChannelVolumeSmooth

Queues a smooth left and right volume change for an SPU channel without applying master volume scaling.
Returns 0 on success, or -1 if the channel is out of range.
================
*/
int SOUND_SetChannelVolumeSmooth(short i, short voll, short volr)
{
    if (i < 0 || i >= 48) {
        scePrintf(">>>>>ERROR:SOUND_SetChannelVolumeSmooth\n");
        scePrintf("SPU Channel 0x%x out of range (needs to be 0-47)\n", i);
        return -1;
    }

    SOUND_StartCommand(96);
    SOUND_AddData(i);
    SOUND_AddData(voll);
    SOUND_AddData(volr);
    SOUND_EndCommand();
    return 0;
}

/*
================
SOUND_SetSwitch

Queues an SPU2 switch bitmask command for the IOP sound server.
================
*/
void SOUND_SetSwitch(u_short coreANDcommand, u_int bitmask)
{
    SOUND_StartCommand(91);
    SOUND_AddData(coreANDcommand);
    SOUND_AddLongData(bitmask);
    SOUND_EndCommand();
}

/*
================
SOUND_SetParam

Queues a 16-bit SPU2 voice or core parameter command for the IOP sound server.
================
*/
void SOUND_SetParam(u_short coreANDcommandANDchannel, u_short value)
{
    SOUND_StartCommand(92);
    SOUND_AddData(coreANDcommandANDchannel);
    SOUND_AddData(value);
    SOUND_EndCommand();
}

/*
================
SOUND_SetAddr

Queues an SPU2 memory address command for the IOP sound server.
================
*/
void SOUND_SetAddr(u_short coreANDcommandANDchannel, u_int address)
{
    SOUND_StartCommand(93);
    SOUND_AddData(coreANDcommandANDchannel);
    SOUND_AddLongData(address);
    SOUND_EndCommand();
}

/*
================
SOUND_SetCoreAttr

Queues an SPU2 core attribute command for the IOP sound server.
================
*/
void SOUND_SetCoreAttr(u_short coreANDcommand, u_short value)
{
    SOUND_StartCommand(94);
    SOUND_AddData(coreANDcommand);
    SOUND_AddData(value);
    SOUND_EndCommand();
}

/*
================
SOUND_BlockTrans

Queues an SPU2 block DMA transfer command from IOP memory on the IOP sound server.
================
*/
void SOUND_BlockTrans(u_short DMAChan, u_short Flags, u_int IOPAddr, u_int Size, u_int Offset)
{
    SOUND_StartCommand(95);
    SOUND_AddData(DMAChan);
    SOUND_AddData(Flags);
    SOUND_AddLongData(IOPAddr);
    SOUND_AddLongData(Size);
    SOUND_AddLongData(Offset);
    SOUND_EndCommand();
}

/*
================
SOUND_GetLoadRequest

Returns the stream index currently requested for loading by the IOP, or -1 if none is pending.
================
*/
int SOUND_GetLoadRequest()
{
    return SOUND_IOP_REQUEST_LOAD;
}

/*
================
SOUND_GetEXTERNALChecksum

Returns the current external data load checksum reported by the IOP.
================
*/
int SOUND_GetEXTERNALChecksum()
{
    return SOUND_IOP_DATA_CHECK;
}

/*
================
SOUND_GetIOPCounter

Returns the current IOP update counter cached on the EE.
================
*/
u_int SOUND_GetIOPCounter()
{
    return SOUND_IOP_COUNTER;
}

/*
================
SOUND_GetSPUAddress

Returns the current SPU write address.
================
*/
u_int SOUND_GetSPUAddress()
{
    return SOUND_SPU_ADDR;
}

/*
================
SOUND_GetIOPAddress

Returns the current IOP write address.
================
*/
u_int SOUND_GetIOPAddress()
{
    return SOUND_IOP_ADDR;
}

/*
================
SOUND_GetEEAddress

Returns the current EE write address.
================
*/
u_int SOUND_GetEEAddress()
{
    return SOUND_EE_ADDR;
}

/*
================
SOUND_InitMultiChannelPitch

Begins a batch pitch change with the given target pitch and first SPU channel.
Returns 0 on success, or -1 if SPUChannel is out of range.
================
*/
int SOUND_InitMultiChannelPitch(u_int SPUChannel, u_short Pitch)
{
    if (SPUChannel >= 48) {
        scePrintf(">>>>> ERROR: SOUND_InitMultiChannelPitch\n");
        scePrintf("SPU Channel (%d) out of range. Must be 0-47\n", SPUChannel);
        return -1;
    }

    SOUND_MCCore0 = 0;
    SOUND_MCCore1 = 0;
    SOUND_MCPitch = Pitch;
    if (SPUChannel < 24) {
        SOUND_MCCore0 = 1 << SPUChannel;
    } else {
        SOUND_MCCore1 = 1 << (SPUChannel - 24);
    }

    SOUND_MCStatus = 1;
    return 0;
}

/*
================
SOUND_AddMultiChannelPitch

Adds another SPU channel to the pending multi-channel pitch change.
Returns 0 on success, or -1 if SOUND_InitMultiChannelPitch has not been called or SPUChannel is out of range.
================
*/
int SOUND_AddMultiChannelPitch(u_int SPUChannel)
{
    if (SOUND_MCStatus != 1) {
        scePrintf(">>>>> ERROR: SOUND_AddMultiChannelPitch\n");
        scePrintf("SOUND_InitMultiChannelPitch not called\n");
        return -1;
    }

    if (SPUChannel >= 48) {
        scePrintf(">>>>> ERROR: SOUND_AddMultiChannelPitch\n");
        scePrintf("SPU channel %d out of range (must be 0-47\n", SPUChannel);
        return -1;
    }

    if (SPUChannel < 24) {
        SOUND_MCCore0 |= 1 << SPUChannel;
    } else {
        SOUND_MCCore1 |= 1 << (SPUChannel - 24);
    }

    return 0;
}

/*
================
SOUND_SetMultiChannelPitch

Sends the queued multi-channel pitch change to the IOP and finishes the batch.
Returns 0 on success, or -1 if SOUND_InitMultiChannelPitch has not been called.
================
*/
int SOUND_SetMultiChannelPitch()
{
    if (SOUND_MCStatus != 1) {
        scePrintf(">>>>> ERROR: SOUND_SetMultiChannelPitch\n");
        scePrintf("SOUND_InitMultiChannelPitch not called\n");
        return -1;
    }

    SOUND_StartCommand(97);
    SOUND_AddData(SOUND_MCPitch);
    SOUND_AddLongData(SOUND_MCCore0);
    SOUND_AddLongData(SOUND_MCCore1);
    SOUND_EndCommand();

    SOUND_MCStatus = 0;
    return 0;
}

/*
================
SOUND_CheckRPCStatus

Returns whether a SIF RPC command transfer to the IOP is currently in progress.
================
*/
int SOUND_CheckRPCStatus()
{
    return SOUND_TransFlag[0];
}

/*
================
SOUND_SetThreadPriority

Sets the IOP sound thread priority, queueing a command if streaming is already initialised or saving it for initialisation.
Returns 0 on success, or -1 if priority is outside 0 to 126.
================
*/
int SOUND_SetThreadPriority(int priority)
{
    if (priority < 0 || priority > 126) {
        scePrintf(">>>>>Error: SOUND_SetThreadPriority\n");
        scePrintf("Thread priority (%d) out of range\n", priority);
        scePrintf("Value must range from 0->126\n");
        return -1;
    }

    if (SOUND_StreamInit == 1) {
        SOUND_StartCommand(98);
        SOUND_AddData(priority);
        SOUND_EndCommand();
    } else {
        SOUND_IOPThreadPriority = priority;
    }

    return 0;
}

/*
================
SOUND_GetChannelSPUAddress

Returns the cached current SPU playback address of an SPU channel, or 0 if SPUChannel is out of range.
================
*/
u_int SOUND_GetChannelSPUAddress(u_int SPUChannel)
{
    if (SPUChannel >= 48) {
        scePrintf(">>>>> ERROR: SOUND_GetChannelSPUAddress\n");
        scePrintf("SPU channel %d out of range (must be 0-47)\n", SPUChannel);
        return 0;
    }

    return SOUND_SPU_NAX[SPUChannel];
}

/*
================
SOUND_SetStreamPriority

Sets the playback priority for a stream channel, or 0x100 to restore the default priority.
Returns 0 on success, or -1 if i or priority is out of range.
================
*/
int SOUND_SetStreamPriority(u_int i, u_int priority)
{
    if (i >= SOUND_LastStream) {
        scePrintf(">>>>> Error: SOUND_SetStreamPriority\n");
        scePrintf("Stream Channel (%d) out of range\n", i);
        scePrintf("Call SOUND_SetMaxStreamLimit to allow more\n");
        return -1;
    }

    if (priority > 0x100) {
        scePrintf(">>>>> Error: SOUND_SetStreamPriority\n");
        scePrintf("Priority %d out of range. Must be from 0-0x100\n", priority);
        scePrintf("0x100 will force stream to use default priority setting\n");
        return -1;
    }

    SOUND_STREAM_PRIORITY[i] = priority | 0x8000;

    SOUND_StartCommand(100);
    SOUND_AddData(i);
    SOUND_AddData(priority);
    SOUND_EndCommand();
    return 0;
}

/*
================
SOUND_GetChannelSPUVolume

Returns the cached volume of an SPU channel with the left volume in the upper 16 bits and the right in the lower 16 bits,
or 0x5A5A5A5A if SPUChannel is out of range.
================
*/
u_int SOUND_GetChannelSPUVolume(u_int SPUChannel)
{
    u_int Vol;

    if (SPUChannel >= 48) {
        scePrintf("SOUND_GetChannelSPUVolume\n");
        scePrintf("SPU Channel %d out of range\n", SPUChannel);
        scePrintf("Must range from 0-47\n");
        return 0x5A5A5A5A;
    }

    Vol = SOUND_VolL[SPUChannel] << 16;
    Vol |= SOUND_VolR[SPUChannel];
    return Vol;
}

/*
================
SOUND_PauseSPUChannels

Pauses playback on a range of SPU channels from First to Last inclusive.
Returns 0 on success, -1 if First is out of range, -2 if Last is out of range, or -3 if Last is less than First.
================
*/
int SOUND_PauseSPUChannels(u_int First, u_int Last)
{
    if (First >= 48) {
        return -1;
    }
    if (Last >= 48) {
        return -2;
    }
    if (Last < First) {
        return -3;
    }

    SOUND_StartCommand(101);
    SOUND_AddData(First);
    SOUND_AddData(Last);
    SOUND_EndCommand();
    return 0;
}

/*
================
SOUND_ResumeSPUChannels

Resumes playback on a range of SPU channels from First to Last inclusive.
Returns 0 on success, -1 if First is out of range, -2 if Last is out of range, or -3 if Last is less than First.
================
*/
int SOUND_ResumeSPUChannels(u_int First, u_int Last)
{
    if (First >= 48) {
        return -1;
    }
    if (Last >= 48) {
        return -2;
    }
    if (Last < First) {
        return -3;
    }

    SOUND_StartCommand(102);
    SOUND_AddData(First);
    SOUND_AddData(Last);
    SOUND_EndCommand();
    return 0;
}

/*
================
SOUND_SetSPUChannelRelease

Sets the hardware ADSR2 release rate for an SPU channel.
Returns 0 on success, -1 if ReleaseRate exceeds 31, or -2 if SPUChannel is out of range.
================
*/
int SOUND_SetSPUChannelRelease(u_int SPUChannel, u_int ReleaseRate)
{
    u_int chan;

    if (ReleaseRate >= 32) {
        return -1;
    }
    if (SPUChannel >= 48) {
        return -2;
    }

    chan = SPUChannel % 24;
    chan <<= 1;
    SPUChannel /= 24;
    ReleaseRate |= 0x1FC0;
    SOUND_SetParam(SPUChannel | chan | 0x400, ReleaseRate);
    return 0;
}

/*
================
SOUND_SetEffectBufferAddress

Sets the two SPU2 hardware effect buffer end addresses on the EE and IOP, falling back to 0x1FFFFF and 0x1DFFFF when address1 is 0.
Returns 0 on success, -1 or -2 if address1 or address2 fails the 0x1FFFF alignment mask, or -3 if both addresses are equal.
================
*/
int SOUND_SetEffectBufferAddress(u_int address1, u_int address2)
{
    u_int a;

    if (address1 == 0) {
        address1 = 0x1FFFFF;
        address2 = 0x1DFFFF;
    }

    a = address1 & 0x1FFFF;
    if (a != 0x1FFFF) {
        scePrintf("SOUND_SetEffectBufferAddress\n");
        scePrintf("Address1 (%x) must be aligned to a 2mb value -1\n", address1);
        scePrintf("Example: 2mb = 0x1fffff\n");
        return -1;
    }

    a = address2 & 0x1FFFF;
    if (a != 0x1FFFF) {
        scePrintf("SOUND_SetEffectBufferAddress\n");
        scePrintf("Address2 (%x) must be aligned to a 2mb value -1\n", address2);
        scePrintf("Example: 2mb = 0x1fffff\n");
        return -2;
    }

    if (address1 == address2) {
        scePrintf("SOUND_SetEffectBufferAddress\n");
        scePrintf("Both addresses are the same (0x%x)\n", address1);
        scePrintf("They need to be a minimum of 128K apart\n");
        return -3;
    }

    SOUND_EffectBuffer[0] = address1;
    SOUND_EffectBuffer[1] = address2;

    SOUND_StartCommand(103);
    SOUND_AddLongData(address1);
    SOUND_AddLongData(address2);
    SOUND_EndCommand();

    return 0;
}

/*
================
SOUND_GetEffectBuffersInfo

Fills buffer with the end address, start address and active effect type of both SPU2 hardware effect cores.
================
*/
void SOUND_GetEffectBuffersInfo(SOUND_EFFECT_BUFFER_INFO *buffer)
{
    int i;

    for (i = 0; i < 2; i++) {
        buffer->EndAddress[i] = SOUND_CurrentReverbAddr[i];
        buffer->StartAddress[i] = SOUND_CurrentReverbAddr[i] - SOUND_CurrentReverbSize[i];
        buffer->EffectType[i] = SOUND_CurrentReverb[i];
    }
}

/*
================
SOUND_SetFastLoadNext

Queues the next stream channel to be serviced by fast loading on the IOP.
Returns 0 on success, -1 if i is out of range, or -2 if the EE fast-load thread is not active.
================
*/
int SOUND_SetFastLoadNext(int i)
{
    if (i >= SOUND_LastStream) {
        scePrintf(">>>>> Error: SOUND_SetFastLoadNext\n");
        scePrintf("Stream Channel (%d) out of range\n", i);
        scePrintf("Call SOUND_SetMaxStreamLimit to allow more\n");
        return -1;
    }

    if (SOUND_FastLoad.EEStatus == 1) {
        SOUND_StartCommand(81);
        SOUND_AddData(5);
        SOUND_AddData(i);
        SOUND_EndCommand();
        return 0;
    }

    return -2;
}

/*
================
SOUND_FindSFX_ID

Searches SPU channels from start to end inclusive for an active non-stream channel playing sound effect ID.
Returns the channel index, -1 if none matches, -2 if start is out of range, -3 if end is out of range, or -4 if end is below start.
================
*/
int SOUND_FindSFX_ID(int start, int end, int ID)
{
    int a;
    int stat;

    if (start < 0 || start >= 48) {
        return -2;
    }
    if (end < 0 || end >= 48) {
        return -3;
    }
    if (end < start) {
        return -4;
    }

    for (a = start; a <= end; a++) {
        stat = SOUND_GetStreamChannel(a);
        if (stat == -1) {
            stat = SOUND_GetKeyStatus(a);
            if (SOUND_SFXID[a] == ID && stat != 0) {
                return a;
            }
        }
    }

    return -1;
}

/*
================
SOUND_FindStreamFile_ID

Searches stream channels from start to end inclusive for an active stream playing file ID.
Returns the stream index, -1 if none matches, -2 if start is negative, -3 if end is negative or out of range, or -4 if end is below start.
================
*/
int SOUND_FindStreamFile_ID(int start, int end, int ID)
{
    int a;
    SOUND_STREAM_INFO StreamInfo;

    if (end < start) {
        return -4;
    }
    if (start < 0) {
        return -2;
    }
    if (end < 0) {
        return -3;
    }

    for (a = start; a <= end; a++) {
        if (SOUND_GetStreamInfo(a, &StreamInfo) == -1) {
            scePrintf(">>>>> Error: SOUND_SetFindStreamFile_ID\n");
            scePrintf("Stream Channel (%d) out of range\n", end);
            scePrintf("Call SOUND_SetMaxStreamLimit to allow more\n");
            return -3;
        }
        if (StreamInfo.Status == 1 && StreamInfo.FileID == ID) {
            return a;
        }
    }

    return -1;
}

/*
================
SOUND_ATWinMonOpenFile

Queues a command telling the IOP sound server to open a file by ID via ATWinMon.
================
*/
void SOUND_ATWinMonOpenFile(u_int id)
{
    SOUND_StartCommand(104);
    SOUND_AddLongData(id);
    SOUND_EndCommand();
}

/*
================
SOUND_ATWinMonCloseFile

Queues a command telling the IOP sound server to close a file by ID via ATWinMon.
================
*/
void SOUND_ATWinMonCloseFile(u_int id)
{
    SOUND_StartCommand(105);
    SOUND_AddLongData(id);
    SOUND_EndCommand();
}

/*
================
SOUND_GetHardwareEffectSize

Returns the SPU2 work-area size in bytes for hardware reverb effect type, or -1 if type is 10 or above.
================
*/
int SOUND_GetHardwareEffectSize(int type)
{
    if (type >= 10) {
        scePrintf("SOUND_GetHardwareEffectSize\n");
        scePrintf("Invalid type (0x%x)\n", type);
        return -1;
    }

    return ReverbSizes[type];
}

static u_int SOUND_MemAllocBuffer = 0;

/*
================
SOUND_MemAllocInit

Allocates and initialises the SPU2 memory allocator table with space for up to spaces blocks, ending at SPU address End.
Returns 0 on success, or -1 if the allocator is already initialised or End exceeds 2 MB.
================
*/
int SOUND_MemAllocInit(u_int spaces, u_int End)
{
    int i;
    int n;
    SOUND_MEM_ALLOC *ptr;

    n = spaces + 2;

    if (SOUND_MemAllocBuffer != 0) {
        scePrintf("Error: SOUND_MemAllocInit\n");
        scePrintf("Memory already allocated. Use SOUND_MemAllocClose to free Memory\n");
        return -1;
    }

    if (End > 0x200000) {
        scePrintf("Error: SOUND_MemAllocInit\n");
        scePrintf("RAM End address too large (%d)\n", End);
        scePrintf("Largest possible size = 2*1024*1024\n");
        return -1;
    }

    SOUND_MemAllocBuffer = (u_int) memalign(64, n * sizeof(SOUND_MEM_ALLOC));
    ptr = (SOUND_MEM_ALLOC *) SOUND_MemAllocBuffer;

    for (i = 0; i < n; i++) {
        ptr->Address = 0;
        ptr->Size = 0;
        ptr->Next = i + 1;
        ptr++;
    }

    ptr = (SOUND_MEM_ALLOC *) SOUND_MemAllocBuffer;
    ptr->Size = 0x5010;
    ptr++;
    ptr->Address = End;
    ptr->Next = 1;

    SOUND_MemNextFree = 2;
    SOUND_MemAllocCounter = 0;
    SOUND_MemAllocMax = spaces;
    return 0;
}

/*
================
SOUND_MemAllocClose

Frees the SPU2 memory allocator table. Returns 0 on success, or -1 if the allocator is not initialised.
================
*/
int SOUND_MemAllocClose()
{
    if (SOUND_MemAllocBuffer != 0) {
        free((void *) SOUND_MemAllocBuffer);
        SOUND_MemAllocBuffer = 0;
        return 0;
    }

    return -1;
}

/*
================
SOUND_MemAllocate

Allocates a 64-byte-aligned block of at least Size bytes from SPU2 memory, choosing an exact fit or otherwise the largest free gap.
Returns the SPU2 address on success, -1 if the allocator is uninitialised or full, or -2 if no gap is large enough.
================
*/
int SOUND_MemAllocate(u_int Size)
{
    int i;
    u_int smallestsize;
    u_int Addr_Lo;
    u_int Addr_Hi;
    u_int Gap;
    u_int ReqAddr = 0;
    SOUND_MEM_ALLOC *ptr;
    SOUND_MEM_ALLOC *ptr2;
    SOUND_MEM_ALLOC *ptr3 = NULL;

    if (SOUND_MemAllocBuffer == 0) {
        scePrintf(">>>> Error: SOUND_MemAlloc\n");
        scePrintf("SOUND_MemAllocInit needs to be called first.\n");
        return -1;
    }

    if (SOUND_MemAllocCounter == SOUND_MemAllocMax) {
        scePrintf(">>>>> Error: SOUND_MemAllocate\n");
        scePrintf("No spare slots\n");
        return -1;
    }

    Size += 63;
    Size &= 0xFFFFFFC0;

    ptr = (SOUND_MEM_ALLOC *) SOUND_MemAllocBuffer;
    smallestsize = 0;

    for (i = 0; i < SOUND_MemAllocCounter + 1; i++) {
        ptr2 = (SOUND_MEM_ALLOC *) SOUND_MemAllocBuffer;
        ptr2 += ptr->Next;
        Addr_Lo = ptr->Address + ptr->Size;
        Addr_Hi = ptr2->Address;

        Gap = Addr_Hi - Addr_Lo;
        if (Gap == Size) {
            ptr3 = ptr;
            ReqAddr = Addr_Lo;
            break;
        }
        if (Gap > Size && Gap > smallestsize) {
            smallestsize = Gap;
            ptr3 = ptr;
            ReqAddr = Addr_Lo;
        }
        ptr = ptr2;
    }

    if (ReqAddr == 0) {
        scePrintf(">>>>> Error: SOUND_MemAllocate\n");
        scePrintf("Size too large\n");
        return -2;
    }

    const u_int next = SOUND_MemNextFree;    // our name

    ptr2 = (SOUND_MEM_ALLOC *) SOUND_MemAllocBuffer;
    ptr2 += next;
    SOUND_MemNextFree = ptr2->Next;
    ptr2->Size = Size;
    ptr2->Address = ReqAddr;
    ptr2->Next = ptr3->Next;
    ptr3->Next = next;
    SOUND_MemAllocCounter++;
    return ReqAddr;
}

/*
================
SOUND_MemAllocateEffectBuffer

Allocates an SPU2 reverb work area for hardware effect Type, aligned to end on a 128 KB boundary, searching downward from 2 MB.
Returns the SPU2 address on success, -1 if Type is invalid or the allocator is uninitialised or full, or -2 if no suitable gap exists.
================
*/
int SOUND_MemAllocateEffectBuffer(int Type)
{
    int i;
    int j;
    u_int smallestsize;
    u_int Addr_Lo;
    u_int Addr_Hi;
    u_int Gap;
    u_int ReqAddr = 0;
    int Size;
    int EndOffset;
    int StartOffset;
    int FirstAddr;
    SOUND_MEM_ALLOC *ptr;
    SOUND_MEM_ALLOC *ptr2;
    SOUND_MEM_ALLOC *ptr3 = NULL;

    Gap = 0;
    Size = SOUND_GetHardwareEffectSize(Type);
    if (Size == -1) {
        scePrintf(">>>> Error: SOUND_MemAlloc\n");
        scePrintf("Invalid Hardware effect type\n");
        return -1;
    }

    if (SOUND_MemAllocBuffer == 0) {
        scePrintf(">>>> Error: SOUND_MemAlloc\n");
        scePrintf("SOUND_MemAllocInit needs to be called first.\n");
        return -1;
    }

    if (SOUND_MemAllocCounter == SOUND_MemAllocMax) {
        scePrintf(">>>>> Error: SOUND_MemAllocate\n");
        scePrintf("No spare slots\n");
        return -1;
    }

    FirstAddr = 0x200000;
    smallestsize = 0;

    for (j = 0; j < 16; j++) {
        ptr = (SOUND_MEM_ALLOC *) SOUND_MemAllocBuffer;
        EndOffset = FirstAddr - 1;
        for (i = 0; i < SOUND_MemAllocCounter + 1; i++) {
            StartOffset = FirstAddr - Size;
            ptr2 = (SOUND_MEM_ALLOC *) SOUND_MemAllocBuffer;
            ptr2 += ptr->Next;
            Addr_Lo = ptr->Address + ptr->Size;
            Addr_Hi = ptr2->Address;

            Gap = Addr_Hi - Addr_Lo;
            if (Addr_Hi > EndOffset && Addr_Lo <= StartOffset) {
                if (Gap == Size) {
                    ptr3 = ptr;
                    ReqAddr = StartOffset;
                    break;
                }
                if (Gap > smallestsize) {
                    smallestsize = Gap;
                    ptr3 = ptr;
                    ReqAddr = StartOffset;
                }
            }
            ptr = ptr2;
        }
        if (Gap == Size) {
            break;
        }
        FirstAddr -= 0x20000;
    }

    if (ReqAddr == 0) {
        scePrintf(">>>>> Error: SOUND_MemAllocateEffectBuffer\n");
        scePrintf("Size too large\n");
        return -2;
    }

    const u_int next = SOUND_MemNextFree;    // our name

    ptr2 = (SOUND_MEM_ALLOC *) SOUND_MemAllocBuffer;
    ptr2 += next;
    SOUND_MemNextFree = ptr2->Next;
    ptr2->Size = Size;
    ptr2->Address = ReqAddr;
    ptr2->Next = ptr3->Next;
    ptr3->Next = next;
    SOUND_MemAllocCounter++;
    return ReqAddr;
}

/*
================
SOUND_MemFreeAll

Releases allocated SPU2 memory blocks through SOUND_MemFree. Returns 0 on success, or -1 if the allocator is not initialised.
================
*/
int SOUND_MemFreeAll()
{
    int i;
    SOUND_MEM_ALLOC *ptr;

    if (SOUND_MemAllocBuffer == 0) {
        scePrintf(">>>> Error: SOUND_MemFreeAll\n");
        scePrintf("SOUND_MemAllocInit needs to be called first.\n");
        return -1;
    }

    ptr = (SOUND_MEM_ALLOC *) SOUND_MemAllocBuffer;
    ptr += ptr->Next;
    // BUG: ptr is never updated in the loop and SOUND_MemAllocCounter decreases as SOUND_MemFree runs
    for (i = 0; i < SOUND_MemAllocCounter; i++) {
        SOUND_MemFree(ptr->Address);
    }
    return 0;
}

/*
================
SOUND_MemFree

Frees the SPU2 memory block starting at Address and returns its node to the free list.
Returns 0 on success, or -1 if the allocator is uninitialised, has no active allocations, or Address is not found.
================
*/
int SOUND_MemFree(u_int Address)
{
    int i;
    int j;
    SOUND_MEM_ALLOC *ptr;
    SOUND_MEM_ALLOC *ptr2;

    if (SOUND_MemAllocBuffer == 0) {
        scePrintf(">>>> Error: SOUND_MemFree\n");
        scePrintf("SOUND_MemAllocInit needs to be called first.\n");
        return -1;
    }

    if (SOUND_MemAllocCounter == 0) {
        scePrintf("SOUND_MemFree\n");
        scePrintf("No SPU RAM allocate - nothing to free\n");
        return -1;
    }

    ptr = (SOUND_MEM_ALLOC *) SOUND_MemAllocBuffer;
    ptr2 = ptr;
    j = ptr->Next;
    ptr += j;

    for (i = 0; i < SOUND_MemAllocCounter; i++) {
        if (ptr->Address > Address) {
            scePrintf("SOUND_MemFree\n");
            scePrintf("Address 0x%x not found\n", Address);
            return -1;
        }
        if (ptr->Address == Address) {
            SOUND_MemAllocCounter--;
            ptr2->Next = ptr->Next;
            ptr->Next = SOUND_MemNextFree;
            SOUND_MemNextFree = j;
            return 0;
        }
        ptr2 = ptr;
        j = ptr2->Next;
        ptr = (SOUND_MEM_ALLOC *) SOUND_MemAllocBuffer;
        ptr += j;
    }

    scePrintf("SOUND_MemFree\n");
    scePrintf("Address 0x%x not found\n", Address);
    return -1;
}

/*
================
SOUND_MemFindLargest

Returns the size in bytes of the largest contiguous free gap in SPU2 memory, or 0 if the allocator is not initialised.
================
*/
u_int SOUND_MemFindLargest()
{
    int i;
    u_int Addr_Lo;
    u_int Addr_Hi;
    u_int Gap;
    u_int bigsize = 0;
    SOUND_MEM_ALLOC *ptr;
    SOUND_MEM_ALLOC *ptr2;

    if (SOUND_MemAllocBuffer == 0) {
        scePrintf(">>>> Error: SOUND_MemFindLargest\n");
        scePrintf("SOUND_MemAllocInit needs to be called first.\n");
        return 0;
    }

    ptr = (SOUND_MEM_ALLOC *) SOUND_MemAllocBuffer;
    for (i = 0; i < SOUND_MemAllocCounter + 1; i++) {
        ptr2 = (SOUND_MEM_ALLOC *) SOUND_MemAllocBuffer;
        ptr2 += ptr->Next;
        Addr_Lo = ptr->Address + ptr->Size;
        Addr_Hi = ptr2->Address;

        Gap = Addr_Hi - Addr_Lo;
        if (Gap > bigsize) {
            bigsize = Gap;
        }
        ptr2 = (SOUND_MEM_ALLOC *) SOUND_MemAllocBuffer;
        ptr2 += ptr->Next;
        ptr = ptr2;
    }
    return bigsize;
}

/*
================
SOUND_CloseEverything

Closes all stream buffers, frees IOP file and spot-FX tables, stops PCM playback and all 48 SPU2 channels,
resets the stream limit and closes the SPU2 memory allocator.
================
*/
void SOUND_CloseEverything()
{
    int i;

    for (i = 0; i < SOUND_LastStream; i++) {
        SOUND_CloseStreamBuffer(i);
    }
    SOUND_FreeFileMemory();
    SOUND_FreeSpotFXMemory();
    SOUND_ClosePCMPlayback();
    for (i = 0; i < 48; i++) {
        SOUND_SetSPUChannelRelease(i, 0);
        SOUND_StopSound(i);
    }
    SOUND_SetMaxStreamLimit(0);
    SOUND_MemAllocClose();
}

/*
================
SOUND_CloseIOPResources

Queues a command to release allocated sound resources on the IOP sound server.
================
*/
void SOUND_CloseIOPResources()
{
    SOUND_StartCommand(108);
    SOUND_EndCommand();
}

/*
================
SOUND_SetSFXPlayOffset

Sets the playback start offset for a sound effect on the IOP, aligned down to a 16-byte boundary.
Returns 0 on success, or -1 if LoopFlag is neither 1 nor 2.
================
*/
int SOUND_SetSFXPlayOffset(u_int ID, u_short LoopFlag, u_int Offset)
{
    if (LoopFlag != 1 && LoopFlag != 2) {
        scePrintf("ERROR: SOUND_SetSFXPlayOffset\n");
        scePrintf("Invalid loop flag (0x%x)\n", LoopFlag);
        return -1;
    }

    Offset &= 0xFFFFFFF0;

    SOUND_StartCommand(106);
    SOUND_AddLongData(ID);
    SOUND_AddData(LoopFlag);
    SOUND_AddLongData(Offset);
    SOUND_EndCommand();
    return 0;
}

/*
================
SOUND_SetStreamForMIBPlayback

Resizes a stream's IOP and SPU buffers to match an interleaved MIB stream's track size and file count.
Returns 0 on success, or -1 if the stream is out of range, unallocated or has too small an initial IOP buffer.
================
*/
int SOUND_SetStreamForMIBPlayback(u_int i, u_int TrackSize, u_int NumberOfFiles)
{
    int IOPBufferSize;

    // BUG: allows i == SOUND_LastStream instead of checking i >= SOUND_LastStream
    if (i > SOUND_LastStream) {
        scePrintf("ERROR: SOUND_SetMIBBufferSizes\n");
        scePrintf("Stream (%d) out of range\n", i);
        if (i < 48) {
            scePrintf("Call SOUND_SetMaxStreamLimit to allow more\n");
        } else {
            scePrintf("Must range from 0-47\n");
        }
        return -1;
    }

    if (SOUND_IOPInitialBufferSizes[i] == 0) {
        scePrintf("ERROR: SOUND_SetMIBBufferSizes\n");
        scePrintf("Stream 0x%x not allocated\n", i);
        return -1;
    }

    IOPBufferSize = TrackSize * NumberOfFiles * 2;

    if (SOUND_IOPInitialBufferSizes[i] > IOPBufferSize) {
        SOUND_ResizeStreamBuffer(i, IOPBufferSize);
    } else if (SOUND_IOPInitialBufferSizes[i] != IOPBufferSize) {
        scePrintf("ERROR: SOUND_SetMIBBufferSizes\n");
        scePrintf("Stream will require IOP buffer size of 0x%x\n", IOPBufferSize);
        scePrintf("SOUND_AllocateStreamBuffer was called with size 0x%x\n", SOUND_IOPInitialBufferSizes[i]);
        return -1;
    }

    SOUND_ResizeSPUBuffer(i, TrackSize);
    return 0;
}

/*
================
SOUND_ReturnMIBBufferSize

Returns the IOP buffer size in bytes required for an interleaved MIB stream with the given track size and file count.
================
*/
u_int SOUND_ReturnMIBBufferSize(u_int TrackSize, u_int NumberOfFiles)
{
    return TrackSize * NumberOfFiles * 2;
}

/*
================
SOUND_SULPHA

guess: Sends the SULPHA debugging command to the IOP sound server.
================
*/
void SOUND_SULPHA()
{
    SOUND_StartCommand(107);
    SOUND_EndCommand();
}

/*
================
SOUND_PlaySFX3D

Plays a sample at a place in the world, given in whole metres. Returns 0, or -1 if there is no such channel.
================
*/
int SOUND_PlaySFX3D(u_int ID, int Chan, int vol, int Spd, int at, int rl, Vec4 &pos)
{
    int adsr;

    Chan &= 0xFFFF;

    if (Chan < 0 || Chan >= 48) {
        return -1;
    }

    SOUND_SPUKeyStatus[Chan] = 3;

    adsr = at + (rl << 8);

    SOUND_SFXID[Chan] = ID;

    SOUND_StartCommand(109);
    SOUND_AddLongData(ID);
    SOUND_AddData(Chan);
    SOUND_AddData(vol);
    SOUND_AddData(Spd);
    SOUND_AddData(adsr);
    SOUND_AddData((int) pos.x);
    SOUND_AddData((int) pos.y);
    SOUND_AddData((int) pos.z);
    SOUND_EndCommand();

    return 0;
}

/*
================
SOUND_UploadCameraData

Tells the server where the camera is, and the first column of its matrix, which says where right is: numbers with 16 bits behind the point.
================
*/
void SOUND_UploadCameraData()
{
    if (camera_mgr.current_camera_valid()) {
        Vec4 pos(camera_mgr.get_current_camera().get_pos());

        const sceVu0FMATRIX &matrix = camera_mgr.get_world_to_camera_matrix();    // our name; const, because it has no debug record

        SOUND_StartCommand(110);

        SOUND_AddLongData((int) (pos.x * 65536.0f));
        SOUND_AddLongData((int) (pos.y * 65536.0f));
        SOUND_AddLongData((int) (pos.z * 65536.0f));

        SOUND_AddLongData((int) (matrix[0][0] * 65536.0f));
        SOUND_AddLongData((int) (matrix[1][0] * 65536.0f));
        SOUND_AddLongData((int) (matrix[2][0] * 65536.0f));
        SOUND_AddLongData((int) (matrix[3][0] * 65536.0f));

        SOUND_EndCommand();
    }
}
