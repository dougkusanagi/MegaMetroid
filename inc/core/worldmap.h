#ifndef MM_WORLDMAP_H
#define MM_WORLDMAP_H
/* Portable C: the room graph (rooms/world.json), read-only. */

#define MM_NO_NODE (-1)
/* The wall of a room a door sits on; the numbers are the original's travel directions. */
enum { MM_WALL_RIGHT, MM_WALL_LEFT, MM_WALL_BOTTOM, MM_WALL_TOP };
/* Regions a door can lead out to (leaves_area); 0 means the door leads to a room of the graph. */
enum { MM_AREA_HERE, MM_AREA_BRINSTAR, MM_AREA_NORFAIR, MM_AREA_WRECKED_SHIP, MM_AREA_MARIDIA, MM_AREA_TOURIAN };

/* Regions with rooms in the port, each with its own map. */
enum { MM_MAP_CRATERIA, MM_MAP_BRINSTAR, MM_MAP_AREAS };

typedef struct {
    int wall;
    int at_x, at_y; /* Door cap in 16 px blocks, -1 for a door out of the graph. */
    int to; /* Index of the room it leads to, MM_NO_NODE out of the graph. */
    int peer; /* Index of the matching door in that room. */
    int leaves_area; /* MM_AREA_* of the room outside the graph, MM_AREA_HERE otherwise. */
} MmWorldDoor;

typedef struct {
    unsigned id; /* Address of the original room header: a stable name, e.g. 0x91F8 = Landing Site. */
    int area; /* MM_MAP_*: the region whose map has it. */
    int screens_w, screens_h; /* Size in 16x16-block screens. */
    int map_x, map_y; /* Position on the region map, in map cells. */
    int room; /* The playable room in the room catalog (room_get), MM_NO_NODE if not built. */
    int door_count;
    const MmWorldDoor *doors;
} MmWorldNode;

/* Map cells of a region, one per screen: walls as bits, or MM_MAP_NONE where there is no room. */
#define MM_MAP_COLUMNS 64
#define MM_MAP_ROWS 32
#define MM_MAP_NONE 0xFF
#define MM_MAP_INTERIOR 4 /* Solid room fill for a position outside the chart. */
#define MM_MAP_BYTES (MM_MAP_COLUMNS / 8 * MM_MAP_ROWS) /* Explored cells, one bit each. */
/* The part shown around Samus on the status bar. */
#define MM_MINIMAP_COLUMNS 5
#define MM_MINIMAP_ROWS 3

/* Map cell of a point of a room, in room pixels; held inside the room's own cells. */
void mm_map_cell(const MmWorldNode *node, int x, int y, int *column, int *row);
int mm_map_explored(const unsigned char *explored, int column, int row);
void mm_map_explore(unsigned char *explored, int column, int row);
/* Revealing the region does not mark its rooms visited. */
void mm_minimap(const unsigned char walls[MM_MAP_ROWS][MM_MAP_COLUMNS], const unsigned char *explored,
                int revealed, int column, int row, unsigned char cells[MM_MINIMAP_ROWS][MM_MINIMAP_COLUMNS]);

/* Fills order with the rooms reachable from start without leaving the graph, in discovery
   order (breadth first); returns how many. Stops at capacity. */
int mm_world_reach(const MmWorldNode *nodes, int count, int start, int *order, int capacity);
/* Node of a catalog room, MM_NO_NODE if none. */
int mm_world_node_of_room(const MmWorldNode *nodes, int count, int room);
/* Whether every door that stays in the graph is answered by its peer on the opposite wall. */
int mm_world_consistent(const MmWorldNode *nodes, int count);
#endif
