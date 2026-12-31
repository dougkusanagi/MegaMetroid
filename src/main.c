#include "game.h"
#include "filescreen.h"
#include "title.h"
#include "death.h"
#include "soundtest.h"

/* Title, game, death, end of the game: each one releases what it loaded before the next. */
int main(bool hardReset)
{
    static Game game;
    static MmSave save;
    bool go_on, titled = FALSE;
    (void)hardReset;
    while (1) {
        if (!titled) {
            /* The opening is not for who only comes back from the games. */
            FileChoice choice = FILE_NONE;
            do {
                if (choice != FILE_SOUND_TEST) title_screen(choice == FILE_NONE);
                else sound_test_screen();
            } while ((choice = file_screen(&save)) != FILE_PLAY);
        }
        go_on = savefile_read(&save); /* The game chosen; without a save, a new one. */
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
