# Native desktop skirmish

The broader product target and verification limits are recorded in [EXPERIENCE.md](EXPERIENCE.md). This skirmish is an engine milestone; the first original-art launcher/main-menu flow is implemented; the desktop now uses the original bottom HUD artwork with a persistent command grid and minimap. Fidelity work remains.

This branch wraps Galactic Genie's existing C++ simulation and software renderer in an SDL desktop frontend. It runs natively on Apple Silicon using your legally installed Clone Campaigns assets. The earlier static recompilation is a separate reference project.

## Match resolution

In pregame Options, click Resolution to cycle through 960 × 544 (default), 800 × 600, 1024 × 768 and 1280 × 1024. Confirm with OK or discard with Cancel. During play, open **F10 → Options** and select a resolution directly. The speed buttons set Slow (1×), Normal (1.5×) or Fast (2×). Confirm with OK to change simulation time while keeping camera and dialogue timing independent. The speed is saved with the match. New matches start on Normal. Older builds cannot load recordings that include speed changes. The battlefield, HUD and in-game dialogs use the chosen size. The launcher and pregame menus keep their own dimensions.

The original sizes require a version 5 preferences file. Returning to 960 × 544 and saving Options writes the previous settings format. Older builds cannot replay saves containing frames at the new sizes.

## Play on this Mac

Run `Play.command` in this checkout, or supply another asset location:

```sh
SWGB_GAME_DIR=/path/to/Game ./script/build_and_run.sh
```

`Play.command` uses a local copy of the skirmish assets (Data, music, terrain audio and language DLLs) in `~/Library/Application Support/Galactic Genie/Game-CloneCampaigns`. This profile uses the original Clone Campaigns data verified against the Windows reference. The previous `Game` profile is preserved and can still be selected with `SWGB_GAME_DIR`. The checkout, builds and runtime assets are all outside Documents. Keep custom asset paths outside protected folders if you want to avoid macOS folder-access prompts.

Choose **Start Game → Single Player → Standard Game**. The map selector currently offers:

- **Custom**: the 64×64 test layout, any of the eight Clone Campaigns civilizations, five workers/four troopers and 1200 of each resource per side.
- **Arid** (**Désert** in French) uses packaged RMS resource 54201, Tiny 120, seed 1 and the two selected civilizations. Each side starts with one Command Center, three workers and one scout. Restart regenerates the same seed. Conquest loads the installed `RandomGame.per` personality.

For Arid with Conquest, select one of five computer difficulty levels from Easiest to Hardest. The default is Moderate. Restart and saved games retain your selection. Custom and short matches use their existing fixed settings.

On Arid, choose **Resources** before starting. The table shows starting amounts before civilization bonuses and penalties.

| Setting | Food | Carbon | Ore | Nova |
| --- | ---: | ---: | ---: | ---: |
| Standard | 200 | 200 | 250 | 100 |
| Low | 200 | 200 | 250 | 100 |
| Medium | 500 | 500 | 450 | 300 |
| High | 1,000 | 1,000 | 850 | 700 |

**Initial Tech Level** offers Standard, Tech Levels 1–4 and Post-Level 4. Standard and Level 1 both start at Level 1. Later starts use each civilization's available research. Post-Level 4 grants additional upgrades while the HUD still shows Level 4.

Restart and native saves retain both choices. Use this build or later to load saves with a starting level other than Level 1. Reset restores the default map, resources and tech level. Custom keeps its fixed stocks and Level 1 start.

Highlight a map, visibility setting or victory condition to preview it in the help panel. Escape closes the list and keeps the previous choice. The setup preview and opening banner use the installed Conquest description. The shorter Command Center mode combines the installed attack, defend and ownership labels.

**Reveal Map** offers Standard and Explored; enemy activity remains hidden outside sight in either mode. Population defaults to75 and is selectable from25 to200; housing is still required. Choose Conquest to eliminate units/buildings or Command Center for the shorter objective. The computer spends resources and uses normal movement/combat, without recurring free grants. Arid Conquest uses the original personality with the recovered native AI controllers. Custom maps and the Arid Command Center objective retain the native fallback opponent. Completed native matches do not establish complete Windows AI or simulation equivalence.

Shift-click adds your mobile units to the current selection; Shift-drag adds units inside a box. Ordinary click/drag still replaces the selection. This also works while paused, without issuing orders. Select workers and right-click resources to gather. Select a building to see training/research actions in the bottom-left grid. Select workers and press B to construct buildings. Recruit an army, then right-click enemy units/buildings to attack. Use the bottom-right minimap to move the camera (left click) or issue orders (right click). The result appears as an instruction banner; Enter returns to the main menu.

