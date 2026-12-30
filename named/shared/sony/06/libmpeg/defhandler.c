/* defhandler.c - default MPEG DMA callbacks. */
#include "libmpeg.h"

/* Suspend IPU DMA and save both channels in the decoder. */
int _defStopDMA(sceMpeg *mp, sceMpegCbData *cb, void *arg)
{
    MpegDecoder *dec = mp->sys;
    sceIpuStopDMA(&dec->env);
    return 1;
}

/* Restart the suspended DMA from the saved environment. */
int _defRestartDMA(sceMpeg *mp, sceMpegCbData *cb, void *arg)
{
    MpegDecoder *dec = mp->sys;
    sceIpuRestartDMA(&dec->env);
    return 1;
}
