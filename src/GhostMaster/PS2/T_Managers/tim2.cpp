// tim2.cpp -- pictures in Sony's TIM2 format: loads them from the disc and copies them to the graphics chip. A file can hold several pictures, each with
// smaller copies of itself (mipmaps) and a table of colours (CLUT)

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "FileMgr.h"
#include "logging.h"

int GetLog(int number);

// the graphics chip's number for each kind of picture that a TIM2 header knows, from 1: 16, 24 and 32 bits, 4 and 8 bits with a table of colours
static const int TIM2_Modes[5] = { SCE_GS_PSMCT16, SCE_GS_PSMCT24, SCE_GS_PSMCT32, SCE_GS_PSMT4, SCE_GS_PSMT8 };
int globalCount;

/*
================
DMAselectTIM2

Makes a picture the texture that is drawn with. With loadClut its colours are loaded first, with clutOffset the ones from that row on. The packet is
made in the scratchpad when bUseSPR is set
================
*/
void DMAselectTIM2(TIM2_FILE *tim2File, int bUseSPR, int number, int loadClut, int clutOffset)
{
    sceGifTag giftag = { 1, 1, 0, 1, 0, 0, 0, 1, SCE_GIF_PACKED_AD };
    sceGifPacket gif_pkt;
    TexEnv *pTexEnv;
    sceDmaChan *dmaChan;
    u_int numRegs = 1;

    if (bUseSPR) {
        pTexEnv = (TexEnv *) 0x70000000;
    } else {
        pTexEnv = (TexEnv *) ((u_int) memalign(16, sizeof(TexEnv)) | 0x20000000);
    }

    FlushCache(0);
    pTexEnv->size = sceGsSetDefTexEnv(&pTexEnv->gs_tex, 0,
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBP0,
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBW,
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM,
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TW,
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TH,
            0,
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CBP,
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CPSM,
            1, 0);
    pTexEnv->gs_tex.tex01.TCC = 1;
    pTexEnv->gs_tex.tex01.CSM = 0;

    dmaChan = sceDmaGetChan(SCE_DMA_GIF);

    if (((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CSM) {
        pTexEnv->gs_tex.tex01.CSM = 1;
        sceGifPkInit(&gif_pkt, (u_long128 *) 0x70000000);
        sceGifPkReset(&gif_pkt);
        sceGifPkAddGsData(&gif_pkt, *(u_long *) &giftag);
        sceGifPkAddGsData(&gif_pkt, SCE_GIF_PACKED_AD);
        sceGifPkAddGsData(&gif_pkt, 1);
        sceGifPkAddGsData(&gif_pkt, SCE_GS_TEXCLUT);
        sceGifPkTerminate(&gif_pkt);
        FlushCache(0);
        sceDmaSendN(dmaChan, (void *) 0x80000000, sceGifPkSize(&gif_pkt));
        sceDmaSync(dmaChan, 0, 0);
    }

    pTexEnv->GIFtag.ul64[1] = SCE_GIF_PACKED_AD;
    pTexEnv->GIFtag.ul64[0] = SCE_GIF_SET_TAG(4, 1, 0, 0, 0, numRegs);
    dmaChan->chcr.TTE = 0;

    if (((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM == SCE_GS_PSMT4) {
        pTexEnv->gs_tex.tex01.PSM = SCE_GS_PSMT8;
    }

    if (loadClut) {
        pTexEnv->gs_tex.tex01.CSA = 0;
        pTexEnv->gs_tex.tex01.CLD = 1;
        if (bUseSPR) {
            sceDmaSendN(dmaChan, (void *) ((u_int) pTexEnv | 0x80000000), 5);
        } else {
            sceDmaSendN(dmaChan, (void *) ((u_int) pTexEnv & 0x0FFFFFFF), 5);
        }
        sceDmaSync(dmaChan, 0, 0);
        pTexEnv->gs_tex.tex01.PSM = ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM;
    }

    if (clutOffset) {
        pTexEnv->gs_tex.tex01.CSA = clutOffset;
        pTexEnv->gs_tex.tex01.CLD = 0;
        if (bUseSPR) {
            sceDmaSendN(dmaChan, (void *) ((u_int) pTexEnv | 0x80000000), 5);
        } else {
            sceDmaSendN(dmaChan, (void *) ((u_int) pTexEnv & 0x0FFFFFFF), 5);
        }
        sceDmaSync(dmaChan, 0, 0);
    }

    pTexEnv->gs_tex.tex01.PSM = ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM;

    if (bUseSPR) {
        sceDmaSendN(dmaChan, (void *) ((u_int) pTexEnv | 0x80000000), 5);
        sceDmaSync(dmaChan, 0, 0);
    } else {
        sceDmaSendN(dmaChan, (void *) ((u_int) pTexEnv & 0x0FFFFFFF), 5);
        sceDmaSync(dmaChan, 0, 0);
        free((void *) ((u_int) pTexEnv & 0x0FFFFFFF));
    }
}

/*
================
DMASelectMipMap

Tells the graphics chip where a picture's mipmaps are
================
*/
void DMASelectMipMap(TIM2_FILE *tim2File, int number)
{
    sceGifTag giftag = { 2, 1, 0, 1, 0, 0, 0, 1, SCE_GIF_PACKED_AD };
    sceGifPacket gif_pkt;
    sceDmaChan *dmaGif;

    dmaGif = sceDmaGetChan(SCE_DMA_GIF);
    sceGifPkInit(&gif_pkt, (u_long128 *) 0x70000000);
    sceGifPkReset(&gif_pkt);

    sceGifPkOpenGifTag(&gif_pkt, *(u_long128 *) &giftag);
    sceGifPkAddGsData(&gif_pkt, tim2File->MipMapHeader[number]->GsMiptbp1);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_MIPTBP1_1);
    sceGifPkAddGsData(&gif_pkt, tim2File->MipMapHeader[number]->GsMiptbp2);
    sceGifPkAddGsData(&gif_pkt, SCE_GS_MIPTBP2_1);
    sceGifPkCloseGifTag(&gif_pkt);
    sceGifPkTerminate(&gif_pkt);
    FlushCache(0);
    sceDmaSendN(dmaGif, (void *) 0x80000000, sceGifPkSize(&gif_pkt));
    sceDmaSync(dmaGif, 0, 0);
}

/*
================
SetupRegisters

Fills in the registers of a picture: where it, its mipmaps and its colours will be in the graphics chip's memory. With Auto the mipmaps stand one behind
the other, otherwise at texAddr's further places. Without clutAddr the colours come last. Returns the number of pages that all of it takes
================
*/
int SetupRegisters(TIM2_FILE *tim2File, int *texAddr, int clutAddr, int number, int Auto, char *filename)
{
    int offset[7];
    int tbw[7];
    int totalPages;
    int pageOffset;

    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBP0 = *texAddr;
    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBW = tim2File->PictureHeader[number].ImageWidth / 64;
    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM = TIM2_Modes[tim2File->PictureHeader[number].ImageType - 1];

    if (((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM == SCE_GS_PSMT8
            || ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM == SCE_GS_PSMT4
            || ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM == SCE_GS_PSMT8H
            || ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM == SCE_GS_PSMT4HL
            || ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM == SCE_GS_PSMT4HH) {
        if (((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBW < 2) {
            SHUT_DOWN_WITH(222, "Texture (%s) with a pallet has to be at least 128 pixels wide!", filename)
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBW = 2;
        }
    } else {
        if (((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBW == 0) {
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBW = 1;
        }
    }

    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TW = GetLog(tim2File->PictureHeader[number].ImageWidth);
    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TH = GetLog(tim2File->PictureHeader[number].ImageHeight);
    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TFX = 0;
    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CPSM = TIM2_Modes[(tim2File->PictureHeader[number].ClutType & 0x1F) - 1];

    if (tim2File->PictureHeader[number].ClutType >> 7 == 0) {
        ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CSM = 0;
    } else {
        ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CSM = 1;
    }

    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CSA = 0;
    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CLD = 1;

    offset[0] = *texAddr;
    tbw[0] = tim2File->PictureHeader[number].ImageWidth / 64;

    switch (((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM) {
    case SCE_GS_PSMCT16:
        pageOffset = (tim2File->PictureHeader[number].ImageWidth * tim2File->PictureHeader[number].ImageHeight * 2) >> 13;
        break;
    case SCE_GS_PSMCT24:
        pageOffset = (tim2File->PictureHeader[number].ImageWidth * tim2File->PictureHeader[number].ImageHeight * 4) >> 13;
        break;
    case SCE_GS_PSMCT32:
        pageOffset = (tim2File->PictureHeader[number].ImageWidth * tim2File->PictureHeader[number].ImageHeight * 4) >> 13;
        break;
    case SCE_GS_PSMT4:
        pageOffset = (tim2File->PictureHeader[number].ImageWidth * tim2File->PictureHeader[number].ImageHeight) >> 14;
        break;
    case SCE_GS_PSMT8:
        pageOffset = (tim2File->PictureHeader[number].ImageWidth * tim2File->PictureHeader[number].ImageHeight) >> 13;
        break;
    }

    if (pageOffset == 0) {
        pageOffset = 1;
    }
    totalPages = pageOffset;

    if (tim2File->PictureHeader[number].MipMapTextures > 1) {
        for (globalCount = 1; globalCount < tim2File->PictureHeader[number].MipMapTextures; globalCount++) {
            if (Auto) {
                offset[globalCount] = offset[globalCount - 1] + pageOffset * 32;
            } else {
                offset[globalCount] = texAddr[globalCount];
            }

            pageOffset >>= 2;
            if (pageOffset <= 0) {
                pageOffset = 1;
            }
            totalPages += pageOffset;

            tbw[globalCount] = tbw[globalCount - 1] >> 1;
            if (tbw[globalCount] <= 0) {
                tbw[globalCount] = 1;
            }
        }

        ((sceGsMiptbp1 *) &tim2File->MipMapHeader[number]->GsMiptbp1)->TBP1 = offset[1];
        ((sceGsMiptbp1 *) &tim2File->MipMapHeader[number]->GsMiptbp1)->TBP2 = offset[2];
        ((sceGsMiptbp1 *) &tim2File->MipMapHeader[number]->GsMiptbp1)->TBP3 = offset[3];
        ((sceGsMiptbp1 *) &tim2File->MipMapHeader[number]->GsMiptbp1)->TBW1 = tbw[1];
        ((sceGsMiptbp1 *) &tim2File->MipMapHeader[number]->GsMiptbp1)->TBW2 = tbw[2];
        ((sceGsMiptbp1 *) &tim2File->MipMapHeader[number]->GsMiptbp1)->TBW3 = tbw[3];

        ((sceGsMiptbp2 *) &tim2File->MipMapHeader[number]->GsMiptbp2)->TBP4 = offset[4];
        ((sceGsMiptbp2 *) &tim2File->MipMapHeader[number]->GsMiptbp2)->TBP5 = offset[5];
        ((sceGsMiptbp2 *) &tim2File->MipMapHeader[number]->GsMiptbp2)->TBP6 = offset[6];
        ((sceGsMiptbp2 *) &tim2File->MipMapHeader[number]->GsMiptbp2)->TBW4 = tbw[4];
        ((sceGsMiptbp2 *) &tim2File->MipMapHeader[number]->GsMiptbp2)->TBW5 = tbw[5];
        ((sceGsMiptbp2 *) &tim2File->MipMapHeader[number]->GsMiptbp2)->TBW6 = tbw[6];
    }

    if (tim2File->PictureHeader[number].ClutType) {
        if (clutAddr) {
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CBP = clutAddr;
        } else {
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CBP = totalPages * 32 + *texAddr;
            totalPages++;
        }
    }
    return totalPages;
}

/*
================
SendTIM2toVRAM

Copies a picture with its colours and its mipmaps to the graphics chip's memory. Without useInternal its places are worked out first. Returns the number
of pages that it takes, and nothing sensible with useInternal
================
*/
int SendTIM2toVRAM(TIM2_FILE *tim2File, u_int *texAddr, u_int clutAddr, int number, int useInternal, int Auto)
{
    int byteoffset;
    sceGsLoadImage pTex;
    int height;
    int width;
    int pageUsed;

    if (!useInternal) {
        pageUsed = SetupRegisters(tim2File, (int *) texAddr, clutAddr, number, Auto, "NULL texture");
    }

    if (tim2File->PictureHeader[number].ClutType) {
        if (((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CSM == 0) {
            if (tim2File->PictureHeader[number].ClutColors == 16) {
                width = 8;
                height = 2;
            } else {
                width = 16;
                height = 16;
            }
            sceGsSetDefLoadImage(&pTex, ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CBP & 0x3FFF, 1,
                    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CPSM, 0, 0, width, height);
        } else {
            sceGsSetDefLoadImage(&pTex, ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CBP & 0x3FFF, 1,
                    ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->CPSM, 0, 0, tim2File->PictureHeader[number].ClutColors, 1);
        }
        FlushCache(0);
        sceGsExecLoadImage(&pTex, (u_long128 *) tim2File->ClutData[number]);
        sceGsSyncPath(0, 0);
    }

    sceGsSetDefLoadImage(&pTex, ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBP0 & 0x3FFF,
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->TBW,
            ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM, 0, 0,
            tim2File->PictureHeader[number].ImageWidth, tim2File->PictureHeader[number].ImageHeight);
    FlushCache(0);
    sceGsExecLoadImage(&pTex, (u_long128 *) *tim2File->PictureData);
    sceGsSyncPath(0, 0);

    if (tim2File->PictureHeader[number].MipMapTextures > 1) {
        byteoffset = tim2File->MipMapHeader[number]->MMImageSize[0];
        height = tim2File->PictureHeader[number].ImageHeight / 2;
        width = tim2File->PictureHeader[number].ImageWidth / 2;

        for (globalCount = 1; globalCount < tim2File->PictureHeader[number].MipMapTextures; globalCount++) {
            int offset;
            int tbw;

            switch (globalCount) {
            case 1:
                offset = ((sceGsMiptbp1 *) &tim2File->MipMapHeader[number]->GsMiptbp1)->TBP1;
                tbw = ((sceGsMiptbp1 *) &tim2File->MipMapHeader[number]->GsMiptbp1)->TBW1;
                break;
            case 2:
                offset = ((sceGsMiptbp1 *) &tim2File->MipMapHeader[number]->GsMiptbp1)->TBP2;
                tbw = ((sceGsMiptbp1 *) &tim2File->MipMapHeader[number]->GsMiptbp1)->TBW2;
                break;
            case 3:
                offset = ((sceGsMiptbp1 *) &tim2File->MipMapHeader[number]->GsMiptbp1)->TBP3;
                tbw = ((sceGsMiptbp1 *) &tim2File->MipMapHeader[number]->GsMiptbp1)->TBW3;
                break;
            case 4:
                offset = ((sceGsMiptbp2 *) &tim2File->MipMapHeader[number]->GsMiptbp2)->TBP4;
                tbw = ((sceGsMiptbp2 *) &tim2File->MipMapHeader[number]->GsMiptbp2)->TBW4;
                break;
            case 5:
                offset = ((sceGsMiptbp2 *) &tim2File->MipMapHeader[number]->GsMiptbp2)->TBP5;
                tbw = ((sceGsMiptbp2 *) &tim2File->MipMapHeader[number]->GsMiptbp2)->TBW5;
                break;
            case 6:
                offset = ((sceGsMiptbp2 *) &tim2File->MipMapHeader[number]->GsMiptbp2)->TBP6;
                tbw = ((sceGsMiptbp2 *) &tim2File->MipMapHeader[number]->GsMiptbp2)->TBW6;
                break;
            }

            sceGsSetDefLoadImage(&pTex, offset, tbw, ((sceGsTex0 *) &tim2File->PictureHeader[number].GsTex0)->PSM, 0, 0, width, height);
            FlushCache(0);
            sceGsExecLoadImage(&pTex, (u_long128 *) (tim2File->PictureData[number] + byteoffset));
            height >>= 1;
            width >>= 1;
            sceGsSyncPath(0, 0);

            byteoffset += tim2File->MipMapHeader[number]->MMImageSize[globalCount];
        }
    }
    return pageUsed;
}

/*
================
LoadTIM2

Loads all pictures of a file. Returns their number, or -1 when there is no such file
================
*/
int LoadTIM2(char *tim2FileName, TIM2_FILE *tim2File)
{
    int file;
    int headersize = 0;

    tim2File->PictureData = NULL;
    tim2File->ClutData = NULL;
    tim2File->PictureHeader = NULL;
    tim2File->MipMapHeader = NULL;
    tim2File->ExtendedHeader = NULL;

    file = file_mgr.open_file(tim2FileName, FM_READ_ONLY);
    if (file < 0) {
        printf("Can't Open TIM2 File:  %s\n", tim2FileName);
        return -1;
    }

    file_mgr.read_file(file, tim2File, sizeof(TIM2_FILEHEADER));
    tim2File->Pictures = tim2File->FileHeader.Pictures;

    if (tim2File->FileHeader.FormatId == 1) {
        // this format has its headers at multiples of 128 bytes
        printf("Change This!!!!\n");
        sceLseek(file, 112, SCE_SEEK_CUR);
    }

    tim2File->PictureHeader = (TIM2_PICTUREHEADER *) memalign(64, tim2File->Pictures * sizeof(TIM2_PICTUREHEADER));
    if (!tim2File->PictureHeader) {
        SHUT_DOWN_WITH(500, "Unable to allocate memory for PictureHeader for '%s'\n", tim2FileName)
    }

    tim2File->PictureData = (u_char **) memalign(64, tim2File->Pictures * sizeof(u_char *));
    if (!tim2File->PictureData) {
        SHUT_DOWN_WITH(504, "Unable to allocate memory for PictureData for '%s'\n", tim2FileName)
    }

    tim2File->ClutData = (u_char **) memalign(64, tim2File->Pictures * sizeof(u_char *));
    if (!tim2File->ClutData) {
        SHUT_DOWN_WITH(508, "Unable to allocate memory for ClutData for '%s'\n", tim2FileName)
    }

    tim2File->ExtendedHeader = (TIM2_EXHEADER *) memalign(64, tim2File->Pictures * sizeof(TIM2_EXHEADER));
    if (!tim2File->ExtendedHeader) {
        SHUT_DOWN_WITH(512, "Unable to allocate memory for ExtendedHeader for '%s'\n", tim2FileName)
    }

    // guess: 48 is the size of a header with six mipmaps, but only pointers are kept here
    tim2File->MipMapHeader = (TIM2_MIPMAPHEADER **) memalign(64, tim2File->Pictures * 48);
    if (!tim2File->MipMapHeader) {
        SHUT_DOWN_WITH(518, "Unable to allocate memory for MipMapHeader for '%s'\n", tim2FileName)
    }

    for (globalCount = 0; globalCount < tim2File->Pictures; globalCount++) {
        file_mgr.read_file(file, &tim2File->PictureHeader[globalCount], sizeof(TIM2_PICTUREHEADER));

        if (tim2File->PictureHeader[globalCount].MipMapTextures > 1) {
            headersize = tim2File->PictureHeader[globalCount].MipMapTextures > 4 ? 48 : 32;
            tim2File->MipMapHeader[globalCount] = (TIM2_MIPMAPHEADER *) memalign(64, headersize);
            file_mgr.read_file(file, tim2File->MipMapHeader[globalCount], headersize);
        }

        if (sizeof(TIM2_PICTUREHEADER) + headersize != tim2File->PictureHeader[globalCount].HeaderSize) {
            int skipped;    // BUG: never set, but printed
            char test[256];

            printf("User space detected! Read %d bytes\n", skipped);
            file_mgr.read_file(file, test, tim2File->PictureHeader[globalCount].HeaderSize - (sizeof(TIM2_PICTUREHEADER) + headersize));
            printf("Userspace data -> %s\n", test);
        }

        tim2File->PictureData[globalCount] = (u_char *) memalign(64, tim2File->PictureHeader[globalCount].ImageSize);
        if (!tim2File->PictureData[globalCount]) {
            SHUT_DOWN_WITH(547, "Unable to allocate memory for PictureData[%d] for '%s'\n", globalCount, tim2FileName)
        }
        file_mgr.read_file(file, tim2File->PictureData[globalCount], tim2File->PictureHeader[globalCount].ImageSize);

        tim2File->ClutData[globalCount] = (u_char *) memalign(64, tim2File->PictureHeader[globalCount].ClutSize);
        if (!tim2File->ClutData[globalCount]) {
            SHUT_DOWN_WITH(553, "Unable to allocate memory for ClutData[%d] for '%s'\n", globalCount, tim2FileName)
        }
        file_mgr.read_file(file, tim2File->ClutData[globalCount], tim2File->PictureHeader[globalCount].ClutSize);
    }

    file_mgr.close_file(file);
    return tim2File->Pictures;
}

/*
================
CloseTIM2

Frees everything that LoadTIM2 allocated
================
*/
void CloseTIM2(TIM2_FILE *tim2File)
{
    for (globalCount = 0; globalCount < tim2File->Pictures; globalCount++) {
        free(tim2File->PictureData[globalCount]);
        if (tim2File->MipMapHeader[globalCount]) {
            free(tim2File->MipMapHeader[globalCount]);
        }
        if (tim2File->ClutData[globalCount]) {
            free(tim2File->ClutData[globalCount]);
        }
    }
    free(tim2File->PictureHeader);
    free(tim2File->PictureData);
    free(tim2File->ClutData);
    free(tim2File->MipMapHeader);
    free(tim2File->ExtendedHeader);
}

/*
================
GetLog

The logarithm to base 2 of a picture's width or height, as the graphics chip wants it. 8 for a size that isn't in the list
================
*/
int GetLog(int number)
{
    switch (number) {
    case 1024:
        return 10;
    case 512:
        return 9;
    case 256:
        return 8;
    case 128:
        return 7;
    case 64:
        return 6;
    case 32:
        return 5;
    case 16:
        return 4;
    case 8:
        return 3;
    }
    return 8;
}

/*
================
DebugPrint

Prints a file's header
================
*/
void DebugPrint(TIM2_FILE *tim2File)
{
    printf("----- TIM2 FILEHEADER ----\n");
    printf("File ID:%s\n", tim2File->FileHeader.FileId);
    printf("FormatVersion:%d\n", tim2File->FileHeader.FormatVersion);
    printf("FormatID:%d\n", tim2File->FileHeader.FormatId);
    printf("Pictures:%d\n", tim2File->FileHeader.Pictures);
    printf("File pad:%s\n", tim2File->FileHeader.pad);
}

/*
================
DebugPrintMip

Prints what is known about a picture's mipmaps
================
*/
void DebugPrintMip(TIM2_FILE *tim2File, int number)
{
    printf("----- MIPMAP HEADER ----\n");

    if (!tim2File->MipMapHeader[number]) {
        printf("No MipMap info\n");
        return;
    }

    for (globalCount = 0; globalCount < 7; globalCount++) {
        printf("Size of MipMap no: %d is %d\n", globalCount, tim2File->MipMapHeader[number]->MMImageSize[globalCount]);
    }
    printf("MIPTBP1 registers:%x\n", tim2File->MipMapHeader[number]->GsMiptbp1);
    printf("MIPTBP2 registers:%x\n", tim2File->MipMapHeader[number]->GsMiptbp2);
}

/*
================
DebugPrintPic

Prints a picture's header
================
*/
void DebugPrintPic(TIM2_FILE *tim2File, int number)
{
    printf("----- PICTURE HEADER ----\n");
    printf("Size:%d\n", tim2File->PictureHeader[number].TotalSize);
    printf("ClutSize:%d\n", tim2File->PictureHeader[number].ClutSize);
    printf("ImageSize:%d\n", tim2File->PictureHeader[number].ImageSize);
    printf("HeaderSize:%d\n", tim2File->PictureHeader[number].HeaderSize);
    printf("ClutColours:%d\n", tim2File->PictureHeader[number].ClutColors);
    printf("PictFormat:%d\n", tim2File->PictureHeader[number].PictFormat);
    printf("MMTextures:%d\n", tim2File->PictureHeader[number].MipMapTextures);
    printf("Cluttype:%d\n", tim2File->PictureHeader[number].ClutType);
    printf("ImageType:%d\n", tim2File->PictureHeader[number].ImageType);
    printf("ImageWidth:%d\n", tim2File->PictureHeader[number].ImageWidth);
    printf("ImageHeight:%d\n", tim2File->PictureHeader[number].ImageHeight);
    printf("GsTex0:%x\n", tim2File->PictureHeader[number].GsTex0);
    printf("GsTex1:%x\n", tim2File->PictureHeader[number].GsTex1);
    printf("GsTexaFbaPabe:%d\n", tim2File->PictureHeader[number].GsTexaFbaPabe);
    printf("GsTexClut%d\n", tim2File->PictureHeader[number].GsTexClut);
}