| Control | Action |
| --- | --- |
| Left click / drag | Select / box select |
| Right click | Contextual command; cancel building placement |
| B or Tab | Worker building submenu |
| V / N | Open the military or defense page from the worker’s main command grid |
| Delete | Delete the last selected unit from the main command grid, including a single worker without a visible Delete button |
| A / S / D with a Command Center selected | Train a worker, medic or Probot when available |
| B / W with a Command Center selected | Toggle the alarm or return sheltered workers to work |
| Q / E in the worker building submenu | Select the assigned building when shown during play. Otherwise browse previous / next category |
| Arrow in worker build grid | Cycle Economy / Military / Defense |
| Arrows / wheel | Pan / zoom |
| Minimap left / right click | Move camera / issue order |
| Ctrl+0–9 / 0–9 | Store / recall an owned-unit or building group |
| Period / Comma | Find the next idle civilian or military unit and center the map. The flashing worker button below the minimap also cycles civilians. Garrisoned units select their host. |
| Space | Center the map on the primary selected object, including while paused |
| S / G / R | Stop, garrison or repair |
| T / C / L | Attack ground, convert or unload a transport |
| U / P / I | Deploy, pack or set the gather point |
| F2 | Open the technology tree |
| Alt+T / Alt+D | Open chat / activate the diplomacy or tribute button. Use Option on a Mac. |
| F3 | Pause/resume; while paused, camera/minimap and selection work but orders and queue changes are blocked. Losing window focus pauses automatically |
| F8 | Mute/unmute effects and music (some Mac keyboards require Fn) |
| + beside the minimap | Show or hide advanced map controls |
| H | Select and center the next completed Command Center. |
| Ctrl-A, Ctrl-B, Ctrl-C, Ctrl-F, Ctrl-D, Ctrl-H | Find an Airbase, Animal Nursery, Carbon Processing Center, Food Processing Center, Fortress or Heavy Weapons Factory, respectively. |
| F11 | Show or hide elapsed simulation time, speed and difficulty. |
| F4 or the bar chart in the advanced minimap | Toggle statistics. Combat groups units by class. Economic groups workers by task and lists Spaceport prices. Normal shows personal and team scores. Asset valuation and the refresh cadence can still differ from Windows. Collapsing the controls keeps the view. |
| Alt-F with advanced controls visible | Mark the battlefield or minimap locally for 13.6 seconds. Escape cancels. No network or AI notification yet. |
| Keypad minus / plus | Step down or up through the three game speeds. Saves retain the selected speed. |
| Alt-O | Open the objectives panel. |
| F12 | Use the current campaign or skirmish save slot, with the same overwrite confirmation as F10 → Save. Returns to the pause menu. |
| Alt-G | Toggle friend or foe colors for the current session. Save through Options to keep the change. |
| Alt-N, Alt-C, Alt-R, Alt-M with advanced map controls visible | Normal, combat, economic and terrain display |
| F1 or the question mark above the minimap | Toggle extended help on supported HUD commands and statistics |
| F10 | Game menu with Save, Load, Options, Quit, Restart, About and Cancel |
| Enter after result | Return to main menu |
| Escape | Close action menu, otherwise open game menu |
| Cmd-Q / close window | Quit |

Original WAV effects play through the existing decoder and a mixer with 256 effect voices and a separate speech channel. The desktop queues up to 255 DAT unit sound requests per presented frame. Repeated requests count toward that limit, including animation cues that only update the pan of an active buffer. The voice pool spans frames. Interface sounds and narration bypass this queue. `MUSIC/Track02.ogg` streams on a background thread into a bounded buffer and loops. If the soundtrack is missing or cannot be opened, normal play continues with effects and speech. The desktop smoke test still requires a working soundtrack. No system volume setting changes. Outputs/logs live in `~/.local/share/swgb/galactic-genie-build`; the original assets are read-only. Set `SWGB_DESKTOP_BUILD` to another absolute output directory if needed.

Hold **Alt** (Option on Mac) while right-clicking a friendly building to garrison eligible units. In **F10 → Options**, enable **One-Click Garrison** to use a plain right-click instead. The setting is off by default. Enabling it writes a version 7 profile. Older builds cannot replay saves that include the modified click.

In **F10 → Options**, enable **Friend or Enemy Colors** to show your units in blue, allies in yellow, neutral players in gray and enemies in red. The display follows your diplomacy and leaves scenario assignments intact. This option writes a version 8 profile when enabled. Turn it off before returning to an older build.

Open **F10 → Options → Hotkeys** to change the 145 supported bindings for unit commands, construction, production, game panels, selection and scrolling. Select a group and command, click Change, then press the key. Delete or Backspace clears a binding. For Delete Unit, use Delete to assign it and Backspace to clear it. For Previous View, use Backspace to assign it and Delete to clear it. Reset restores one default. Reset All asks for Enter to confirm or Escape to cancel. Choose Back to Options and OK to save. Game Commands includes Display Game Time (F11), Display Statistics (F4) and Flare (Alt-F). Custom bindings use profile versions 11–32. Rebinding the game clock requires version 18 and building selection requires version 19 or 20. Version 23 stores Objectives and Save Game shortcuts. Version 22 stores pause and speed shortcuts. Version 21 stores custom minimap and friend or foe color shortcuts. Version 20 adds Ctrl+J/M/P/N/O/R/Y/S/T/W for the Temple, Mech Factory, Power Core, Nova and Ore processors, Research Center, Shipyard, Spaceport, Troop Center and War Center respectively. Mouse side buttons 1 and 2 select the Command Center and next idle worker. You can reassign these two alternate rows to a side button or keyboard shortcut. Earlier custom bindings take priority over new defaults. Match replays use the recorded actions regardless of later key changes.

Command shortcuts use the visible HUD buttons. Shipyards, Airbases, Troop Centers, Mech Factories and Heavy Weapons Factories have independent training keys. For example, A trains a fighter at an Airbase and a trooper at a Troop Center when available. While paused you can browse building categories. Production, orders and unit deletion require active play.

With a worker selected, press B for economic buildings, V for military or N for defense. On the active page, Q selects a Prefab Shelter, Troop Center or Sentry Post respectively when available. On the economic page, B advances to the military page. With a utility trawler selected, G selects AquaHarvester placement when available. Choose a site with the mouse. While paused, Q and E browse categories without placing buildings.

