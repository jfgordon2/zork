# Zork Trilogy for Game Boy Advance

<p align="center">
  <a href="docs/images/zork-trilogy-gba-cover.png">
    <img src="docs/images/zork-trilogy-gba-cover.png" width="360" alt="Zork Trilogy fan cover for Game Boy Advance featuring the white house, a brass lantern, and the underground aqueduct">
  </a>
  <br>
  <a href="docs/images/zork-trilogy-marquee.png?raw=true">Emulator marquee (transparent PNG)</a> ·
  <a href="docs/images/zork-trilogy-gameplay.png?raw=true">Screenshot (PNG)</a> ·
  <a href="docs/images/zork-trilogy-gameplay.mp4?raw=true">Gameplay preview (MP4)</a>
</p>

Play Infocom’s complete Zork I, II, and III on one GBA cartridge. The original story programs drive the puzzles, movement, and scoring, while the GBA interface adds illustrated rooms, selectable commands, and an exploration map.

**[Download Zork Trilogy](https://github.com/jfgordon2/zork/releases/latest/download/zork-trilogy.gba)** · [mGBA screenshot gallery](https://jfgordon2.github.io/zork/)

![The Dam, Gazebo, Lake Shore, and Royal Puzzle as displayed in mGBA](docs/images/visual-update.png)

[See the chapter selection, Game tab, and Adjust difficulty menu in mGBA.](docs/images/menu-preview.png)

Open the ROM in mGBA or load it on a GBA flash cartridge. Choose a chapter, then select **New game** or **Continue saved game**. **New game** first shows **How to play**: the chapter's goal, as the boxed game's manual described it, the controls, and the story's credits. Use **Left / Right** or **A** to turn its pages, and press **A** on the last page to begin. Choose **How to play** to read it any time. Use **Start → Game → Save game** before quitting or switching chapters. Each chapter has its own save slot.

## Controls

| Button | In a room | In a menu |
| --- | --- | --- |
| Up | Open **Paths**. | Move up. |
| Down | | Move down. |
| Left / Right | Read the previous or next page of the current response. | Move through grids and pickers. |
| L / R | Cycle through nearby objects and **Room actions**. | Switch pause tabs or page through long lists. |
| A | Open actions for the selected object or room. | Confirm. |
| B | Clear object focus, then toggle between the room description and the latest reply. | Go back. |
| Select | Open your bag. | |
| Start | Open the pause menu. | Resume from pause. |

- **Explore.** Open **Paths**, choose a direction, and press **A**. Press **Select** in Paths to open the map. **Way back** marks the known return route. **Conditional** marks exits that aren't open yet or depend on the story. **No way** marks a few exits that never open but are worth a look.
- **Act.** Use **L / R** to focus an object and **A** to see what you can do with it. Open **Enter command** from **Room actions** or **Start → Tools**. Press **A** to type the highlighted letter. Move **Right** past the keyboard edge or press **Select** from any letter to browse words. Use **L / R** to page, **A** to add a word, and **Start** to send.
- **Pause.** Use **L / R** to switch between **Game**, **Story**, and **Tools**. **Tools** has the controls reference, control tips toggle, command editor, and independent music and sound-effect levels. Press **Start** on any pause screen to return to the game.
- **Get help.** Open **Start → Story → Objectives** to review your goals or **Start → Story → Hints** for contextual clues and the complete InvisiClues guides. Press **A** to reveal clues one at a time. **Start → Story → Map** shows known connections and a pannable discovered-world view, and **Start → Story → Story so far** opens the transcript.

See the [player guide](docs/player-guide.md) for exit indicators, word selection, saves, and puzzle-specific controls.

## Build and test

Build the trilogy ROM into the checkout with the devkitPro devkitARM container.

```sh
docker build -t zork-gba-builder .
docker run --rm --user "$(id -u):$(id -g)" -v "$PWD:/workspace" zork-gba-builder
docker run --rm --user "$(id -u):$(id -g)" -v "$PWD:/workspace" zork-gba-builder -B test
```

For Podman, use:

```sh
podman build -t zork-gba-builder .
podman run --rm --userns=keep-id --user "$(id -u):$(id -g)" -v "$PWD:/workspace" zork-gba-builder
podman run --rm --userns=keep-id --user "$(id -u):$(id -g)" -v "$PWD:/workspace" zork-gba-builder -B test
```

The bind mount shares `build/` with the host, so `-B` forces test executables to rebuild for the container instead of reusing binaries from another operating system. `--userns=keep-id` keeps Podman’s container user aligned with the mounted checkout. If you switch back to host tests, use `make -B test` there to rebuild the test executables for your system.

For a local build, install GNU Make, devkitARM, Python 3, and Pillow, then run `make all`. Set `CROSS` and `PYTHON` if your toolchain prefix or Python executable differs from the Makefile defaults.

Run `make test` with a host C compiler. It covers story loading, parser behavior, saves, and controller-only routes through all three chapters, including alternate routes, recovery scenarios, and hints at puzzle milestones. Use `make test-buttons` for the controller replays on their own.

`make test` also compares a golden trace of the six controller routes, `tests/golden/route-trace.tsv`: a checksum of every screen, story reply, transcript, music track, and save image along the way. A change that alters what the player sees or what a save holds fails `make test-golden`. When the change is intended, run `make golden-update` and commit the new trace with it.

The primary-action menus are compiled from `data/action-profiles.tsv`. `make test-action-profiles` checks it against the stories, and `make regen-action-profiles` rewrites it after a change to which actions a room accepts.

`make test-typed-only` looks for story answers that only **Enter command** can reach. It tries well over four million commands from about 1,100 saved and replayed states, then compares what no menu gets with the reviewed list in `tests/golden/typed-only.tsv`. When it fails, give the new answer a menu action. If it isn't worth one, run `make typed-only-update` and commit the list.

Every pull request runs the same tests and ROM checks, and compares the ROM's memory use with its base branch (`make rom-budget`). Every push to `main` runs the tests, builds the trilogy ROM, and publishes a release with its SHA-256 checksum. [GitHub Releases](https://github.com/jfgordon2/zork/releases)

## Project documentation

- [Visual audits, QA reports, and art history](docs/README.md)
- [Scene artwork and prompts](assets/README.md)
- [Story releases and license information](stories/README.md)
- [InvisiClues sources and credits](stories/hints/README.md)
- [Music and sound effect credits](assets/audio/README.md)
