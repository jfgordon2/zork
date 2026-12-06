#include "world_map.h"

#include "video.h"

#define INK RGB(18, 25, 23)
#define PANEL RGB(27, 43, 36)
#define ROOM RGB(34, 45, 39)
#define GRID_DOT RGB(48, 66, 56)
#define LINE RGB(101, 112, 88)
#define GOLD RGB(249, 195, 109)
#define PAPER RGB(250, 233, 201)
#define DIM RGB(170, 184, 160)
#define HERE RGB(115, 208, 196)

enum { WORLD_PANEL_Y = 15, WORLD_CELL_W = 62, WORLD_CELL_H = 34, WORLD_CELL_H_PIXELS = 30,
       WORLD_STEP_X = 81, WORLD_STEP_Y = 40, WORLD_SHADOW_Y = 4 };

typedef struct { int8_t x, y; } MapVector;
typedef struct { int x, y; } MapPoint;

static MapVector direction_vector(unsigned direction) {
    static const MapVector vectors[13] = {
        {0, -1}, {1, 0}, {0, 1}, {-1, 0}, {1, -1}, {1, 1}, {-1, 1}, {-1, -1},
        {0, -2}, {0, 2}, {0, 2}, {0, -2}, {2, 2}
    };
    return direction <= GRAPH_DIR_OTHER ? vectors[direction] : (MapVector){0, 0};
}

void world_map_offset(unsigned direction, int16_t *dx, int16_t *dy) {
    MapVector vector = direction_vector(direction);
    *dx = vector.x;
    *dy = vector.y;
}

static unsigned edge_direction(const GraphEdge *edge, WorldMapDirectionFn map_direction) {
    return map_direction ? map_direction(edge) : edge->dir_flags & GRAPH_DIRECTION_MASK;
}

static uint8_t edge_other(const GraphEdge *edge, unsigned room, unsigned *direction,
                          WorldMapDirectionFn map_direction) {
    if (!edge->to || (edge->from != room && edge->to != room)) return 0;
    unsigned dir = edge_direction(edge, map_direction);
    if ((dir >= 8 && dir <= 11) || dir == WORLD_MAP_NO_LINK || dir == WORLD_MAP_HISTORY_LINK)
        return 0;
    // A schematic ride or portal link gets adjacent space like any other
    // connection, without claiming a compass bearing or a floor change.
    if (dir == WORLD_MAP_TRANSFER_LINK) dir = 1;
    if (edge->from == room) {
        *direction = dir;
        return edge->to;
    }
    *direction = world_graph_opposite(dir);
    return edge->from;
}

static bool occupied(const WorldNode *nodes, unsigned count, int x, int y) {
    for (unsigned i = 0; i < count; i++)
        if (nodes[i].x == x && nodes[i].y == y) return true;
    return false;
}

static void nudge(const WorldNode *nodes, unsigned count, int *x, int *y) {
    static const int8_t offsets[][2] = {
        {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, -1}, {1, -1}, {-1, 1},
        {2, 0}, {-2, 0}, {0, 2}, {0, -2}, {2, 2}, {-2, -2}, {2, -2}, {-2, 2}
    };
    int base_x = *x, base_y = *y;
    if (!occupied(nodes, count, base_x, base_y)) return;
    for (unsigned i = 0; i < sizeof(offsets) / sizeof(offsets[0]); i++) {
        *x = base_x + offsets[i][0];
        *y = base_y + offsets[i][1];
        if (!occupied(nodes, count, *x, *y)) return;
    }
    *x = base_x;
    *y = base_y;
}

static unsigned find_node(const WorldNode *nodes, unsigned count, unsigned room) {
    for (unsigned i = 0; i < count; i++) if (nodes[i].room == room) return i;
    return count;
}

