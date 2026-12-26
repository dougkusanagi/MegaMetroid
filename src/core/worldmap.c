#include "core/worldmap.h"
#include "core/hud.h"

static int clamp(int value, int last) { return value < 0 ? 0 : value > last ? last : value; }

void mm_map_cell(const MmWorldNode *node, int x, int y, int *column, int *row)
{
    *column = node->map_x + clamp(x >> 8, node->screens_w - 1);
    *row = node->map_y + clamp(y >> 8, node->screens_h - 1);
}

int mm_map_explored(const unsigned char *explored, int column, int row)
{
    return explored[row * (MM_MAP_COLUMNS / 8) + (column >> 3)] >> (column & 7) & 1;
}

void mm_map_explore(unsigned char *explored, int column, int row)
{
    explored[row * (MM_MAP_COLUMNS / 8) + (column >> 3)] |= 1 << (column & 7);
}

void mm_minimap(const unsigned char walls[MM_MAP_ROWS][MM_MAP_COLUMNS], const unsigned char *explored,
                int revealed, int column, int row, unsigned char cells[MM_MINIMAP_ROWS][MM_MINIMAP_COLUMNS])
{
    int x, y;
    for (y = 0; y < MM_MINIMAP_ROWS; ++y) {
        int r = row + y - MM_MINIMAP_ROWS / 2, inside = r >= 0 && r < MM_MAP_ROWS;
        const unsigned char *wall = walls[inside ? r : 0], *seen = explored + (inside ? r * (MM_MAP_COLUMNS / 8) : 0);
        for (x = 0; x < MM_MINIMAP_COLUMNS; ++x) {
            int c = column + x - MM_MINIMAP_COLUMNS / 2;
            cells[y][x] = MM_HUD_MAP_EMPTY;
            if (inside && c >= 0 && c < MM_MAP_COLUMNS && wall[c] != MM_MAP_NONE) {
                if (seen[c >> 3] >> (c & 7) & 1) cells[y][x] = (unsigned char)(MM_HUD_MAP_ROOM + wall[c]);
                else if (revealed) cells[y][x] = (unsigned char)(MM_HUD_MAP_REVEALED + wall[c]);
            }
        }
    }
}

int mm_world_reach(const MmWorldNode *nodes, int count, int start, int *order, int capacity)
{
    int found = 0, next, i;
    if (start < 0 || start >= count || capacity <= 0) return 0;
    order[found++] = start;
    for (next = 0; next < found; ++next) {
        const MmWorldNode *node = &nodes[order[next]];
        for (i = 0; i < node->door_count; ++i) {
            int to = node->doors[i].to, j, known = 0;
            if (to < 0 || to >= count) continue;
            for (j = 0; j < found; ++j) known |= order[j] == to;
            if (!known && found < capacity) order[found++] = to;
        }
    }
    return found;
}

int mm_world_node_of_room(const MmWorldNode *nodes, int count, int room)
{
    int i;
    if (room < 0) return MM_NO_NODE;
    for (i = 0; i < count; ++i) if (nodes[i].room == room) return i;
    return MM_NO_NODE;
}

int mm_world_consistent(const MmWorldNode *nodes, int count)
{
    int n, i;
    for (n = 0; n < count; ++n) {
        for (i = 0; i < nodes[n].door_count; ++i) {
            const MmWorldDoor *d = &nodes[n].doors[i];
            const MmWorldDoor *back;
            if (d->to == MM_NO_NODE) {
                if (d->leaves_area == MM_AREA_HERE) return 0;
                continue;
            }
            if (d->to < 0 || d->to >= count || d->peer < 0 || d->peer >= nodes[d->to].door_count) return 0;
            back = &nodes[d->to].doors[d->peer];
            if (back->to != n || back->peer != i || back->wall != (d->wall ^ 1)) return 0;
        }
    }
    return 1;
}
