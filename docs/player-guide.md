# Player guide

See the [quick controls reference](../README.md#controls) for the room and menu buttons.

## Paths and room actions

Each chapter briefly shows **control tips** as you play. Each tip appears once per chapter and disappears automatically or when you press a button; you won't see one for a control you have already used there. Toggle **Start → Tools → Control tips** to turn them off or on for all three chapters.

Press **Up** in a room to open **Paths**. Press **Select** there to open the map and **B** to return to the selected exit. Use the D-pad to choose a direction and **A** to try it. Paths lists possible exits and spells out diagonal names. The same exits appear in the top bar, including in dark rooms. Triangles show diagonal exits. **U**, **D**, **I**, and **O** mean up, down, in, and out.

In the top bar, teal marks the known way back to the room you just left, and a dim exit never opens. Every other exit is gold, even one that depends on the story; **Paths** says which those are. A teal underline marks the next step of a route you chose on the map.

In Zork III's Royal Puzzle, a surveyed map hides compass moves blocked by the maze walls. Zork II's Oddly-angled Rooms list every direction because the story reorients their passages; the Carousel also offers its randomized **In** and **Out** moves.

You can also open Paths through **Room actions**. Choose **Room actions → Nearby objects** to see the room's objects in one list. **More actions** groups ways to inspect, handle, and combine objects. It lists what makes sense for the object, likeliest first, and then a few attempts the story has its own answer to; **Enter command** accepts any other wording. For actions that require a tool, the target picker starts with the items in your bag; for **Put in**, it starts with containers. **L / R** focuses on characters before objects. While you choose, the menu's title shows the command being built from the highlighted row, such as **Put torch in gold coffin** or **Robot, go east**; **...** marks a word the next menu fills in. See [the route state audit](audits/route-state-audit.md) for trace results and remaining QA checks.

In **Paths**, look for **Way back** beside the known return route and a red label beside an exit that something in plain sight is blocking, such as **Troll**, **Closed** or **Nailed shut**. The label can also say what is holding you back: **Too bulky** for a load that won't fit, or **Tied** while your balloon is moored. **Uncertain** marks exits that may not let you through, when nothing you can see explains why. These labels go away once the exit is known to be open. **No way** marks a few exits that never open but have a message worth reading. **Random** means the exit could lead to any of several rooms. Hold a D-pad direction to scroll through lists, move through pickers, or page through story text. Backing out of a menu returns you to your current story page.

The divider in **Room actions** separates free options, including **Score**, from actions that can spend a turn. Room actions lists an option only where it can do something: **Take all** when something takeable is in view, **Drop all** when you carry something, and **Pray**, **Launch** and **Dive** where the story moves you. **Other actions** lists the commands that name nothing, such as **Jump**, **Yell** and **Make a wish**, and works anywhere. Most only earn a joke, but jumping from a height is as deadly as it sounds. **Enter command** still offers every verb anywhere. **Check health** runs the story's original Diagnose command and spends one turn.

Entering a room puts focus on **Room actions**. When an action reveals an object, focus moves to it. If several appear together, use **R** to browse them in sequence.

Press **B** to clear object focus. With **Room actions** in focus, **B** switches between the room description and the latest reply without spending a turn. Use **Left / Right** to turn pages; a gold arrow beside the last line, with **More** where there is room, means the text continues. When you take, open or close something, a one-word reply names it, as in **Leaflet taken.**; **Story so far** keeps the original wording. Both texts remember your page until the next command.

Press **Start** to pause from the room, Paths, Bag, or an action menu. **Resume** returns you to where you paused. On the keyboard, **Start** sends the command or spoken line.

Choose **Start → Tools → Description length** to set how much the story describes when you enter rooms. **Brief** gives full descriptions on your first visit, **Verbose** gives them on every visit, and **Superbrief** shows only the room name. You can still use **Look** for the full description. The setting is kept with your chapter save.

## Carried items

Press **Select** to open the Bag. The header shows the weight of your gear and how much gear you can carry, starting at **Load 0/95** with an empty Bag at full capacity. The numbers on the right show each item's weight in story units. A container's number includes its contents, and any visible contents appear indented beneath it. Light sources that burn down show what is left beside their weight: a five-part bar for the lantern or lamp and the candles, gold while lit, and a count of matches left on the matchbook.

## Adjust difficulty

Choose **Start → Game → Adjust difficulty**. Use **Up / Down** to move and **A** to toggle an option. The settings apply immediately and are remembered across all three chapters. Each starts off for a new cartridge. An option the current chapter ignores, such as **Gentler thief** outside Zork I or **Forgiving deaths** in Zork III, is dimmed with the chapters it applies to, and the cursor steps over it.

- **Increased carrying capacity** adds 25 units to the pickup limit. Injuries still reduce your available capacity.
- **Predictable pickups** removes ordinary pickup fumbles when you are holding many items. Weight and the Wizard’s Fumble spell still apply.
- **Longer-lasting light** makes the brass lantern, the candles, and each match burn about twice as long. The lantern and candles still dim before they go out.
- **Gentler combat** softens heavy hits in Zork I and III and makes the Wizard cast hostile spells less often in Zork II.
- **Gentler thief** stops the thief in Zork I from taking the lantern, torch, candles, or matchbook, whether you carry them or leave them in a room. He still steals other treasures.
- **More time in hazards** slows selected timers. These include the flood and river in Zork I, the gas cage and crumbling ledge in Zork II, and the lake dive, pine wall and earthquake in Zork III. The slower earthquake gives you longer to cross the aqueduct before it collapses.
- **Forgiving deaths** keeps your score when you die. Zork I and Zork II normally take 10 points for each death; Zork III takes none. The story's own limit on deaths still applies.
- **Keep belongings on death** leaves everything you carry with you when you die, instead of scattering it around the map. Other effects of dying, such as lost points, still apply.
- **Hint nudges** shows a teal **Hint available** on the right of the row above the story text when you seem stuck on a puzzle. It appears after you return to a room three times, or spend about ten turns there, while that room has an unsolved goal with a hint in Objectives. A hazard warning takes its place while one is showing. Room attention is kept in your save.

## Story history

Choose **Start → Story → Story so far** to review commands and story responses, newest first. Use **R** or **Right** for older pages, **L** or **Left** for newer pages, and **B** to return to the pause menu. **Start → Story → Last response** pages through the current story response the same way. The game keeps as much recent transcript as fits in memory and in your save. Older entries are trimmed when space runs out.

## Hints

Choose **Start → Story → Hints** for help. **Hints for this room** shows topics for your location and visible objects. **Browse all hints** opens the complete InvisiClues guide, starting with a **Getting started** section of questions about playing on this cartridge, such as where treasures go, keeping your lamp lit, and saying a word with the controller. **Start → Story → Objectives** opens a checklist of the goals you have found, under the chapter's goal and your score. An objective appears only once you meet it, and gets a check mark once you finish it. Open objectives come before finished ones, with anything urgent marked **Now** and this room's marked **Here**. An objective with several steps lists them under it as dots once each step is plain, crossing each out as you do it, with a dim line counting the steps not shown yet. The trophy case's count shows beside the chapter's goal, and when you choose the demon's gifts, the Workroom's spheres or the Dungeon Master's things you carry, the panel shows how far along you are, such as **6/7**, beside its hint count. The panel below shows the chosen objective's room and its next step in a sentence. Press **A** to open its hints, with that sentence as the first one, or **Select** to mark its room on the map so the route guidance leads you there. Your objectives are kept in your save. If you die in Zork I and wander as a spirit, **Not dead yet** comes first. Open a hint topic and press **A** to reveal one clue at a time. Use **Left / Right** to page through long clues, **L** to revisit an earlier clue, and **B** to go back. Reading hints does not advance the story. [Source and credits](../stories/hints/README.md)

The complete original InvisiClues guides are available online for [Zork I](https://dfabulich.github.io/infocom-hints-html/zork-i-the-great-underground-empire.html), [Zork II](https://dfabulich.github.io/infocom-hints-html/zork-ii-the-wizard-of-frobozz.html), and [Zork III](https://dfabulich.github.io/infocom-hints-html/zork-iii-the-dungeon-master.html).

## Map

Choose **Start → Story → Map** to open the discovered world map. The D-pad pans the view, **L** loads the Up/Out room, **R** loads the Down/In room, **Select** centers the map on your current room, and **B** returns to the menu you opened the map from.

Highlight a visited room and press **A** to mark it. You can also mark a **?** room when a confirmed exit from a visited room currently leads there. The map traces the route through visited rooms, and **Paths** labels the next direction. An unvisited destination appears as **?** until you arrive. Your mark stays in place if the game has no confirmed route. Press **A** again on the marked room to clear it.

- Solid edges are two-way, dashed edges have only been walked one way, dotted edges are conditional, and an arrow marks a refused return. A `?` box is a room you have seen an exit toward but not entered.
- Teal dotted links mark past rides, portals, and time jumps. Guidance uses predictable walking exits, including the Carousel's compass exits when the room is stopped.
- Vertical exits appear as same-size shadow copies behind each visible room: **Down/In** use a filled bottom-right shadow, **Up/Out** use an outline-only top-left shadow. There is no text in the shadow.
- **L/R** load the vertical room into the map with its own connections. The map shows a `?` for unvisited rooms.
- A small gold bag marks rooms where you last saw takeable items. Revisiting a room updates the marker. Items moved while you were away appear at their new locations once you find them there.

The graph is discovered as you play and is saved with each chapter.

## Commands and conversations

Open **Enter command** from **Room actions** or **Start → Tools**. Highlight a letter to preview words beginning with it. Once you type a letter, the list follows what you type until you enter a space or choose a word. For example, type **op** and choose **open** to complete it.

- **Type** with the D-pad and **A**. Choose **Space** between typed words. Open **123 / Symbols** for digits and punctuation, then return with **B** or **ABC**.
- **Browse words** by moving **Right** past the keyboard edge. To jump straight to the list from any key, press **Select**. Use **Up / Down** to choose a word and **L / R** to change pages. **Left** or **B** returns to the same key.
- **Add a word** with **A**. The cursor returns to the keyboard. The editor adds spaces between selected words and before a letter typed after a selected word. You can select words until the command contains six words.
- **Edit and send** with **B** or **Delete** to erase a character on the keyboard and **Start** to send from either side. With an empty draft, press **B** on the keyboard to leave.

Choose **Room actions → Speak** for **Say**, **Answer**, **Greet**, **Yes**, and **No**. **Say**, **Answer** and **Greet** open the same keyboard as Enter command, and the game wraps your words for you: **Say** sends `say "…"`, **Answer** sends `answer "…"` and **Greet** sends `hello …`. A spoken line holds up to three words. Speaking never costs **Controller in Hand**.

In Zork II, **Speak → Learned spells** appears after you hear the Wizard speak a spell aloud. Select a learned spell to say it. Use **Say** to try other words.

Use **Give item** from a character's menu to choose an offering from your bag. Some characters also have a **Give orders** menu. Look for specific actions on objects such as **Cross** on the rainbow and **Hail sailor** on the Viking ship. Dials open a number picker. Use up or down to change a number and left or right to move between digits.

## Achievements

Choose **Start → Game → Achievements** to open the current chapter’s list. Use **Up / Down** to move, **A** for details, **L / R** to browse other chapters, and **B** to go back. Some entries appear only after you discover them.

An unlock notice appears briefly during play. Earned achievements save automatically and carry over when you restore or start a new game. Hints and keyboard commands do not affect regular awards. Each chapter also has an optional **Controller in Hand** award for finishing without sending any command from Enter command, whether typed or picked from its word list. Every chapter can be won with Paths and the menus alone. Start a new game to attempt this award if your save predates achievements.

## Saving and restoring

Choose **Start → Game → Save game** before quitting or switching chapters. A brief notice confirms the save while you stay on the same page or menu. Each story has its own in-game save slot. If you start a new game while an earlier save is there, the first save asks before replacing it. Saving also asks once a **This run can't be won** alert has come up, so a lost run doesn't quietly replace a good save. **Continue saved game** restores the story and exploration history when the save matches the cartridge’s format. If a ROM update changes the save format, start a new game or keep using the earlier ROM with that save. On an emulator, keep the cartridge's `.sav` file with the ROM when moving it between devices.

A chapter you win is titled **complete**. One that ends with a last death is titled **ended**, or **Timeline ended** in Zork III. At the end of any chapter, press **A** on the last story page to open the on-screen menu: **Restore saved game**, **Restart chapter** and **Return to trilogy**, in the same order as a run that can't be won. **Restore saved game** is dimmed and skipped when the chapter has no save. Use the D-pad to choose and **A** to confirm.

## Runs that can't be won

Some actions leave a chapter impossible to finish. When a command does that, a **This run can't be won** box appears over the room with the reason, where achievement notices show. If the command killed you, the story's account of your death comes first: read it with **A**, then the box appears. The drawer below offers:

- **Restore saved game**, with how many turns ago you saved. It is dimmed when the chapter has no save.
- **Restart chapter**, to begin the chapter again.
- **Continue anyway**, to keep playing. The same reason won't alert again.

Restart and Restore ask for confirmation with **Cancel** selected. Press **B** to return to the alert. **Continue anyway** takes effect immediately.

The alert covers these cases:

- Zork I: a death costs 10 points while **Forgiving deaths** is off, or a treasure leaves play for good, such as breaking the egg and its canary or throwing the buoy with the emerald inside into the river. Before Hades is cleared, it also covers losing the bell, black book, candles or matchbook; the candles burning down or being vaporized by the torch; and running out of matches to relight the candles in the ceremony. It also covers losing a tool before its job is done: the coal or screwdriver before the diamond is made, the shovel before the scarab is dug up, the pump before the buoy is reached, the wrench before the dam is opened, the rope while anything you need is still below the Dome Room, the boat before the buoy is reached (it burns, even folded up), or the garlic before the jade figurine is taken from the bat. Losing both the sword and the nasty knife while the troll is alive counts too, since nothing else gets past him. So does killing the thief before he has opened the egg, losing every light (the lantern and the matches) before reaching the torch, losing the tube's gunk while the boat is punctured, leaving a tool you need in the Maintenance Room as it floods, and being stranded across the river without a boat that floats, the sceptre or a solid rainbow.
- Zork II: you're stranded in the bank's Small Room, or a treasure the demon needs leaves play. That includes paying the gnome of Zurich or the volcano gnome with one of the demon's treasures. It also covers losing the candy before the lizard has eaten it, or the black sphere before the demon is summoned. Losing the red cake before it dries the pool over the candy counts too, as does eating the green or blue cake before the candy is fetched, other than to shrink for it and grow back. So does pushing the Tiny Room's key out without the place mat under the door, setting off the brick anywhere but the safe (or beside it), and losing the dog collar or the Wizard's wand. So does using up the matches before one has lit the brick's fuse, burning the black string anywhere but in the brick, letting the balloon drift off or crash while treasures are still at the volcano's ledges, and losing the lamp or letting it burn out, unless only the Crypt is left. Leaving the crown behind when the Dusty Room falls in counts, as do burning something with a treasure still inside, losing a crystal sphere before all three are on their stands, and burning the letter opener before it has pushed out the Tiny Room's key. So does ordering the robot to take the red sphere, which brings the cage down on both. So does the Wizard's Fluoresce spell: you glow for good, and the last door shows only in the dark. So does dying with the black sphere or the wand in hand, because both go to the Wizard's sealed case, and being on a volcano ledge with the black sphere when the balloon is gone. So do missing the princess at the gazebo, and spending the demon's one wish on anything that doesn't get you the wand.
- Zork III: the earthquake breaks the aqueduct before the strange key is carried across it, once the grue repellent is used up, or the repellent is lost or used up before you have fetched the key. It also covers losing a piece of the Dungeon Master's costume (the hood, cloak, amulet, ring, key, wooden staff or lore book), such as throwing it into the flaming pit, or breaking the staff. And it covers taking the last working light source into the lake, eating the waybread before the old man has it, being moved in any cell but the fourth, and missing the man at the cliff or losing the chest he wants, since he comes only once. In the Royal Puzzle, it covers any push after which the book can no longer be carried up the ladder. Most pushes do that, so save before you go in. It stays quiet while you have the sword there, because that leaves another way out.

In the bank, Paths lists the wall you came through as **Way back**: **South wall** in the Small Room and **North wall** in the Vault. Once the Small Room's curtain door closes, its row is marked **Pay gnome**. If you offer the gnome something that isn't a treasure, he hands it back instead of throwing it away.