unsigned world_map_layout(const WorldGraph *graph, unsigned root, unsigned anchor,
                          WorldNode *nodes, unsigned capacity, WorldMapDirectionFn map_direction) {
    bool placed[256], present[256];
    for (unsigned i = 0; i < 256; i++) placed[i] = present[i] = false;
    for (unsigned i = 0; i < graph->count; i++) {
        unsigned dir = edge_direction(&graph->edges[i], map_direction);
        if ((dir >= 8 && dir <= 11) || dir == WORLD_MAP_HISTORY_LINK) continue;
        present[graph->edges[i].from] = true;
        if (graph->edges[i].to) present[graph->edges[i].to] = true;
    }

    unsigned count = 0;
    int16_t shelf_x = 0;
    unsigned start_room = 0;
    // Place a fixed hub and its spokes first, even while centered on a neighbor.
    if (anchor && anchor < 256 && present[anchor]) start_room = anchor;
    else if (root && root < 256 && present[root]) start_room = root;
    if (!start_room)
        for (unsigned room = 1; room < 256; room++)
            if (present[room]) { start_room = room; break; }

    while (start_room) {
        unsigned queue[256], head = 0, tail = 0;
        if (count >= capacity) break;
        nodes[count] = (WorldNode){shelf_x, 0, (uint8_t)start_room, 0, 0, false};
        placed[start_room] = true;
        queue[tail++] = start_room;
        int16_t max_x = shelf_x;
        count++;

        while (head < tail) {
            unsigned room = queue[head++];
            unsigned index = find_node(nodes, count, room);
            if (index == count) continue;
            for (unsigned e = 0; e < graph->count; e++) {
                unsigned direction = 0;
                uint8_t other = edge_other(&graph->edges[e], room, &direction, map_direction);
                if (!other || placed[other] || count >= capacity) continue;
                MapVector vector = direction_vector(direction);
                int x = nodes[index].x + vector.x;
                int y = nodes[index].y + vector.y;
                nudge(nodes, count, &x, &y);
                nodes[count] = (WorldNode){(int16_t)x, (int16_t)y, other, 0, 0, false};
                placed[other] = true;
                queue[tail++] = other;
                if (x > max_x) max_x = (int16_t)x;
                count++;
            }
        }

        shelf_x = (int16_t)(max_x + 3);
        start_room = 0;
        for (unsigned room = 1; room < 256; room++)
            if (present[room] && !placed[room]) { start_room = room; break; }
    }
    return count;
}

static void world_line(int x, int y, int tx, int ty, Color color, unsigned style) {
    if ((x < 0 && tx < 0) || (x >= SCREEN_W && tx >= SCREEN_W) ||
        (y < WORLD_PANEL_Y && ty < WORLD_PANEL_Y) || (y >= 145 && ty >= 145)) return;
    int dx = tx > x ? tx - x : x - tx, dy = ty > y ? ty - y : y - ty;
    int step_x = (tx > x) - (tx < x), step_y = (ty > y) - (ty < y);
    int error = dx - dy, steps = dx > dy ? dx : dy;
    for (int i = 0; i <= steps; i++) {
        bool draw = style == MAP_STYLE_TWO_WAY;
        if (style == MAP_STYLE_UNRETURNED || style == MAP_STYLE_ONE_WAY)
            draw = (i / 4) % 2 == 0;
        else if (style == MAP_STYLE_CONDITIONAL) draw = i % 4 == 0;
        else if (style == MAP_STYLE_TRANSFER) draw = i % 5 < 2;
        if (draw && (unsigned)x < SCREEN_W && (unsigned)y < SCREEN_H) pixel(x, y, color);
        if (x == tx && y == ty) {
            if (style == MAP_STYLE_ONE_WAY)
                for (int a = -2; a <= 2; a++) {
                    int ax = tx - step_x * 3 + a * step_y;
                    int ay = ty - step_y * 3 + a * step_x;
                    if ((unsigned)ax < SCREEN_W && (unsigned)ay < SCREEN_H) pixel(ax, ay, color);
                }
            return;
        }
        int twice = 2 * error;
        if (twice > -dy) { error -= dy; x += step_x; }
        if (twice < dx) { error += dx; y += step_y; }
    }
}

static MapPoint edge_endpoint(MapPoint center, MapPoint toward) {
    int hw = WORLD_CELL_W / 2 - 2, hh = WORLD_CELL_H_PIXELS / 2 - 2;
    return (MapPoint){
        center.x + ((toward.x > center.x) - (toward.x < center.x)) * hw,
        center.y + ((toward.y > center.y) - (toward.y < center.y)) * hh,
    };
}

static MapPoint node_center(const WorldNode *node, int16_t pan_x, int16_t pan_y) {
    return (MapPoint){
        8 + (node->x - pan_x) * WORLD_STEP_X + WORLD_CELL_W / 2,
        18 + (node->y - pan_y) * WORLD_STEP_Y + WORLD_CELL_H_PIXELS / 2,
    };
}

// True when no part of a connection can reach the map panel. Every segment of a
// connection, including its routing through the gaps and a one-way arrowhead,
// stays within the two room centers padded by half a grid step.
static bool connection_offscreen(const WorldNode *from, const WorldNode *to, int16_t pan_x, int16_t pan_y) {
    MapPoint a = node_center(from, pan_x, pan_y), b = node_center(to, pan_x, pan_y);
    int left = (a.x < b.x ? a.x : b.x) - WORLD_STEP_X / 2 - 1;
    int right = (a.x > b.x ? a.x : b.x) + WORLD_STEP_X / 2 + 1;
    int top = (a.y < b.y ? a.y : b.y) - WORLD_STEP_Y / 2 - 1;
    int bottom = (a.y > b.y ? a.y : b.y) + WORLD_STEP_Y / 2 + 1;
    return right < 0 || left >= SCREEN_W || bottom < WORLD_PANEL_Y || top >= 145;
}

