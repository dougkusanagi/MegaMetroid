#include "game.h"
#include "savefile.h"
#include "title.h"
#include "death.h"
#include "soundtest.h"

/* Title, game, death, end of the game: each one releases what it loaded before the next. */
int main(bool hardReset)
{
    static Game game;
    static MmSave save;
    bool saved, go_on, titled = FALSE;
    (void)hardReset;
    while (1) {
        saved = savefile_read(&save);
        go_on = saved;
        if (!titled) {
            TitleChoice choice;
            while ((choice = title_screen(saved)) == TITLE_SOUND_TEST) sound_test_screen();
            go_on = choice == TITLE_CONTINUE;
        }
        if (!(go_on ? game_continue(&game, &save) : game_init(&game, ROOM_CRATERIA_1))) {
            VDP_drawText("NAO FOI POSSIVEL ABRIR A SALA", 1, 1);
            while (1) SYS_doVBlankProcess();
        }
        /* Single loop: simulate and draw, then wait for VBlank to flush DMA and sprites. */
        while (!game.over) {
            game_frame(&game);
            SYS_doVBlankProcess();
        }
        death_screen(&game);
        titled = game_over_screen(savefile_read(&save));
    }
    return 0;
}
