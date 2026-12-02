# Zork trilogy achievements — planning

## Goal and scope

Plan a set of optional, in-game achievements for each selectable story: Zork I, Zork II, and Zork III. The implemented catalog has **19 achievements per chapter** (57 total). The tables describe the design intent. The cartridge evaluates each rule against the bundled story in `src/achievements.inc`.

Achievements should recognize exploration, puzzle progress, story milestones, and alternate approaches. They should not become a second walkthrough or make players feel they played incorrectly.

## Design rules

- **Unlock from outcomes, not typed phrases.** Prefer stable story state, score changes, discovered clues, or a confirmed story response. A failed attempt or menu probe must not award anything.
- **Keep knowledge gated.** Hide an achievement until its discovery condition is met. In particular, do not reveal a command word in a locked achievement title, description, menu, or notification before the player has read its clue.
- **Do not punish help or recovery.** Hints, keyboard entry, Save, Restore, and alternate routes must not block the chapter's regular achievements.
- **Make optional mastery genuinely optional.** Controller-only play can have a badge, but normal completion must never require it.
- **Persist awards outside a rewindable story snapshot.** Once unlocked, an achievement should stay unlocked after Restore. New Game should begin a fresh chapter attempt without deleting the player's achievement record.
- **Do not require a single route.** Where more than one solution works, award for the resulting milestone. Route-specific awards should be separately labeled as optional discoveries.
- **Avoid turn or score farming.** Repeating an action, reopening a menu, or reloading a save must not create duplicate awards.
- **Use a quiet presentation.** A short, non-modal notice and a small log entry are enough. Never interrupt story text, a fatal event, or a puzzle interaction.
- **Keep the notice brief and dismissible.** Show an unlock notice for about three seconds; do not block controls, and dismiss it sooner if the player advances the story.

## Compact SRAM and save-data plan

The cartridge has 32 KiB of SRAM. The six alternating story-save banks use `3 chapters × 2 banks × 5,120 bytes = 30,720 bytes` (`0x0000–0x77FF`). Audio preferences use the final byte at offset `32,767` (`0x7FFF`). That leaves a 2,047-byte gap (`0x7800–0x7FFE`) that can hold a shared achievement record without taking space from story snapshots or audio settings.

### Global achievement ledger

- Store the **57 unlock states in 8 bytes**, one bit per achievement. Use stable ranges: Zork I bits 0–18, Zork II bits 19–37, and Zork III bits 38–56.
- Compute each chapter's `n / 19` count from its bits when drawing the list. Achievement names, descriptions, and clue-visibility rules stay in ROM; do not duplicate strings or counters in SRAM.
- Use the seven remaining bits in the eighth byte for a compact **most-recent award marker**: six bits for an achievement ID (0 means none; 1–57 identify awards) and one unread bit. This supports the mock's `New` label without an additional per-achievement "seen" bitset. If multiple awards happen before the player opens the matching chapter list, only the latest is marked `New`; every award remains checked.
- Put two alternating 20-byte records in the reserved gap (40 bytes total). Each record contains a 2-byte signature, 1-byte format, 1 reserved byte, 4-byte sequence, 8-byte packed ledger, and 4-byte checksum. Reuse the save code's checksum approach and write the signature last, so a power loss leaves the other copy valid. The rest of the gap remains unused.
- Write the ledger immediately when an achievement is awarded, rather than waiting for the player's manual Save. Restore and New Game never clear earned bits. If neither ledger copy validates, treat it as an empty ledger.

### Controller-only attempt state

The existing VM waiting byte uses bit 0. Bits 1–6 hold six attempt flags, and bit 7 marks snapshots that track them. This adds zero bytes to the chapter banks. Flag 0 records whether the player submitted a command from the keyboard. The other five flags are specific to each chapter, such as whether the bucket has ascended or which years the player reached. Restore and Continue recover these flags from the chosen snapshot. New Game clears them. The earned controller-only award stays in the global ledger.

Existing story saves can still be read. They lack a record of how commands were entered, so Controller in Hand requires a new attempt. Story progress and audio settings keep their existing formats.

### State not stored in the ledger

Do not add a second bitset for clue discovery or partially completed puzzles. Derive whether a hidden achievement is revealed from the story state and the existing persisted clue/progress fields where possible. If an achievement depends on a discovery that is otherwise lost at Continue, add only that specific discovery flag to its chapter snapshot. The persistent ledger records earned awards, not speculative progress.

