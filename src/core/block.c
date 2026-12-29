#include "core/block.h"

int mm_block_breaks(int kind, int shot)
{
    switch (kind) {
    case MM_BLOCK_SHOT: return 1;
    case MM_BLOCK_BOMB: return shot == MM_SHOT_BOMB;
    case MM_BLOCK_MISSILE: return shot == MM_SHOT_MISSILE;
    case MM_BLOCK_STATUE: return 0;
    default: return shot == MM_SHOT_SUPER;
    }
}

int mm_block_hit(const MmBlock *blocks, int count, unsigned char *broken, int from, MmRect r, int shot)
{
    int i;
    for (i = from; i < count; ++i) {
        const MmRect *b = &blocks[i].box;
        if (broken[i] || r.left >= b->right || r.right <= b->left || r.top >= b->bottom || r.bottom <= b->top ||
            !mm_block_breaks(blocks[i].kind, shot)) continue;
        broken[i] = 1;
        return i;
    }
    return -1;
}
