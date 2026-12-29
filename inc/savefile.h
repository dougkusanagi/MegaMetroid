#pragma once
#include <genesis.h>
#include "core/save.h"

/* The battery memory of the cartridge. Each copy starts at a fixed place. */
#define SAVE_COPY_SPACING 512
/* The three games. The first is where the older ROMs kept the only one. Everything below is about the one selected. */
#define SAVE_SLOTS 3
#define SAVE_SLOT_SPACING 1024
void savefile_select(u16 slot);
u16 savefile_selected(void);

/* The last game saved; FALSE if there is none, or if both copies are damaged. */
bool savefile_read(MmSave *save);
/* Writes over the older copy and reads it back; FALSE if the memory did not keep it. */
bool savefile_write(const MmSave *save);
/* Both copies stop being a save. Returns FALSE if the memory did not take it. */
bool savefile_erase(void);