## Zork I — The Great Underground Empire

| # | Achievement | Candidate unlock condition | Visibility |
| ---: | --- | --- | --- |
| 1 | Down the Trap Door | Enter the cellar for the first time. | Public |
| 2 | A Note from Home | Read the leaflet found outside the house. | Public |
| 3 | Grate Expectations | Open the forest grate. | Public |
| 4 | First Light Below | Enter the cellar with a working light source. | Public |
| 5 | A Place for Treasure | Put the first treasure in the trophy case. | Public |
| 6 | Dam Engineer | Change the dam controls so the reservoir reaches its drained state. | Public |
| 7 | Riverwise | Complete a Frigid River boat crossing and reach a safe landing. | Public |
| 8 | The Rainbow Road | Make the rainbow crossable and reach the other side. | Hidden until the rainbow is encountered |
| 9 | Out of the Maze | Leave the maze alive for the first time. | Public |
| 10 | Canary in a Coal Mine | Wind the clockwork canary and discover the resulting story event. | Hidden until the canary is found |
| 11 | A Toll Paid | Get past the troll and leave its guarded passage alive. | Public |
| 12 | A Shiny Distraction | Make a successful offering to the Thief that changes the encounter. | Hidden until the player meets the Thief |
| 13 | The Thief's Cache | Recover treasure from the Thief's lair. | Hidden until the lair is discovered |
| 14 | Bell, Book, and Candle | Complete the bell, book, and candle sequence that opens the way to the underworld. | Hidden until the relevant clues are read |
| 15 | Back from the Underworld | Return alive from the Hades sequence. | Hidden until the underworld is entered |
| 16 | The Altar's Lesson | Read the altar clue, then use the revealed knowledge to resolve the Cyclops encounter. | Hidden until the clue is read; do not expose the solution word |
| 17 | The Full Collection | Deposit every required treasure in the trophy case. | Hidden until most treasures are found |
| 18 | 350 Points | Reach the story's maximum score and complete the adventure. | Hidden until completion |
| 19 | Controller in Hand | Complete Zork I without submitting a typed command. | Optional mastery; show details only after the run ends |

## Zork II — The Wizard of Frobozz

| # | Achievement | Candidate unlock condition | Visibility |
| ---: | --- | --- | --- |
| 1 | A Wizard Appears | Meet the Wizard and survive the first encounter. | Public |
| 2 | Spell Learner | Hear or otherwise discover the first spell clue. | Hidden until the spell is revealed |
| 3 | Spellbook in Practice | Successfully use a learned spell to change the story state. | Hidden until a spell is learned |
| 4 | Sweet Talk | Give the candies to the lizard and trigger its response. | Hidden until the lizard is encountered |
| 5 | Robot Wrangler | Use the robot to complete its cage-and-button task. | Hidden until the robot puzzle is found |
| 6 | A Matter of Scale | Change size for the pool puzzle and return to a safe, usable state. | Hidden until the size puzzle is encountered |
| 7 | The Right Answer | Give the correct response to the riddle after hearing it. | Hidden until the riddle is presented |
| 8 | Well-Traveled | Use the bucket to make the well journey and return safely. | Hidden until the well is discovered |
| 9 | The Bank Job | Reach the Bank of Zork's secured interior. | Hidden until the bank is discovered |
| 10 | Safe Deposit | Recover a bank treasure and leave the bank alive. | Hidden until the bank is entered |
| 11 | Hot Air | Make the balloon rise using a story-accepted method. | Hidden until the balloon is encountered |
| 12 | A Safe Landing | Land the balloon and leave the basket safely. | Hidden until flight begins |
| 13 | The Dragon Outwitted | Get past the dragon using any solution accepted by the story. | Hidden until the dragon is encountered |
| 14 | A Royal Audience | Reach the princess and complete the story's successful interaction with her. | Hidden until she is found |
| 15 | Friend of the Watchdog | Calm Cerberus with the collar and see the friendly state. | Hidden until Cerberus is encountered |
| 16 | The Secret Door | Reveal and open a secret door. | Hidden until a secret door clue or mechanism is discovered |
| 17 | A Demon’s Bargain | Complete a successful exchange with the demon. | Hidden until the demon appears |
| 18 | The Wizard's Last Test | Reach the successful Zork II ending. | Hidden until completion |
| 19 | Controller in Hand | Complete Zork II without submitting a typed command. | Optional mastery; show details only after the run ends |

