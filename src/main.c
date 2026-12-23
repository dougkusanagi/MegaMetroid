#include "game.h"
#include "savefile.h"

int main(bool hardReset)
{
    static Game game;
    static MmSave save;
    (void)hardReset;
    if (!(savefile_read(&save) ? game_continue(&game, &save) : game_init(&game, ROOM_CRATERIA_1))) {
        VDP_drawText("Unable to initialize room", 1, 1);
        while (1) SYS_doVBlankProcess();
    }
    /* Single loop: simulate and draw, then wait for VBlank to flush DMA and sprites. */
    while (1) {
        game_frame(&game);
        SYS_doVBlankProcess();
    }
    return 0;
}
