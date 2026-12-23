#pragma once
#include <genesis.h>
#include "core/save.h"

/* The battery memory of the cartridge. Each copy starts at a fixed place. */
#define SAVE_COPY_SPACING 512

/* The last game saved; FALSE if there is none, or if both copies are damaged. */
bool savefile_read(MmSave *save);
/* Writes over the older copy and reads it back; FALSE if the memory did not keep it. */
bool savefile_write(const MmSave *save);
