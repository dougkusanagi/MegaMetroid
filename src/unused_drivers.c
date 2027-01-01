#include <genesis.h>

/* The game only plays through XGM2, but the library can switch to any of its sound drivers, so it links them all: 19 KB.
   These take their names and leave them out of the ROM. Nothing may load another driver. */
const u8 drv_xgm[1], drv_pcm[1], drv_pcm4[1], drv_dpcm2[1], tab_vol[1];