## Zork III — The Dungeon Master

| # | Achievement | Candidate unlock condition | Visibility |
| ---: | --- | --- | --- |
| 1 | A Helping Hand | Give the old man the food he needs and see his response. | Hidden until the old man is found |
| 2 | Lake Diver | Enter the lake and surface safely. | Hidden until the lake is discovered |
| 3 | A Can-Do Attitude | Recover the can of grue repellent from beneath the lake. | Hidden until the can and lake are discovered |
| 4 | Time Traveler | Operate the gold machine and arrive in a different time state. | Hidden until the machine is discovered |
| 5 | A Ring Through Time | Recover the ring hidden by the machine's changing state. | Hidden until the ring is discovered |
| 6 | Three Times the View | Visit three distinct time-machine settings. | Hidden until the machine is discovered |
| 7 | Museum Member | Reach and explore the Technology Museum. | Hidden until the museum is discovered |
| 8 | Museum's Message | Read a plaque explaining the museum exhibits or the Crown Jewels. | Hidden until the museum is discovered |
| 9 | A Royal Move | Solve the Royal Puzzle and leave it. | Hidden until the puzzle is discovered |
| 10 | Side-Room Tourist | Discover a side room off the Royal Puzzle route. | Hidden until the puzzle route is found |
| 11 | Through the Looking Glass | Enter and safely exit the mirror-box route. | Hidden until the mirror mechanism is discovered |
| 12 | Short Pole, Long Way | Use the short pole as part of a successful mirror-box solution. | Hidden until the mirror mechanism and pole are discovered |
| 13 | A Narrow Escape | Reach a stable narrow room through the mirror route and return safely. | Hidden until the mirror route is discovered |
| 14 | The Guardians' Secret | Pass the Guardians safely using a story-accepted approach. | Hidden until the Guardians are encountered |
| 15 | The Hidden Way | Reveal and enter a secret passage. | Hidden until its clue or mechanism is discovered |
| 16 | Prison Break | Escape a prison cell through the bronze door or into the corridor. | Hidden until the cell is entered |
| 17 | The Final Door | Open the bronze door and enter the Treasury. | Hidden until the final approach is reached |
| 18 | Ready for the Mantle | Reach the successful Dungeon Master ending. | Hidden until completion |
| 19 | Controller in Hand | Complete Zork III without submitting a typed command. | Optional mastery; show details only after the run ends |

## Cross-chapter behavior and follow-up

The controller-only candidate appears in every chapter. Its attempt flag is saved with that chapter and restored with the checkpoint; its earned achievement bit remains permanent. A New Game resets the attempt flag without deleting any awards.

The notice is silent. The list groups unrevealed awards into one **Undiscovered** row and shows the matching chapter’s latest unread award as **New**. When browsing another chapter, the list shows its earned and public awards. Discovery gates for unearned entries use the active chapter’s loaded story state.

Route coverage should exercise each milestone, including alternate solutions and failed attempts. The critical save checks are recovery from either ledger copy, retaining awards after Restore or New Game, and restoring controller-only eligibility from the selected checkpoint.

The route fixtures and chapter audits are useful references for validating triggers: [Zork I repeat audit](../../audits/zork-i-re-audit.md), [Zork II repeat audit](../../audits/zork-ii-re-audit.md), [Zork II completion audit](../../audits/zork-ii-completion-audit.md), and [Zork III repeat audit](../../audits/zork-iii-re-audit.md).

## UI mockups

The first visual pass covers the proposed **Pause → Tools → Achievements** entry, a gameplay unlock toast, achievement lists for all three chapters, and the detail view for a clue-gated award. Opening Achievements from a chapter should default to that chapter's list; L/R then switches between chapter lists. Chapter names use title case. The list footer shows only Up/Down for moving through achievements; L/R changes chapters. Room artwork is intentionally omitted so this prototype focuses on interface placement and uses no repository screenshots.

Regenerate the mockups outside the repository with:

```sh
python3 tools/ui_mockup.py achievements --out /tmp/zork-achievement-mocks
```

The reusable drawing primitives and usage notes are in [`tools/README.md`](../../../tools/README.md).