Use letters (M requires Ctrl or Alt, and Q and E are reserved for construction and production), Space, comma, period, keypad minus or plus, or F1–F12 (except F8 and F10). F3 and the two keypad keys require no modifiers. Ctrl, Alt and Shift combinations work for discrete actions. Scrolling accepts unmodified keys or arrows and reserves the base key across modifiers. Assigning a conflicting shortcut clears its old binding. Unit commands and Command Center commands can share keys because they use different selections. Tab still opens the worker building menu. Additional command groups and mouse bindings remain open.

The in-game **Cancel** button discards the preview and returns directly to the battlefield. Escape returns to the pause menu.

In **F10 → Options**, Graphics Detail controls terrain rendering. High blends weighted samples on slopes. Normal uses the first sample with dynamic lighting. Low uses the installed `LoQMaps.dat` single-sample slope maps with fixed lighting. Without those maps, Low falls back to Normal slope sampling. Older builds cannot read profiles saved with a non-default detail level.

Clear **Two-Button Mouse Interface** in **F10 → Options** to select a unit and then use the same mouse button to give an order. Click open ground to move, or click a target with an action cursor. Shift-click still edits the selection. This mode writes a version 9 profile. Older builds cannot replay saves containing one-button clicks.

## Achievements keyboard controls

Tab, Shift+Tab, Up and Down switch between Main Menu and Play Again. Enter activates the focused button. Hovering over scores or report tabs updates the help text independently. Click a report tab to open it, or use Ctrl+Tab and Ctrl+Shift+Tab to cycle through the available pages.

## Local chat and voice lines

Open Chat on the right side of the match HUD. Return and keypad Enter share the same chat shortcut. In the tribute dialog, either Enter key confirms payment while playing, and Escape discards it. Select a line from the list or type a number from 1 to 62 and press Enter to play its installed recording. The Commands tab filters the list to 13 numbered recordings. Switching tabs preserves your draft. Recipient choices are stored in local history. They do not issue AI orders or send network messages. Browse either tab with the wheel, arrow keys or scrollbar. Drag the thumb to jump through the list or click the track to move three rows. Inside Chat, Page Up and Page Down review up to 64 messages without changing your draft or replaying voices. Sending a message or reopening Chat returns to the latest messages. Ordinary text stays in the match’s local history. Escape closes the panel.

In **F10 → Options**, clear **Allow Audio Taunts** to silence local chat recordings while keeping their text. The setting leaves mission dialogue, music and battle sounds unchanged. Disabling taunts writes a version 6 profile. Re-enable them before switching to an older desktop build.

The panel suspends the single-player simulation. Messages do not reach AI players or other computers. The left switches select recipients for local history. In skirmishes the speaker on the right hides or restores incoming messages from that player. It leaves sound settings and mission dialogue alone. Chat history and these switches reset with a new or restored match.

## Campaigns