static void draw_connection(const WorldNode *from, const WorldNode *to,
                            int16_t pan_x, int16_t pan_y, Color color, unsigned style) {
    if (from == to) return;
    MapPoint a = node_center(from, pan_x, pan_y), b = node_center(to, pan_x, pan_y);
    int dx = b.x - a.x, dy = b.y - a.y;
    MapPoint points[6] = {a};
    unsigned count = 1;
    // Adjacent tiles can connect directly. Longer links use the gaps between
    // rows and columns so they cannot look like they enter another room.
    if (dx < -WORLD_STEP_X || dx > WORLD_STEP_X || dy < -WORLD_STEP_Y || dy > WORLD_STEP_Y) {
        int side_a = a.x + (dx < 0 ? -WORLD_STEP_X / 2 - 1 : WORLD_STEP_X / 2);
        int side_b = dx ? b.x + (dx > 0 ? -WORLD_STEP_X / 2 - 1 : WORLD_STEP_X / 2) : side_a;
        int between_rows = (a.y < b.y ? a.y : b.y) + WORLD_STEP_Y / 2;
        if (dy) points[count++] = (MapPoint){side_a, a.y};
        if (dx) {
            points[count++] = (MapPoint){dy ? side_a : a.x, between_rows};
            points[count++] = (MapPoint){dy ? side_b : b.x, between_rows};
        }
        if (dy) points[count++] = (MapPoint){side_b, b.y};
    }
    points[count++] = b;
    points[0] = edge_endpoint(a, points[1]);
    points[count - 1] = edge_endpoint(b, points[count - 2]);
    for (unsigned i = 1; i < count; i++) {
        MapPoint start = points[i - 1], end = points[i];
        if (start.x == end.x && start.y == end.y) continue;
        unsigned segment_style = style == MAP_STYLE_ONE_WAY && i + 1 < count
            ? MAP_STYLE_UNRETURNED : style;
        world_line(start.x, start.y, end.x, end.y, color, segment_style);
    }
}

bool world_map_node_visible(const WorldNode *node, int16_t pan_x, int16_t pan_y) {
    int x = 8 + (node->x - pan_x) * WORLD_STEP_X;
    int y = 18 + (node->y - pan_y) * WORLD_STEP_Y;
    return x >= 0 && y >= WORLD_PANEL_Y && x + WORLD_CELL_W <= SCREEN_W && y + WORLD_CELL_H_PIXELS <= 143;
}

static void draw_shadow_copies(const WorldNode *nodes, unsigned count,
                               int16_t pan_x, int16_t pan_y) {
    for (unsigned i = 0; i < count; i++) {
        if (!(nodes[i].flags & 15)) continue;
        int x = 8 + (nodes[i].x - pan_x) * WORLD_STEP_X;
        int y = 18 + (nodes[i].y - pan_y) * WORLD_STEP_Y;
        if (x < 0 || y < WORLD_PANEL_Y || x + WORLD_CELL_W > SCREEN_W ||
            y + WORLD_CELL_H_PIXELS > 143) continue;
        bool lower = (nodes[i].flags & (1u << 1)) || (nodes[i].flags & (1u << 2));
        bool upper = (nodes[i].flags & (1u << 0)) || (nodes[i].flags & (1u << 3));
        if (lower && x + 5 + WORLD_CELL_W <= SCREEN_W && y + WORLD_SHADOW_Y + WORLD_CELL_H_PIXELS <= 143)
            box(x + 5, y + WORLD_SHADOW_Y, WORLD_CELL_W, WORLD_CELL_H_PIXELS, PAPER, PAPER);
        if (upper && x - 5 >= 0 && y - WORLD_SHADOW_Y >= WORLD_PANEL_Y)
            box(x - 5, y - WORLD_SHADOW_Y, WORLD_CELL_W, WORLD_CELL_H_PIXELS, PANEL, DIM);
    }
}

