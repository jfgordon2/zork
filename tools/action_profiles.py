#!/usr/bin/env python3
"""Compile route-audited menus into object-wide and state-specific verb masks."""

import csv
import json
import pathlib
import re
import sys


def read_probe_verbs(path):
    verbs = []
    pattern = re.compile(r'PROBE_VERB\("([^"\\]*)", "([^"\\]*)"\)')
    for line in pathlib.Path(path).read_text(encoding="utf-8").splitlines():
        match = pattern.fullmatch(line.strip())
        if not match:
            raise ValueError(f"invalid probe verb declaration: {line}")
        verbs.append(match.group(2))
    if len(verbs) != 32 or len(set(verbs)) != len(verbs):
        raise ValueError("the candidate verb mask must contain 32 unique verbs")
    return verbs


def main(source, destination, verb_def):
    probe_verbs = read_probe_verbs(verb_def)
    object_masks = {}
    state_masks = {}
    state_row_masks = {}
    state_menus = {}
    conflicting_states = set()
    vertical_route_masks = {}
    unverified_vertical_routes = set()
    verified_menus = {}
    carried_menus = {}
    # A matching structural key alone is insufficient for objects that
    # depend on hidden flags. Opt in only after auditing those differences.
    lookup_objects = {(0, 75, 100), (1, 16, 178), (1, 46, 100)}
    with open(source, newline="", encoding="utf-8") as stream:
        for row in csv.reader(stream, delimiter="\t"):
            if len(row) < 7:
                raise ValueError("profile row is missing key fields")
            game, room, obj = int(row[0]), int(row[1]), int(row[2])
            parent, carried, attributes = int(row[3]), int(row[4]), int(row[5], 16)
            count = int(row[6])
            if (game < 0 or room < 0 or obj < 0 or parent < 0 or carried < 0 or
                    attributes < 0 or
                    game >= 3 or room > 65535 or obj > 65535 or parent > 255 or
                    carried not in (0, 1) or attributes > 0xFFFFFFFF):
                raise ValueError(f"profile key is outside mask range: {row[:6]}")
            action_end = 7 + count * 4
            if len(row) not in (action_end, action_end + 2):
                raise ValueError(f"profile for game {game}, object {obj} has a bad action count")
            route_mask = None
            if len(row) == action_end + 2:
                if row[action_end] != "VROUTE":
                    raise ValueError(f"profile for game {game}, object {obj} has unknown metadata")
                route_mask = int(row[action_end + 1], 0)
                if route_mask & ~0x03:
                    raise ValueError(f"profile for game {game}, object {obj} has an invalid vertical route mask")
            verb_mask = 0
            for at in range(7, action_end, 4):
                verb, kind = row[at + 1], int(row[at + 3])
                if kind != 0:  # DO_OBJECT actions only; authored literal forms stay in the base rules.
                    continue
                if verb in probe_verbs:
                    verb_mask |= 1 << probe_verbs.index(verb)
            object_key = (game, obj)
            object_masks[object_key] = object_masks.get(object_key, 0) | verb_mask
            state_key = (game, room, obj, parent, carried, attributes)
            menu = tuple(tuple(row[at:at + 4]) for at in range(7, action_end, 4))
            state_menus.setdefault(state_key, set()).add(menu)
            if (game, room, obj) in lookup_objects or carried:
                if (game, room, obj) in lookup_objects:
                    verified_menus.setdefault(state_key, set()).add(menu)
                if carried:
                    carried_menus.setdefault(object_key, {}).setdefault(state_key, set()).add(menu)
            state_masks[state_key] = state_masks.get(state_key, 0) | verb_mask
            previous_mask = state_row_masks.get(state_key)
            if previous_mask is not None and previous_mask != verb_mask:
                conflicting_states.add(state_key)
            else:
                state_row_masks[state_key] = verb_mask
            if route_mask is not None:
                # Several audited routes may reach the same structural key
                # through different hidden story flags. Only retain directions
                # observed to work in every occurrence of that key.
                vertical_route_masks[state_key] = (
                    vertical_route_masks[state_key] & route_mask
                    if state_key in vertical_route_masks else route_mask
                )
            else:
                # A state reached without a VROUTE record is unverified; do not
                # claim a direction that was only measured in another occurrence.
                unverified_vertical_routes.add(state_key)

    for state_key in unverified_vertical_routes:
        vertical_route_masks.pop(state_key, None)

    # The ordinary bag menu has no clue words, travel, item-use commands,
    # or state-changing toggles. Require complete agreement across at least
    # two rooms and emit only exact observed keys.
    ordinary_bag_menu = (
        ("Examine", "examine", "-", "0"),
        ("Drop", "drop", "-", "0"),
        ("Put in...", "put", "in", "2"),
        ("Shake", "shake", "-", "0"),
        ("Smell", "smell", "-", "0"),
        ("More actions...", "-", "-", "8"),
    )
    for states in carried_menus.values():
        if len({key[1] for key in states}) >= 2 and all(
                menus == {ordinary_bag_menu} for menus in states.values()):
            verified_menus.update(states)

    # What to show while the filter is still working. A situation whose menu
    # was recorded differently depends on hidden story flags, and gets menu 0:
    # nothing to preview.
    # A carried item whose menu was the same in every room it was recorded in is
    # also listed under room 0, which no story uses, for the rooms it was not.
    anywhere = {}
    for (game, room, obj, parent, carried, attributes), variants in state_menus.items():
        if carried:
            anywhere.setdefault((game, 0, obj, parent, carried, attributes), []).append(variants)
    for key, rooms in anywhere.items():
        if len(rooms) >= 2 and len(set().union(*rooms)) == 1:
            state_menus[key] = rooms[0]
            state_masks[key] = object_masks[(key[0], key[2])]
    preview_rows, preview_menus, state_previews = {}, {(): 0}, {}
    for key, variants in sorted(state_menus.items()):
        menu = min(variants) if len(variants) == 1 else ()
        if len(menu) > 18:
            menu = ()
        rows = tuple(preview_rows.setdefault(row, len(preview_rows)) for row in menu)
        state_previews[key] = preview_menus.setdefault(rows, len(preview_menus))
    if len(preview_rows) > 256 or len(preview_menus) > 65535:
        raise ValueError("too many preview rows or menus for their index types")

    lines = [
        "/* Generated from data/action-profiles.tsv by tools/action_profiles.py. */",
        "typedef struct { uint16_t game, object; uint32_t verbs; } ActionCandidateMask;",
        "typedef struct {",
        "    uint16_t game, room, object, preview;",
        "    uint8_t parent, carried;",
        "    uint32_t attributes, verbs;",
        "} ActionCandidateStateMask;",
        "typedef struct {",
        "    uint16_t game, room, object;",
        "    uint8_t parent, carried, directions;",
        "    uint32_t attributes;",
        "} ActionVerticalRouteMask;",
        "static const ActionCandidateMask action_candidate_masks[] = {",
    ]
    for (game, obj), verbs in sorted(object_masks.items()):
        lines.append(f"    {{{game}, {obj}, 0x{verbs:08x}u}},")
    lines.extend(["};", "static const ActionCandidateStateMask action_candidate_state_masks[] = {"])
    for (key, verbs) in sorted(state_masks.items()):
        game, room, obj, parent, carried, attributes = key
        # A repeated structural key with different observed candidate menus
        # implies hidden story state. Widen that exact key to the object's
        # observed superset; runtime still probes every candidate verb.
        if key in conflicting_states:
            verbs = object_masks[(game, obj)]
        lines.append(
            f"    {{{game}, {room}, {obj}, {state_previews[key]}, {parent}, {carried}, "
            f"0x{attributes:08x}u, 0x{verbs:08x}u}},"
        )
    lines.extend(["};", "static const ActionVerticalRouteMask action_vertical_route_masks[] = {"])
    for key, directions in sorted(vertical_route_masks.items()):
        game, room, obj, parent, carried, attributes = key
        lines.append(
            f"    {{{game}, {room}, {obj}, {parent}, {carried}, {directions}, "
            f"0x{attributes:08x}u}},"
        )
    if not vertical_route_masks:
        lines.append("    {0, 0, 0, 0, 0, 0, 0},")
    lines.extend([
        "};",
        f"#define ACTION_VERTICAL_ROUTE_MASK_COUNT {len(vertical_route_masks)}u",
        "",
    ])
    def action_fields(row):
        *names, kind = row
        return ", ".join(["NULL" if value == "-" else json.dumps(value) for value in names] + [str(int(kind))])

    lines.append("static const Action preview_menu_rows[] = {")
    lines.extend(f"    {{{action_fields(row)}}}," for row in preview_rows)
    if not preview_rows:
        lines.append("    {0},")
    lines.extend(["};", "static const struct { uint8_t count, rows[18]; } preview_menus[] = {"])
    lines.extend(f"    {{{len(rows)}, {{{', '.join(map(str, rows)) or 0}}}}}," for rows in preview_menus)
    lines.extend(["};", ""])
    lines.extend([
        "typedef struct {",
        "    uint16_t game, room, object;",
        "    uint8_t parent, carried, count;",
        "    uint32_t attributes, probe_rows;",
        "    const Action *actions;",
        "} VerifiedPrimaryMenu;",
        "static const VerifiedPrimaryMenu verified_primary_menus[] = {",
    ])
    for key, variants in sorted(verified_menus.items()):
        game, room, obj, parent, carried, attributes = key
        menu = max(variants, key=lambda value: (len(value), value))
        if room > 255 or obj > 255 or not menu or menu[-1][3] != "8" or len(menu) > 18:
            continue
        probe_rows = 0
        if (game, room, obj) == (1, 16, 178) and len(variants) > 1:
            # Only the Gazebo table's optional Take has been verified as
            # independent of the other actions. Anything else needs the full filter.
            without_take = tuple(row for row in menu if row != ("Take", "take", "-", "0"))
            if len(without_take) != len(menu) - 1 or variants != {menu, without_take}:
                continue
            probe_rows = 1 << menu.index(("Take", "take", "-", "0"))
        elif (game, room, obj) == (1, 16, 178) and any(row[1] == "take" for row in menu):
            continue
        elif (game, room, obj) == (1, 46, 100):
            # The object under the mat is tracked separately from the mat.
            # Probe both ways of moving it, and Take can also fail when loaded.
            movable = {("Pull", "pull", "-", "0"), ("Move", "move", "-", "0")}
            take = ("Take", "take", "-", "0")
            with_take = tuple(row for row in menu if row not in movable)
            if (carried or parent != room or take not in with_take or
                    len(menu) - len(with_take) != len(movable) or
                    variants != {menu, with_take}):
                continue
            probe_rows = sum(1 << menu.index(row) for row in movable | {take})
        elif len(variants) > 1:
            continue
        lines.append(f"    {{{game}, {room}, {obj}, {parent}, {carried}, {len(menu)}, "
                     f"0x{attributes:08x}u, 0x{probe_rows:08x}u, (const Action[]){{")
        for name, verb, argument, kind in menu:
            lines.append("        {" + action_fields((name, verb, argument, kind)) + "},")
        lines.append("    }},")
    lines.extend(["    {0, 0, 0, 0, 0, 0, 0, 0, NULL},", "};", ""])
    pathlib.Path(destination).write_text("\n".join(lines), encoding="utf-8")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        raise SystemExit("usage: action_profiles.py INPUT.tsv OUTPUT.inc VERBS.def")
    main(sys.argv[1], sys.argv[2], sys.argv[3])