From **Single Player**, open either campaign collection and select a mission. A victory unlocks the following mission in that campaign. After the ending, press Enter to select the next available mission. Escape in the difficulty dialog restores your previous choice. Campaign progress is stored in your preferences. Use **F10 → Save** to save during a mission. See [Local campaign and skirmish saves](#local-campaign-and-skirmish-saves) for the limits.

Use **Page Up**, **Page Down**, **Home**, **End** or the mouse wheel to read long objectives. The initial briefing stays available while you browse the other tabs. Reopen Objectives during play to see current tasks and completed items.

### Campaign checks

Use a local game directory containing the campaign archives, media, interface resources and language files. From the repository root, run

```sh
build="$HOME/.local/share/swgb/campaign-check"
cmake -S . -B "$build" -DSWGB_BUILD_DESKTOP=ON -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" --target swgb-campaign-menu-test -j2
"$build/swgb-campaign-menu-test" "$SWGB_GAME_DIR"
"$build/swgb-campaign-menu-test" "$SWGB_GAME_DIR" --startup
```

Set `SWGB_GAME_DIR` to the Game directory before running these commands. The first run tests menus, briefings and unlocks with a temporary in-memory profile. The longer run also initializes each mission at three difficulties in the same game session, advances one update and renders a frame. Each successful case prints `START` with its filename and difficulty. Both runs use synthetic victory events to reach later missions. Full playthroughs and Windows comparisons require separate evidence.

## Build and checks

The macOS fallback requires Apple Command Line Tools, Python 3, pkg-config, SDL2 and libvorbis (installed through Homebrew on this Mac). `--build` only builds; `--smoke` runs with dummy video/audio, verifies 60 rendered frames, mixed WAV effects and streamed music including an EOF loop, then writes `desktop-smoke.png`.

```sh
SWGB_GAME_DIR=/path/to/Game ./script/build_and_run.sh --smoke
SWGB_GAME_DIR=/path/to/Game python3 script/test_skirmish.py
```

The second command builds with AddressSanitizer and UndefinedBehaviorSanitizer. It checks that the AI defeats an idle player through real combat within 15 simulated minutes, and tests match freeze, result handling, restart, resignation and isolation from the sandbox. A second match scripts the player: place housing through the action menu, gather, pay for recruits, defend with garrisoned troops, then attack the active AI and win. It uses no resource grants, unit spawning or direct damage; `player-match-result.png` records the result. Separate victory/draw edge-case fixtures use explicit objective damage.

The full sanitizer suite includes extensive RMS controls and may take several minutes. The built `skirmish-test` also accepts `/path/to/Game/Data --civilizations` for eight complete Command Center matches, `--conquest` for eight complete Conquest matches, and `--player-conquest` for the scripted player's Conquest path. `--original-ai` runs four Arid Conquest seeds through normal startup with the installed original personality and normal starting resources. These longer checks run separately from the default suite. Run them from the external build directory so their captures stay outside the checkout.

To reproduce one idle-opponent skirmish, record the AI scheduler’s host-clock reads and replay them using the same map seed, assets and build. Run these commands from the build directory. A completed recording atomically replaces the named trace file. If the process is killed, the previous recording stays intact and a sibling `.pending-*` directory may remain.

```sh
./skirmish-test "$SWGB_GAME_DIR/Data" --ai-record-clock 2 seed2.clock > seed2-record.log
./skirmish-test "$SWGB_GAME_DIR/Data" --ai-replay-clock 2 seed2.clock > seed2-replay.log
diff -u seed2-record.log seed2-replay.log
```

Preserve the exit status from each run. A match that reaches the simulation limit can reproduce the same failure on replay. The transcript includes economy samples and the final outcome. The replay also checks that the seed matches and that it consumed the complete trace.

To compare scheduler budgets independently of host load, use `--ai-sample-clock SEED READS_PER_MS SECONDS`. The virtual clock starts at zero before initialization and advances one millisecond every 1–4096 reads. Sample for 1–12000 simulated seconds. Output includes cumulative clock reads and economy totals each minute and at the final frame. A successful command means sampling completed. A result of -1 indicates an unfinished match.

```sh
for rate in 32 64; do
    for seed in 1 2 3 4; do
        ./skirmish-test "$SWGB_GAME_DIR/Data" --ai-sample-clock "$seed" "$rate" 1200 > "sample-$seed-$rate.log" || exit 1
    done
done
```

Use `--clock-phase N` to vary where the first millisecond ends without changing the read rate. At 32 reads/ms, phase 31 gives one read at time zero and 32 reads per millisecond thereafter. Sweep phases 0 through 31 with the same seeds and intervals to check whether a placement depends on the first clock boundary. The default phase is zero. Nonzero phases appear as `clock_phase=N` in the sample header. The read counter includes only calls made by the simulation.

Use `--session-seed N` to supply a separately recorded session seed (0–4294967294). Without it, the sampler uses the map seed for both inputs. The comparison tool checks both identities, including when reading older logs.

By default, the sampler advances at 30 simulation updates per second. Add `--local-clock` to exercise the desktop scheduler with a deterministic 50 ms host interval. It admits the initial zero-time update, then advances the simulation by 75 ms per update at normal speed. The sample header records `step_ms=75`. Minute checkpoints occur every 800 updates. The final update reaches or just exceeds the requested duration unless the match ends earlier. This mode controls simulation timing independently of the AI read budget. Use the same mode for both files when comparing object samples.

To replay recorded timing, replace the duration with `--host-steps FILE`, as in `--ai-sample-clock 5722 32 --host-steps steps.txt --session-seed 1895`. Supply whitespace-separated integer host intervals of 50–100 ms after admission and clamping. Omit the initial zero update, which the sampler supplies. At normal speed, `51 100 50` advances the simulation by 76, 150 and 75 ms. The limit is 12,000 simulated seconds. The sampler reports the first update reaching each minute and stops at the last interval or match end. The header includes the full schedule in `host_steps` and rounds the requested duration up to whole seconds. Object comparisons require identical schedules. Farm activity uses the actual simulated duration of each update.

Append `--gather-orders` to a sample command to log AI gather events. Each line gives the simulation frame, worker and target object IDs, target unit type, and task reference count observed at that point. A queued command can be accepted or rejected on a later frame. Acceptance alone does not establish that the worker reached the target or delivered resources. To check for observer effects, compare the ordinary sample against the same run with lines beginning with `gather ` removed.

Add `--build-trace` to an `--ai-sample-clock` run to follow construction decisions on stderr. For example, this records the first two farm searches alongside world checkpoints while leaving the farm sample on stdout unchanged.

```sh
./skirmish-test "$SWGB_GAME_DIR/Data" --ai-sample-clock 5722 32 135 --local-clock --session-seed 1895 --farm-trace --world-trace --build-trace > farms.log 2> decisions.log
```

Group `build` rows by player, sequence and prototype. A `visit` can end in `pause`, `no-site`, `no-builder` or `queued`. An `execute` row records the attempt to start construction. The queued and executed rows give the worker and original map coordinates. For a paused search, stages 0 through 5 mean resources, terrain, owned buildings, known buildings, walls and the final scan. Stage -1 means no saved grid. Compare `next_x` on pause and the next visit for the terrain or scan column. A value of -1 means no saved column.

The `prepare` and `tie` rows show the RNG state immediately after each placement draw. The draw is `(rng >> 16) & 32767`. On a `tie` row, `x` and `y` identify the candidate center in original map coordinates. The worker is still zero. An odd tie draw admits that candidate for validation. A later tie or a rejected site can still change the result. The AI callback restores its saved RNG state, so equal world checkpoints alone cannot establish equal placement decisions. The cumulative `reads` count includes no extra clock calls for tracing.

Append `--farm-trace` to record changes in each worker’s farm target and preparation phase after every simulation frame. The `depot` field identifies a drop-off target while the worker still holds a farm assignment. Exclude rows with an active depot from time spent working on the field. Older traces lack this distinction. A row with `target=0 phase=-1 depot=0` closes a previous assignment. When a farm disappears, the trace closes its assignment on that update even if the worker still references it until its next turn. A switch between farms reports the new target directly. Phase 7 is the field work stage, 243 is the occupied wait and 242 is the return to center. Count active work separately from workers approaching or waiting. These are native state numbers. The snapshot comparator ignores `farm ` rows.

Run `python3 script/farm_assignments.py sample.log` on plain or gzip-compressed farm traces to count assignments and conflicts. A conflict starts when two or more workers target the same field at the end of a frame. A handoff within one update counts as a single active worker. Two overlapping fields for three frames contribute six farm-frames. A header with `farm_trace=1` confirms recording even when no assignments occurred. Older samples with no transitions are inconclusive.

Use `--coverage` for assigned worker-seconds and distinct targeted field-seconds per checkpoint. Use `--activity` for worker-seconds in phase 7 without a depot and worker-seconds with an active drop-off target. Drop-off takes precedence when phase 7 persists during delivery. Approaching and waiting can account for the rest of the assignment time. Activity requires traces with depot information.

Append `--object-samples` to capture active objects with nonzero spawn IDs sorted by spawn ID at each minute and at the final sample. Combine it with `--gather-orders` in either order. The extra rows contain owner, unit type, physical coordinates, health, shields, cargo, remaining supply, targets and task references. Floating-point values use hexadecimal notation to preserve precision.

Compare two logs for the same seeds and duration with `python3 script/compare_object_samples.py left.log right.log.gz`. Plain text and gzip are supported. Exit 0 means the sampled object rows match, 1 reports the earliest observed difference and 2 indicates invalid input. The comparison ignores gather events and economy totals. It can miss changes between samples and does not compare the entire simulation state.

This experiment measures sensitivity to scheduler cost. Equal poll rates can still produce different virtual times if two implementations perform different numbers of reads.

To run both sides with the installed AI, use `--ai-duel <map-seed>` on the
skirmish test executable. For example, `--ai-duel 4` runs Tiny Arid at
Moderate difficulty with 75 population. Each duel ends on Conquest victory
or fails the check after 36,000 simulated seconds.

To compare an exported Windows scenario, use
`--scenario-duel <scenario.sc1> <session-seed> [clock.csv]`. This mode
expects a human observer in slot 1 and computers in slots 2 and 3. The
optional CSV supplies successive Windows world-clock readings and step
lengths in milliseconds for normal-speed playback. Without it, the replay
advances at 30 simulation updates per second. The printed result is from
the observer's perspective. Supply the game's Data directory before either
option.

Run `python3 script/test_algorithms.py` for asset-independent RMS and military-group checks with strict warnings and sanitizers. It writes binaries outside the checkout using the same build-directory override. These tests validate recovered algorithms; they do not imply the complete original map generator or AI is active in the playable app. CMake users can enable `-DSWGB_BUILD_ALGORITHM_TESTS=ON`, build the algorithm test targets and run `ctest --test-dir <build-dir>`.

With CMake, configure `-DSWGB_BUILD_DESKTOP=ON -DSWGB_BUILD_SKIRMISH_TEST=ON` and build `swgb-desktop`, `swgb-skirmish-test` and `swgbtool`. Run `swgb-skirmish-test /path/to/Game/Data` and `swgbtool test-combat /path/to/Game/Data`. Desktop options are off by default; Vita and headless tool entry points remain available.

Run `swgb-skirmish-test /path/to/Game/Data --mobile-roster` to check movement, Stop, reissue, attack cancellation and lethal damage across the eight civilizations. Each mobile creatable gets an isolated test lane, including scenario units and worker variants. This native regression also checks livestock decay. Special orders and Windows timing require separate comparisons.

Run `swgb-skirmish-test /path/to/Game/Data --stationary-roster` to exercise buildings and immobile creatables with positive hit points. The native test checks lethal damage in isolation and exercises rally points, worker boarding, emergency evacuation and attack replacement where applicable. It includes scenario props and excludes already-dead farm remains.

Run `swgb-skirmish-test /path/to/Game/Data --support-roster` to check medic and worker eligibility for every mobile creatable across all eight civilizations. The test stops and resumes treatment, checks health recovery, then verifies that losing either participant releases the order. The same command checks master conversion orders against every mobile target before advanced research, including refusals, interruption, ownership change and Force consumption. These are native tests on open terrain.

Run `swgb-skirmish-test /path/to/Game/Data --transport-roster` to check air and sea transport orders for every mobile creatable. Each accepted passenger faces carrier destruction during the approach in one scenario. In another, it stops, boards, disembarks and boards again before losing the carrier. The test compares admission to the installed task table and uses a straight shoreline. Windows timing and irregular shorelines need separate checks.

## Limits

This is a testable native skirmish, not a finished Clone Campaigns replacement. Original assets supply menus, terrain, units, HUD and audio; font metrics, every interaction and all unit behavior are not certified1:1. The renderer remains CPU-based at 960×544, without Metal or replacement graphics. Reusing the frame visibility snapshot reduced the measured world/HUD render stage from 31.1 ms to 5.3 ms (median of three trial means); six before/after captures are byte-identical. This headless CPU benchmark excludes SDL presentation and platform text rendering, so it is not a display frame-rate measurement. Native campaigns support mission unlocks and local saves. Save compatibility across builds, Expanding Fronts and Windows multiplayer remain open. Long matches and all map/civilization combinations need broader validation.

Current verification (18 November2026): unchanged custom-map AI-versus-idle tests win at879.3 simulated seconds on both Standard and Explored settings. The complete simulation/RMS suite and 41 asset-independent algorithm cases pass under ASan/UBSan; its scripted player wins at746.3 seconds. Separate custom-map Conquest matches finish for all eight civilizations. A full Arid seed 1 match with the original personality also completes under ASan/UBSan. The latest masked-terrain renderer check and desktop navigation/audio smoke pass. These are native regression results, not full seed-matched Windows games. Sound was previously confirmed audible by the user. See [docs/RMS_PARITY.md](docs/RMS_PARITY.md) for original-executable evidence and remaining adapter boundaries.

For the Custom test map, a tested opening is to build a habitation to raise the population cap, send workers to food/carbon, recruit continuously from the Troop Center, and garrison troopers in the Command Center while defending. Once around twelve troops have assembled, eject them and attack together, bringing reinforcements. Select troops, click the GARRISON button, then click the Command Center. To eject a unit, select the Command Center and click its garrison portrait; these controls were also verified in the native window.

The restart test also guards against stale mobile-collision cells from a previous match. AI construction reacquires its worker after adding a foundation, avoiding invalid pointers if the object vector grows. The paused desktop redraws at a reduced rate.

## Original-art menu flow (2026-11-06)

The app now starts at the disk-style launcher. Start Game opens the Clone Campaigns main menu, Single Player opens its campaign/standard/saved-game panel; Standard Game opens the fixed-skirmish setup, and Start Game begins the match. Help documents the controls; Options adjusts music and effects independently, with a separate mute toggle. Tab/Up/Down navigate enabled buttons, Enter/Space activate, and Escape goes back. Basic Training opens the tutorial selector at the next unlocked lesson. It requires the installed XCAM8 campaign. Databank, multiplayer, map editor and Zone remain unavailable.

In a match, **F10** opens the game menu with Cancel selected. **Escape** closes an open action menu first, otherwise it opens the game menu. Quit Current Game, Load and Restart display Yes and No in the installed game language. Left or Right switches answers. No or Escape returns to the battlefield and preserves an existing F3 pause. Confirming Quit Current Game still counts as a resignation. Restart starts the current match over. **F3** pauses and resumes directly. Enter after a skirmish result returns to the main menu. Campaign victories open the ending before returning to mission selection. F3 pauses and resumes directly. Full result statistics remain unfinished.

### Local campaign and skirmish saves

The desktop app stores campaign unlocks, difficulty and options in `settings.txt`. After each successful write it refreshes `settings.txt.gg-recovery` in the same folder. If the main file is empty or truncated, the next launch can use that copy. The next settings change or mission unlock repairs the main file. A missing main file starts a fresh profile. If the app encounters a newer settings version or cannot recover a damaged profile, it warns you and leaves the existing files alone. Keep both files when moving your profile.

When a campaign victory cannot be saved, choose **Retry** after fixing the problem. **OK** keeps the unlock for this session. The app tries again on exit if the unlock is still pending. If that final write fails, dismissing the warning closes the game without saving the unlock. Starting a mission saves the campaign difficulty. Starting a skirmish saves its setup. Confirming Options saves audio and scroll settings. Each also keeps new unlocks and preserves settings saved in other panels by another window. The campaign and mission selectors pick up unlocks from other windows when you open them or return to the window. Your current selection, difficulty and audio settings stay in place. Loading a campaign also checks for newly unlocked missions on disk.

During a mission or skirmish, open **F10 → Save**. Campaigns share one local slot, `campaign.ggs`. Arid and test-map skirmishes share a separate slot, `skirmish.ggs`. Both files live beside the SDL settings file. Saving again asks before replacing the corresponding slot. While the question is open, a second copy of the game cannot save to that slot. If a save fails during this time, close the prompt in the first copy and try again. The campaign overwrite prompt and the two-slot load dialog show the saved campaign and mission names when available. The names come from your installed language files.

Choose **Single Player → Load** or **F10 → Load** during a match. From F10, answer Yes to proceed. If both slots exist, choose **Campaigns** or **Standard Game**. The labels follow the installed language. A single slot opens directly. The game opens paused. Press **F3** to resume. Campaign loading requires the same installed scenario and an unlocked mission in the current profile. Loading preserves the saved difficulty. Windows save imports remain unsupported.

Loading reconstructs the match from recorded inputs and scheduler clock readings, so long matches take longer to restore. The loading bar shows how much of the recording has been processed. Click **Cancel** or press **Escape** to return to the menu. **Command-Q** or closing the window exits the app during reconstruction. A cancelled or failed load returns to Single Player or the F10 menu. The current match and its recording stay intact until the replacement passes verification. A successful load replaces any unsaved progress. The two worlds share installed assets, but reconstruction temporarily uses additional memory. Use the same build and game data. The loader checks the file checksum and a simulation fingerprint before resuming. Recording is capped at 128 MiB. A failed save leaves the previous slot intact.

Campaign saves now remember which scenario voices started, when the mixer finished them and the playback position at save time. Loading rebuilds the subtitle queue silently, then resumes the active line from the installed audio file. Older saves lack this information, so a line already in progress may be skipped. Use the same build when exchanging saves. Earlier builds cannot read the new campaign records.

Run `swgb-campaign-menu-test /path/to/Game --saves /path/to/new-test.ggs` to check campaign saves with synthetic unlocks. Supply a fresh path in a temporary directory. The test refuses an existing file.

To test a process restart, enable `SWGB_BUILD_SKIRMISH_TEST`, build the `swgb-save-test` target, then run `python3 script/test_skirmish_save.py /path/to/swgb-save-test /path/to/Game/Data`. It uses temporary saves.

The app also accepts a bare double-click: assets default to `~/Library/Application Support/Galactic Genie/Game-CloneCampaigns`, with `SWGB_GAME_DIR` or a command-line path taking precedence. Missing assets produce a visible error. This is a local development app using Homebrew libraries, not a self-contained distribution.

Menu background and logo are decoded at runtime from original `interfac_x1.drs` SLP 53233 (frames 0 and 49), using palette 53237. Optional launcher images live under `Game/Launcher`: `Product.bmp` copied from the original installation's `Install/Product.bmp`, and `unselect.bmp` / `focused.bmp` converted locally from its same-named TGA files with macOS `sips -s format bmp`. No copyrighted artwork is committed or bundled. Without those optional images the launcher uses plain controls. The supplied screenshots are references only.

`--smoke` additionally checks launcher/main/setup/back/options/pause/resign-cancel navigation, disabled destinations, and writes `launcher-smoke.png`, `menu-smoke.png`, `setup-smoke.png` alongside the gameplay frame. The menus use original installed-language captions where mapped (French in this installation); prototype messages and the gameplay HUD remain English. Full localization, hover timing and UI fidelity remain unfinished.

Native window verification: clicked disk launcher → main menu → Single Player → Start Game; checked F10 pause menu, audio toggle, confirmed resignation and Enter return to main menu. The app was left at the main menu with sound enabled. Full-match sanitizer coverage predates this UI-only change; the new navigation/render/audio smoke passes.

## In-game overlays and audio (2026-11-09)

Pause, Options and resignation confirmation render over the match at the selected resolution. Simulation updates stop while these screens are open. Escape backs out of Options to pause, then resumes. Overlay coordinates remain in screen pixels regardless of world zoom.

**F10 → About** shows the installed notices and identifies Galactic Genie. Credits uses the installed expansion artwork and `Data/LIST_x1.CRX`. Click or press Enter or Escape to leave the credits. Closing either screen resumes the match. The text advances two pixels per update after at least 47 ms. Illustrations change independently. The palette fades over half a second in each direction while the credits text stays visible.

### Audio and camera controls

The launcher, main menu and in-game Options have separate music, sound and scroll sliders. Drag a handle, click the track or use the arrow buttons. Tab moves between buttons and Enter activates the focused choice. Audio changes preview immediately. F8 toggles mute for the current session without changing either level. Scroll speed adjusts edge scrolling and the arrow keys during play and F3 pause. Direct dragging and zoom are independent.

OK saves the settings. Cancel, Escape and navigation away from the panel discard the preview. On macOS, the local profile lives in `~/Library/Application Support/Galactic Genie/Clone Campaigns/settings.txt`. Profiles with custom scroll speed use version 4. Older builds cannot read those profiles. Returning to the default speed and saving writes version 3 again. A progress-only save retains the latest saved settings.

New recordings include the camera rate on each frame with a custom speed so replay can reconstruct subsequent clicks. Older recordings retain the previous native rate. Older builds cannot replay custom rates. The slider follows the inverse delay used in the original game. Absolute movement and acceleration still need a live comparison.

Verification: navigation/volume-boundary checks, deterministic mixer checks for independent gains and zero volume, streamed-music EOF test and 60-frame render smoke. The smoke mouse no longer triggers edge scrolling. Native window checked for overlay rendering, music adjustment while effects stayed unchanged, return/resume, and overlay positioning after scrolling to change zoom. No full match was replayed for this desktop-only change.

### Latest verification (2026-11-09)

Verified the new Single Player → Standard Game flow, shared left navigation, original holographic highlights, full artwork click targets, pause-menu ordering and restart confirmation/cancel paths. Native-window checks reached a match and restarted it. Desktop smoke covers navigation, frozen overlays, gain bounds, audio streaming and alpha-mask rendering. A focused renderer check also passed ASan/UBSan. Original setup choices, HUD, save/load and full UI parity remain incomplete; no new full human playthrough was completed.

Menus now read Arial family/size/style definitions and original captions from the installed language DLLs. CoreText handles Unicode and measured centering. With FreeType installed, sizes absent from the font’s Windows device-width table use its original TrueType hints; no fonts are bundled. The original SIN files supply focus colors. Mouse activation requires pressing and releasing the same enabled button; dragging out cancels. Original font-role mapping and Windows rasterization parity still need verification.

Gameplay text also uses the installed font family on macOS, including UTF-8 unit names. The original bottom HUD layout remains unfinished. `--smoke` additionally captures selection/production panels and checks that font pixels and measurements remain unchanged by world zoom.

Control groups use Ctrl+digit to replace a group and the digit alone to recall it. Empty groups preserve the current selection, dead or no-longer-owned members are removed, and restart clears all groups before object IDs are reused. Hidden/garrisoned members remain stored but are not selected until inspectable again. Recall cancels active placement/targeting modes. These are initial desktop bindings; exact original defaults, group-number indicators and double-tap camera behavior are not yet matched.

## Original bottom HUD — 2026-11-09

The desktop loads the installed 51101–51106 HUD sheets, command/unit/building/research icons and language names. The original 800px panel is scaled to the current window width. Training and research use the existing cost/queue handlers; clicking a queued icon cancels it. Workers have building categories; grouped selections show clickable portraits. The minimap supports camera movement and orders; its Menu button opens the existing pause dialog.

This is the first integrated layout, not pixel-identical Clone Campaigns. Mobile command/stance/formation slots and worker category controls now follow executable evidence. Garrison portraits support individual ejection. Hover/pressed/disabled states, garrison overflow layout, font roles and full localization still need work. The simulation remains the existing custom skirmish; this change does not establish original gameplay parity.

Formation controls occupy the third command row and use the original active icons. Garrisoned units appear as portraits with health bars; click one to eject it, or use Eject All in the bottom-left command cell. When portraits overflow, the wheel over the selection panel changes the visible group without zooming the world. Overflow scrolling is a native accommodation, not yet verified retail behavior.

### Targeted unloading and paused inspection

Loaded transports show the original Unload icon in command slot 13. Click it, then choose a world location: the transport travels to a reachable endpoint and unloads there. Stop cancels the pending unload. Blocked passengers stay aboard and retry; the original path planner and unloading cursor have not been reproduced. Building garrison portraits still eject individually, and slot 12 ejects all. Portraits now include health and shield bars.

While setting a building rally point, slot 0 removes the existing rally and slot 14 cancels targeting without removing it. These positions/icons follow original mode 0x6f. F3 pause freezes simulation, movement, animation, AI and production; inspection, arrow/edge scrolling, minimap camera movement, zoom and selection remain available. Training, refunds, formations, deletion, ejection and world/minimap orders are blocked. Returning from the F10 menu preserves a manual pause.

ASan/UBSan checks cover paused selection/camera with unchanged simulation and queue/resource state, paused ejection rejection, rally remove/cancel, transport boarding/travel/unload and Stop cancellation. Desktop audio/render/navigation smoke passes. Native-window paused arrow scrolling was observed. Command Center alarm/return-to-work, Commander Locator (regicide), exact overflow presentation and full original-game parity remain unfinished.

### Command Center alarm and return-to-work

The Command Center's slot 14 uses the original inactive/active alarm icons (49/61). Ringing it searches the original ±25-tile area for friendly workers and completed Command Centers, fortresses, turrets and missile turrets. Workers take the nearest compatible shelter with space within 25 tiles, in increasing distance bands. Incoming workers reserve capacity, so excess workers keep their jobs instead of overfilling a shelter.

Ringing again recalls alarm-sheltered workers, including those still walking in. Their previous gathering, construction, repair or manual delivery target is revalidated before resuming; an unavailable job falls back to the remembered destination. Carried resources remain on the same worker. Repeated shelter orders preserve the first job. Explicit replacement orders and manual ejection discard that saved job. Blocked exits retain the worker and job, ready for another recall attempt once clear.

Slot 11's original Return-to-work button (icon 64) appears in Command Centers and fortresses containing workers. It returns workers without ejecting soldiers or clearing the alarm state. This works for manually garrisoned workers too. Both new commands are blocked during F3 pause. The installed original alarm/recall samples (50357/50358) play through the existing audio mixer. Exact original per-shelter panning/volume is not reproduced.

Garrison hover now shows the occupant's name, health and shields, with an ejection hint. Portraits use each occupant's civilization icons. Overflow still uses the native scroll adaptation; the original dynamic row/column layout and pixel origins remain unresolved. `hud-alarm-smoke.png` in the external build directory records the seven-occupant layout and both active controls.

### Recovered garrison geometry and positional audio

The desktop's 800px HUD profile now uses the original garrison origin (panel-relative100,42), 38px column spacing and41px rows. It compresses columns to fit three rows, or one row while production/research is active, instead of scrolling. Retained occupants fill bottom-right toward top-left; clicking overlaps selects the last-painted portrait. The subject name, portrait, health and shield rows now use the recovered left-column coordinates. Original caps40/19 replace native pagination; this does not increase any unit's actual garrison capacity.

Alarm sounds now emit per audible shelter with recovered pan/attenuation and the original -30dB alarm cutoff. Repeated calls for the same alarm resource rewind/restart one voice instead of adding overlapping copies. World unit effects use positional mixing with the original -50dB cutoff; interface clicks and acknowledgements remain centered. Per-voice pan and volume combine as decibel attenuation. Existing user volume settings and the app's overall effects/music gains are retained.

Limits: camera center, window width and zoom are native adaptations of the original listener/configuration fields. The fractional-position offset is reproduced for the flat skirmish; exact slope flags and original fog-driven audio visibility are not implemented. Overall hardware/output loudness and original-versus-native listening comparison remain unverified. The garrison layout uses the800px profile scaled to the desktop window; other original resolution profiles and exact fonts are not yet matched.

Garrison buttons also use the original btngame normal/pressed frames with clipped corners and the original pressed icon offset. Releasing outside the pressed portrait cancels ejection; an isolated release cannot eject. The pointer keeps the occupant ID so a changed roster cannot silently retarget the press. Hidden garrison controls do not accept clicks during multi-selection.


### RMS diagnostic renderer

The desktop Arid launch uses the same RMS pipeline as the diagnostic tools. Diagnostic coverage extends beyond the desktop's one packaged map, including multi-player starts, terrain/elevation/cliffs, scenery, resources, zones and session initialization. Supported original controls are recorded in [docs/RMS_PARITY.md](docs/RMS_PARITY.md); passing those controls does not establish every script/seed/profile as1:1.

`swgbtool render-rms <DataDir> <script.rms> <size> <rng-state> <out.png>` renders an authored script. `render-rms-resource <DataDir> <archive.drs> <id> <size> <rng-state> <out.png>` loads a packaged script and includes. Both accept `--define SYMBOL`, `--players 1..8`, repeated `--civilization ID` in player order, and `--zones <terrain-restriction-ID>` for connectivity diagnostics. Keep outputs in the external build directory. Diagnostic initialization does not imply a playable multiplayer session.

After building `swgbtool`, run `SWGB_GAME_DIR=/path/to/Game python3 script/test_rms_cli.py` for CLI loading/rendering/error checks. The runner uses authored temporary archives; installed game files remain read-only.
