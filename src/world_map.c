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
#define WARN RGB(220, 96, 82)

enum { WORLD_PANEL_Y = 15, WORLD_CELL_W = 62, WORLD_CELL_H = 34, WORLD_CELL_H_PIXELS = 30,
       WORLD_STEP_X = 81, WORLD_STEP_Y = 40 };

typedef struct { int8_t x, y; } MapVector;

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

static uint8_t edge_other(const GraphEdge *edge, unsigned room, unsigned *direction) {
    unsigned dir = edge->dir_flags & GRAPH_DIRECTION_MASK;
    if (dir >= 8 && dir <= 11) return 0;
    if (edge->from == room && edge->to) {
        *direction = dir;
        return edge->to;
    }
    if (edge->to == room && edge->from) {
        *direction = world_graph_opposite(dir);
        return edge->from;
    }
    return 0;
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

unsigned world_map_layout(const WorldGraph *graph, unsigned root,
                          WorldNode *nodes, unsigned capacity) {
    bool placed[256], present[256];
    for (unsigned i = 0; i < 256; i++) placed[i] = present[i] = false;
    for (unsigned i = 0; i < graph->count; i++) {
        unsigned dir = graph->edges[i].dir_flags & GRAPH_DIRECTION_MASK;
        if (dir >= 8 && dir <= 11) continue;
        present[graph->edges[i].from] = true;
        if (graph->edges[i].to) present[graph->edges[i].to] = true;
    }

    unsigned count = 0;
    int16_t shelf_x = 0;
    unsigned start_room = 0;
    if (root && root < 256 && present[root]) start_room = root;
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
                uint8_t other = edge_other(&graph->edges[e], room, &direction);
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
    int dx = tx > x ? tx - x : x - tx, dy = ty > y ? ty - y : y - ty;
    int step_x = x < tx ? 1 : -1, step_y = y < ty ? 1 : -1;
    int error = dx - dy, steps = dx > dy ? dx : dy;
    for (int i = 0; i <= steps; i++) {
        bool draw = style == MAP_STYLE_TWO_WAY || style == MAP_STYLE_STATIC;
        if (style == MAP_STYLE_UNRETURNED || style == MAP_STYLE_ONE_WAY)
            draw = (i / 4) % 2 == 0;
        else if (style == MAP_STYLE_CONDITIONAL) draw = i % 4 == 0;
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

static unsigned node_index(const WorldNode *nodes, unsigned count, unsigned room) {
    for (unsigned i = 0; i < count; i++) if (nodes[i].room == room) return i;
    return count;
}

static void edge_endpoint(int cx, int cy, int tx, int ty, int *x, int *y) {
    int dx = tx - cx, dy = ty - cy;
    int hw = WORLD_CELL_W / 2 - 2, hh = WORLD_CELL_H_PIXELS / 2 - 2;
    *x = dx > 0 ? cx + hw : dx < 0 ? cx - hw : cx;
    *y = dy > 0 ? cy + hh : dy < 0 ? cy - hh : cy;
}

static void node_segment(const WorldNode *a, const WorldNode *b,
                         int16_t pan_x, int16_t pan_y,
                         int *x1, int *y1, int *x2, int *y2) {
    int ax = 8 + (a->x - pan_x) * WORLD_STEP_X + WORLD_CELL_W / 2;
    int ay = 18 + (a->y - pan_y) * WORLD_STEP_Y + WORLD_CELL_H_PIXELS / 2;
    int bx = 8 + (b->x - pan_x) * WORLD_STEP_X + WORLD_CELL_W / 2;
    int by = 18 + (b->y - pan_y) * WORLD_STEP_Y + WORLD_CELL_H_PIXELS / 2;
    edge_endpoint(ax, ay, bx, by, x1, y1);
    edge_endpoint(bx, by, ax, ay, x2, y2);
}

static void draw_shadow_copies(const WorldNode *nodes, unsigned count,
                               int16_t pan_x, int16_t pan_y) {
    for (unsigned i = 0; i < count; i++) {
        if (!nodes[i].flags) continue;
        int x = 8 + (nodes[i].x - pan_x) * WORLD_STEP_X;
        int y = 18 + (nodes[i].y - pan_y) * WORLD_STEP_Y;
        if (x < 0 || y < WORLD_PANEL_Y || x + WORLD_CELL_W > SCREEN_W ||
            y + WORLD_CELL_H_PIXELS > 143) continue;
        bool lower = (nodes[i].flags & (1u << 1)) || (nodes[i].flags & (1u << 2));
        bool upper = (nodes[i].flags & (1u << 0)) || (nodes[i].flags & (1u << 3));
        if (lower && x + 5 + WORLD_CELL_W <= SCREEN_W && y + 5 + WORLD_CELL_H_PIXELS <= 143)
            box(x + 5, y + 5, WORLD_CELL_W, WORLD_CELL_H_PIXELS, PAPER, PAPER);
        if (upper && x - 5 >= 0 && y - 5 >= WORLD_PANEL_Y)
            box(x - 5, y - 5, WORLD_CELL_W, WORLD_CELL_H_PIXELS, PANEL, DIM);
    }
}

void draw_world_map(const WorldGraph *graph, const WorldNode *nodes, unsigned count,
                    int16_t pan_x, int16_t pan_y, uint8_t selected, uint8_t current,
                    WorldLabelFn label_fn, uint8_t route_from,
                    const uint8_t *route, unsigned route_len, bool warning) {
    fill(0, WORLD_PANEL_Y, SCREEN_W, 130, PANEL);
    for (int y = WORLD_PANEL_Y + 7; y < WORLD_PANEL_Y + 130; y += 8)
        for (int x = 4; x < SCREEN_W; x += 8)
            pixel(x, y, GRID_DOT);
    if (!count) {
        return;
    }

    for (unsigned i = 0; i < graph->count; i++) {
        const GraphEdge *edge = &graph->edges[i];
        unsigned edge_dir = edge->dir_flags & GRAPH_DIRECTION_MASK;
        if (!edge->to || (edge_dir >= 8 && edge_dir <= 11)) continue;
        unsigned a = node_index(nodes, count, edge->from);
        unsigned b = node_index(nodes, count, edge->to);
        if (a == count || b == count) continue;
        int x1, y1, x2, y2;
        node_segment(&nodes[a], &nodes[b], pan_x, pan_y, &x1, &y1, &x2, &y2);
        if ((x1 < -40 && x2 < -40) || (x1 > 280 && x2 > 280) ||
            (y1 < -30 && y2 < -30) || (y1 > 190 && y2 > 190)) continue;
        unsigned style = MAP_STYLE_TWO_WAY;
        if (edge->dir_flags & GRAPH_ONE_WAY) style = MAP_STYLE_ONE_WAY;
        else if (edge->dir_flags & GRAPH_CONDITIONAL) style = MAP_STYLE_CONDITIONAL;
        else if (edge->dir_flags & GRAPH_UNRETURNED) style = MAP_STYLE_UNRETURNED;
        Color color = style == MAP_STYLE_ONE_WAY ? WARN :
                      style == MAP_STYLE_CONDITIONAL ? GOLD : LINE;
        world_line(x1, y1, x2, y2, color, style);
    }

    for (unsigned i = 0; i < count; i++) {
        if (!nodes[i].frontier || !nodes[i].from) continue;
        unsigned a = node_index(nodes, count, nodes[i].from);
        if (a == count) continue;
        int x1, y1, x2, y2;
        node_segment(&nodes[a], &nodes[i], pan_x, pan_y, &x1, &y1, &x2, &y2);
        if ((x1 < -40 && x2 < -40) || (x1 > 280 && x2 > 280) ||
            (y1 < -30 && y2 < -30) || (y1 > 190 && y2 > 190)) continue;
        world_line(x1, y1, x2, y2, DIM, MAP_STYLE_UNRETURNED);
    }

    if (route_from && route_len) {
        unsigned from = route_from;
        for (unsigned i = 0; i < route_len; i++) {
            unsigned to = world_graph_destination(graph, from, route[i]);
            if (!to) break;
            unsigned a = node_index(nodes, count, from);
            unsigned b = node_index(nodes, count, to);
            if (a < count && b < count) {
                int x1, y1, x2, y2;
                node_segment(&nodes[a], &nodes[b], pan_x, pan_y, &x1, &y1, &x2, &y2);
                world_line(x1, y1, x2, y2, warning ? WARN : GOLD,
                           warning ? MAP_STYLE_ONE_WAY : MAP_STYLE_TWO_WAY);
            }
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
        if (here) fill(x + 1, y + 2, 2, WORLD_CELL_H_PIXELS - 4, HERE);
    }


}