void draw_world_map(const WorldGraph *graph, const WorldNode *nodes, unsigned count,
                    int16_t pan_x, int16_t pan_y, uint8_t selected, uint8_t current,
                    WorldLabelFn label_fn, WorldMapDirectionFn map_direction, WorldMapStyleFn style_fn,
                    uint8_t route_from, const uint8_t *route_rooms, const uint8_t *route_directions,
                    unsigned route_len) {
    fill(0, WORLD_PANEL_Y, SCREEN_W, 130, PANEL);
    for (int y = WORLD_PANEL_Y + 7; y < WORLD_PANEL_Y + 130; y += 8)
        for (int x = 4; x < SCREEN_W; x += 8)
            pixel(x, y, GRID_DOT);
    if (!count) {
        return;
    }
    // Room-to-node lookups for every connection; the first node for a room wins,
    // as node_index would find it.
    enum { NO_NODE = 0xff };
    uint8_t slot[256];
    for (unsigned room = 0; room < 256; room++) slot[room] = NO_NODE;
    for (unsigned i = count; i > 0; i--) slot[nodes[i - 1].room] = (uint8_t)(i - 1);
#define NODE_SLOT(room) (slot[(room) & 0xff] == NO_NODE ? count : (unsigned)slot[(room) & 0xff])

    for (unsigned i = 0; i < graph->count; i++) {
        const GraphEdge *edge = &graph->edges[i];
        unsigned edge_dir = edge_direction(edge, map_direction);
        if (!edge->to || (edge_dir >= 8 && edge_dir <= 11) || edge_dir == WORLD_MAP_NO_LINK) continue;
        unsigned style = style_fn(edge);
        if (style == MAP_STYLE_NONE) continue;
        unsigned a = NODE_SLOT(edge->from);
        unsigned b = NODE_SLOT(edge->to);
        if (a == count || b == count || connection_offscreen(&nodes[a], &nodes[b], pan_x, pan_y)) continue;
        Color color = style == MAP_STYLE_ONE_WAY ? UI_WARNING :
                      style == MAP_STYLE_TRANSFER ? HERE : LINE;
        draw_connection(&nodes[a], &nodes[b], pan_x, pan_y, color, style);
    }

    for (unsigned i = 0; i < count; i++) {
        if (!nodes[i].frontier || !nodes[i].from) continue;
        unsigned a = NODE_SLOT(nodes[i].from);
        if (a == count || connection_offscreen(&nodes[a], &nodes[i], pan_x, pan_y)) continue;
        draw_connection(&nodes[a], &nodes[i], pan_x, pan_y, DIM, MAP_STYLE_UNRETURNED);
    }

    if (route_from && route_len) {
        unsigned from = route_from;
        for (unsigned i = 0; i < route_len; i++) {
            unsigned to = route_rooms[i];
            GraphEdge step = {(uint8_t)from, route_directions[i], (uint8_t)to};
            unsigned direction = edge_direction(&step, map_direction);
            unsigned a = NODE_SLOT(from);
            unsigned b = NODE_SLOT(to);
            if (a < count && b < count && (direction < 8 || direction == GRAPH_DIR_OTHER))
                draw_connection(&nodes[a], &nodes[b], pan_x, pan_y, GOLD, MAP_STYLE_TWO_WAY);
            from = to;
        }
    }

    draw_shadow_copies(nodes, count, pan_x, pan_y);

    for (unsigned i = 0; i < count; i++) {
        int x = 8 + (nodes[i].x - pan_x) * WORLD_STEP_X;
        int y = 18 + (nodes[i].y - pan_y) * WORLD_STEP_Y;
        if (x < 0 || y < WORLD_PANEL_Y || x + WORLD_CELL_W > SCREEN_W ||
            y + WORLD_CELL_H_PIXELS > 143) continue;
        bool here = nodes[i].room == current;
        bool chosen = nodes[i].room == selected;
        Color background = nodes[i].frontier ? PANEL : (here ? INK : ROOM);
        Color edge = chosen ? GOLD : here ? HERE : nodes[i].frontier ? DIM : LINE;
        box(x, y, WORLD_CELL_W, WORLD_CELL_H_PIXELS, background, edge);
        char text[48];
        if (nodes[i].frontier) {
            text[0] = '?'; text[1] = 0;
        } else label_fn(nodes[i].room, text);
        paragraph(x + 7, y + 3, WORLD_CELL_W - 11, 3, text,
                  here ? HERE : nodes[i].frontier ? DIM : PAPER);
        bool has_items = !nodes[i].frontier && (nodes[i].flags & WORLD_NODE_ITEMS);
        if (here) fill(x + 1, y + 2, 2, has_items ? WORLD_CELL_H_PIXELS - 12 : WORLD_CELL_H_PIXELS - 4, HERE);
        if (has_items) {
            // Five-pixel satchel fits in the margin to the left of the room name.
            int bag_x = x + 2, bag_y = y + WORLD_CELL_H_PIXELS - 8;
            fill(bag_x + 1, bag_y, 3, 1, GOLD);
            fill(bag_x, bag_y + 1, 5, 4, GOLD);
            pixel(bag_x + 2, bag_y + 2, background);
            fill(bag_x + 1, bag_y + 5, 3, 1, GOLD);
        }
    }
#undef NODE_SLOT
}
