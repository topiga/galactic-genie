# Clone Campaigns random-map parity

## Current comparison coverage: 2026-11-16

Twenty packaged profiles have complete original-runner comparisons at fixed120,
two Empire players and default resources (54218 uses mutual allies): Forest54204, Reytha54220, Arid54201,
Hoth55004, Zaloriis55011, Kessel55008, Tatooine55009, mixed-land54209,
Tatooine New55019, Endor54207, four-biome connections54210, inland54203, flat Tiny Mos Espa55014, Migration54216, five-land islands54217, central basin54206, allied roads54218, central water54212, Motherlode54225 and Fortress54208 samples from all three biomes.
The shared packaged suite contains72 complete cases in addition to the separate Forest fixtures. It checks ordered objects,
terrain/elevation/slopes, startup animation and native import; added tests cover
Gaia resource accounting and deferred foundation rendering. Twenty-nine additional authored
fixtures cover owned Troop Center, Prefab, Farm and defensive-building placement, completion research order, population grants and rejected placement. Three separate authored wall/gate fixtures cover complete emission and native import.

The production audit accepts57/138 map/seed attempts (nineteen of46 resources,
three seeds each);81 are explicitly rejected. The allied54218 configuration is
verified separately and is not counted as accepted by this enemy-player audit. This measures supported
configurations, not an engine completion percentage. New comparisons run the
original executable locally with modeled host boundaries. Live Windows evidence
below remains a separate, earlier baseline. Later gameplay and other map settings
are not established as1:1.

## Reference-context correction: 2026-11-16

The Fortress integration exposed a reference-harness distinction: base reader
`4df810` does not install the game presets automatically. Production constructs
`4e7420`, whose derived registration installs the map-size, position and resource
settings. Earlier base-reader worlds remain valid controlled comparisons, but
120×120 dimensions alone do not establish the original Tiny preset. Historical
Tiny labels must be read with each capture's actual script-definition context.
The earlier live Windows Forest comparison is a separate source of evidence.

Fortress's two new shared cases use the actual derived reader, verified original
DLL language strings and the unchanged packaged script/includes. Its Tiny
preset adds two resource rows absent from the base-reader captures. The native
terrain parser also now applies the derived reader's implicit flat-only default
for terrain1. The retained68 packaged comparisons still pass after that change.
See `rms-fortress54208-parser-context-correction-2026-11-16.json` and
`rms-derived-terrain-default-findings-2026-11-16.json` in local research.

## Retained Forest and live Windows baseline

Forest resource 54204 now runs directly from `gamedata_x1.drs`, including all 23
object rows. For seed 16160, 120×120, Tiny, FIXED_POSITIONS, DEFAULT_RESOURCES and two
Empire players, native generation matches the original executable replay:

| Check | Result |
|---|---|
| Terrain and elevation | All 14,400 bytes of each equal the saved Windows grid |
| Automatic scenery | All 7,554 trees match creation order, position and facet |
| Owned startup | All 10 objects match type, owner, creation order, position and facet |
| Explicit Gaia objects | All 238 match type, creation order, position and facet |
| Final RNG | 3740942338 in both implementations |
| Native import | 7,802 objects; all IDs/types/owners/positions checked; animal/fish animation checked |
| Fresh live Windows read | All 201 static resources/explicit trees match; none missing |

`tools/rms_packaged_forest_checks.h` loads the user's actual archive and verifies
the complete map plus native import. It does not embed the game's RMS source.
The image `clone-campaigns-forest-full.png` in the external build directory is a
native diagnostic render, not a claim of a fully configured playable match.
Starting resources/UI map selection and later simulation remain separate work.

Civilization coverage includes all 64 ordered pairs in the controlled Tiny Forest
profile. Live Windows coverage includes all eight same-civilization pairs and four
mixed orders. These startup comparisons do not establish later simulation parity;
the detailed coverage and limitations are recorded below.

Fresh live Windows restarts independently verify fifteen more packaged Forest
seeds with the same size, defines and civilizations:

| Seed | Terrain / elevation / slopes | Static resource identities, owners, positions and order |
|---|---|---|
| 1 | 14,400 / 14,400 / 14,400 cells equal | 188 / 188 equal |
| 2 | 14,400 / 14,400 / 14,400 cells equal | 202 / 202 equal |
| 3 | 14,400 / 14,400 / 14,400 cells equal | 180 / 180 equal |
| 13 | 14,400 / 14,400 / 14,400 cells equal | 178 / 178 equal |
| 19 | 14,400 / 14,400 / 14,400 cells equal | 186 / 186 equal |
| 42 | 14,400 / 14,400 / 14,400 cells equal | 172 / 172 equal |
| 12345 | 14,400 / 14,400 / 14,400 cells equal | 193 / 193 equal |
| 16161 | 14,400 / 14,400 / 14,400 cells equal | 178 / 178 equal |
| 32767 | 14,400 / 14,400 / 14,400 cells equal | 174 / 174 equal |
| 65535 | 14,400 / 14,400 / 14,400 cells equal | 190 / 190 equal |
| 1409540336 | 14,400 / 14,400 / 14,400 cells equal | 172 / 172 equal |
| 2912922832 | 14,400 / 14,400 / 14,400 cells equal | 172 / 172 equal |
| 2666028048 | 14,400 / 14,400 / 14,400 cells equal | 192 / 192 equal |
| 2766341764 | 14,400 / 14,400 / 14,400 cells equal | 187 / 187 equal |
| 3878309407 | 14,400 / 14,400 / 14,400 cells equal | 193 / 193 equal |

These checks do not certify all startup animation/facets or mobile positions for
the new seeds. Forage facets change on the original's first simulation update;
constructor comparisons and later live appearance must remain separate. Terrain22
startup and nonblocking waves now have controlled original object-stage coverage.

This is **not general 1:1 terrain generation**. Other seeds, sizes, civilizations,
teams and map families still need complete comparisons. Historical checkpoints
below describe earlier coverage, not the current result.

## Owned dispatch and selected lands: 2026-11-16

The shared selector now dispatches the existing Command Center, worker and scout
startup callbacks in selected-land order. Gaia rows select matching land records,
preserve duplicate matches, and skip absent IDs without constructing a queue or
consuming RNG. Explicit `land_id` now stores argument+10, matching the original
parser and `place_on_specific_land_id`; default neutral0/player1 IDs stay special.
Selected Gaia rows retain all land centers for inner-distance exclusion.

127 executions of original `4dddf0` and its `4de8fb` owner-resolution prefix verify
selection, ordering, zero counts, scaling, empty/missing IDs and owner overrides.
The fixtures are in `tools/rms_object_dispatch_checks.h`. Those probes intercepted
placement calls, so they establish dispatch, not constructor parity. A complete
runner comparison with an unmatched specific-land row additionally matches all
6,202 objects, grids, startup poses and final RNG664476888.

The original `4dad80` civilization mapper was also executed for every unit ID
0..32767 and civilization0..8 (294,912 calls); sparse results remain local in
`rms-object-civilization-map-oracle-2026-11-16.json`. This is research evidence,
not a newly implemented general native constructor.

Five further complete runner comparisons now cover matched neutral ID7→17,
duplicate IDs, a neutral center next to starting workers, and clipping at the
map edge. The native importer also checks every resulting object's ID, owner,
type and position. Workers and scouts now exclude every land center when
applying their inner placement distance, as the original does.

| Selected neutral lands | Objects | Final RNG |
|---|---:|---:|
| Center50%,50% | 6,144 | 472243236 |
| Center25%,25% | 6,144 | 101811930 |
| Both centers, duplicate ID7 | 6,157 | 2212104137 |
| Center75%,28%, near worker area | 6,145 | 778134838 |
| Center0%,0%, clipped queue | 6,147 | 1759471658 |

This enables the bounded fixed120/two-Empire profile with one or two fixed neutral
seed lands (zero radius/growth, base terrain6), without cliffs, elevation or
connections. These five cases also match all original startup poses and grids.
Additional worker83/count1 rows now execute through the shared worker placement
callback and remain interleaved with Gaia rows in native import. Three complete
original runner comparisons cover a row just after scouts, a row after all Gaia,
and two rows interleaved after Nova rows. They match6,209/6,208/6,215 ordered
objects and RNG1555457656/1935763599/3226277433 respectively. The native importer
checks all ownership/positions and54 original owned animation/health/foundation
states across these cases. As in the original, each count1 row creates the owner's
resource84 quantity (three in this verified profile), not one worker.

The original resource arrays were also captured after a repeat replay that
revalidated all records, poses, grids and RNG. Both owners have the following
counters; native import compares resource4 to capacity minus usage and resource84
to its civilization attribute, alongside the stored counters:

| Additional worker rows | Population used/capacity | Resources4/11/21/37/40/84 | Cost counters98/164/165 |
|---|---|---|---|
| One | 7/5 | -2/7/2/6/1/3 | 725/350/375 |
| Two | 10/5 | -5/10/2/9/1/3 | 875/500/375 |

Additional scout550 rows with `match_player_civ` now reuse the verified scout
callback and preserve their positions among Gaia rows. Three more original
comparisons (early/late/interleaved) match6,204/6,204/6,206 ordered objects and
RNG3734544698/1377182600/3096183411. Native import checks38 original owned poses
and the corresponding population/cost counters: one added scout gives5/5
population and costs625/250/375; two give6/5 and675/300/375. These new full
constructor comparisons use two Empire owners; the exhaustive mapper research
alone is not full constructor coverage for every civilization.

Other arbitrary owned rows, broader mixed-land startup and new unit constructors
still reject explicitly. Additional workers require the verified ungrouped83/
radius3/min6/max6 profile; scouts require550/radius3/min7/max9 with civilization
mapping, both without spacing/terrain modifiers. This does not establish full
terrain or gameplay parity.

## Owned worker/scout quantities: 2026-11-16

The shared startup callbacks now accept nonnegative ungrouped quantities in both
initial and later worker/scout rows. Initial rows use the common RMS parser and
scaling logic. A finalized worker quantity of1 still uses resource84 (three in
this verified profile); scaled quantity2 creates two workers. Zero still builds
and shuffles the placement queue: later zero-worker/scout rows preserve all6,202
objects but consume120/288 additional CRT draws respectively.

Twelve complete original-executable replays cover later counts0/2/4, player-scaled
count1, exhausted count99, and initial worker/scout counts0/2. All match ordered
objects, terrain/elevation/slopes, owned/Gaia startup poses and final RNG. Native
import also verifies original population, worker/scout and cost counters. Requests
for99 stop at exhausted candidates: the tested worker row adds17/11 workers to
the two owners; the scout row adds60/17 scouts. Initial zero rows leave no workers
or scouts; initial count2 gives each owner two of each.

These extend `rms_general_object_checks.h` to35 complete-map cases. Private
provenance is in `rms-owned-quantities-findings-2026-11-16.json` and the matching
`rms-general-rows-quantity-*-comparison-2026-11-15.json` files (the latter retain
the helper's filename date). This is execution of the original PE with captured
assets and modeled host boundaries, not a new live Windows session.

At the research checkpoint, aircraft1521 remained unsupported. Complete original replays now cover early and late1521 rows. The late row gives
6,204 objects, RNG3529783542,
and two Empire transports1036 at95.5/37.5 and41.5/95.5, both with original z1.
The early row gives6,206 objects, RNG4112436110 and transports at99.5/35.5 and
31.5/87.5, also z1. All four transports have150HP and original startup poses
recorded; independent resource replays preserve the complete outputs.
These runs use the actual air-path manager constructor/bind calls and captured DAT,
task-header, graphics and sound records. Replaying the previous zero-worker case
with that manager added preserves its objects, poses, grids and RNG exactly.
The transport constructor consumes seven CRT draws, unlike the scout path.
Each transport adds one population and military-unit count, with160 recorded
unit cost (35food+125carbon). Both owners end at counters4/11/21/37/40/84 =
0/5/2/3/2/3 and98/164/165 =735/360/375.

This is original-side evidence, not native aircraft parity. The actual placement
gate checks nearby static ground-object collision boxes; it cannot be replaced
by an assumption that aircraft ignore ground blockers. Exact collision handling,
startup height/import and native comparison remain open. Local evidence includes
`rms-airtransport-placement-static-2026-11-16.json`, successful gate traces,
`rms-general-rows-airtransport-late-1-1-1-oracle-2026-11-15.json` and the matching
resource supplement; `rms-airtransport-findings-2026-11-16.json` indexes both
complete replays and their provenance. The last packaged production audit remains9/138 accepted
configurations, and RMS menu integration remains separate work.

## Native transport placement: 2026-11-16

The native generator now reproduces the two complete original transport replays
above, including every ordered object, terrain/elevation/slope grid, owned/Gaia
startup pose and final RNG. Support is bounded to one ungrouped1521/count1 row,
civilization matching, distances3..6, flat120/base6 and two Empire owners. Other
civilizations, quantities and elevated transport starts still reject explicitly.

Transport placement reuses the owned mobile queue/zone/animation path, with the
original collision radii and seven constructor draws rather than the scout's
eight. The static gate tests other objects' collision boxes and build-on flags;
flying-object overlap is checked before the ground mobile-unit exemption.
Native import retains original height above ground and the population/military/
cost counters. Regression cases include both row positions and unsupported
quantity rejection without altering the running world or caller RNG.

The37 complete-map regression cases pass. The render check additionally verifies
actual native quads: transport5460/layer19 stays at the ground anchor and
5461/layer20 moves up one `tileHalfHeight` (24pixels in the loaded DAT). Screen
selection/health-bar projection uses the same altitude. Original54a643/54a6d8
select ground coordinates for layers0..10 and19 independently for each graphic;
this was confirmed with six original selector calls. Terrain elevation still
uses its separate `elevHeight` scale. These changes apply to retained RMS startup
height; flight transitions and all other scenario-created aircraft remain
separate work. No fresh live Windows or pixel-for-pixel UI comparison is claimed.

## Transport civilization mapping: 2026-11-16

Four mixed-pair complete original replays now cover all eight civilizations:
early1/2, early3/4, late5/6 and late7/8. Native generation matches every ordered
object, grid, owned/Gaia pose and final RNG. The native mapper uses the actual
1036/1040/1046/1042/1038/1044/1521/1522 transport prototypes and their graphics.
The Rebel transport has eight frames at0.5seconds instead of five at0.85seconds.

Early3/4 produces6,205 objects and RNG1007836572, unlike early1/1 and1/2
(6,206/RNG4112436110): an earlier nonanimated scout omits a constructor draw.
Both late mixed pairs match the late1/1 count/RNG. Import additionally checks
all original owned poses, height and counters, including resource21=3 for Rebels
and1 for Trade Federation (2 for the other compared civilizations).

The original harness executes civilization restrictions and automatic research,
not full ordinary civilization/team bonus application. Its resource4 therefore
represents RMS building grants minus used population. The native test compares
that same component separately from final capacity; Trade Federation retains
its existing native200 scenario-capped capacity, and Confederacy workers retain
the existing native55HP rather than the harness's unbonused40HP. These captures do not prove
full civilization-bonus parity. The boundary is documented in
`rms-research-initialization-findings-2026-11-13.txt` and the transport ledger.

`rms_general_object_checks.h` now contains41 full-map cases. These four pairs
cover each civilization, not all64 pairings or every seed. The one-row/count1,
flat120/base6 and distances3..6 limits remain. Full-map evidence and resource
replay hashes are indexed in `rms-airtransport-findings-2026-11-16.json`.

## Transport quantities and exhaustion: 2026-11-16

The single transport row now accepts nonnegative ungrouped quantities. Three
more complete original comparisons cover zero, two and99 per owner:

| Requested per owner | Total map objects | Transports placed | Final RNG |
|---:|---:|---|---:|
| 0 | 6,202 | 0 / 0 | 1530472592 |
| 2 | 6,206 | 2 / 2 | 4238084908 |
| 99 | 6,316 | 63 / 51 | 2174457350 |

All ordered records, grids, owned/Gaia poses and RNG match. Zero creates no
transport but still consumes120 queue draws. The99 case exhausts candidate
space; strict flying-object overlap prevents stacking transports. Independent
original resource replays verify population/military counts and unit-cost
accounting; native import compares these alongside height and sampled poses.

This brings the general full-map suite to44 cases. Unsupported grouping variance
still rejects without changing the running world or caller RNG. Evidence is
indexed in `rms-airtransport-quantity-findings-2026-11-16.json`. Multiple transport
rows, other owned-unit constructors and broader geometry remain unverified.

The fresh production acceptance audit still passes9/138 packaged combinations
(Forest, Reytha and Arid over three standard seeds each); this transport work
does not yet unlock another complete packaged map. All44 general cases, the
packaged-map regressions, transport render checks, RMS validation/CLI tests and
desktop menu/audio smoke checks pass. The new audit is retained separately as
`rms-packaged-generation-audit-transport-production-2026-11-16.json`.

## Explicit player zones with owned startup: 2026-11-16

Owned startup now accepts explicit shared, team-based and random player zones
on the compared fixed120/base6 Forest profile, with or without cliffs. Six
complete original replays match all ordered objects, terrain/elevation/slopes,
owned/Gaia startup poses and final RNG:

| Zones | No cliffs: objects / RNG | Cliffs: objects / RNG |
|---|---|---|
| Shared `zone 0` | 6,336 / 3578249443 | 6,202 / 664476888 |
| `set_zone_by_team` | 6,336 / 3578249443 | 6,202 / 664476888 |
| `set_zone_randomly` | 6,322 / 1025370822 | 6,330 / 2120920959 |

The original shared zone is stored as10/10; team zones are2/3 for these enemy
players. Random zones consume their draws during parsing and change the later
starts to87/89 and43/30. The original team selector runs with actual enemy
diplomacy arrays, not an assumed team result. Each case retains ten owned objects;
independent original replays verify their population and cost counters.

Support remains limited to two Empire owners, radius13/7200-tile base6 lands,
one6000-tile terrain21 row (60clumps, spacing2, clumping20 and start avoidance),
fixed positions, and no elevations/connections. Allied or other-civilization
startup remains rejected; a native import regression checks that rejection
preserves the running world and caller RNG. Existing unowned cliff restrictions
remain in place. The general suite now contains50 full-map cases.

Local provenance is in `rms-owned-zone-findings-2026-11-16.json` and
`rms-owned-zone-cliff-findings-2026-11-16.json`. These are configured original
executable replays, not fresh live Windows comparisons or general map parity.

All50 general cases, packaged-map regressions, transport render checks, RMS map/
CLI validation and desktop menu/audio smoke checks pass. A fresh packaged audit
still accepts9/138 configurations; the other zone-bearing packaged maps need
additional geometry and object-profile work. Its separate record is
`rms-packaged-generation-audit-owned-zone-production-2026-11-16.json`.

## General object-row controller: 2026-11-15

Gaia resources after owned startup now execute in source order from parsed rows,
rather than matching an expected Forest resource sequence. The original
`4e3850..4e3cfb` handlers establish the 60-byte row semantics; `4dddf0` scales
its group count. Grouping directives are order-sensitive. Temporary spacing
removes candidates from the current row; permanent spacing survives later rows.
Terrain selection filters group centers, not every child object. Global clearance
uses each candidate's terrain-connectivity zone; per-player rows additionally
require the player's start zone. Both use the original eight clamped samples from
`4df2f0`, with diagonal distance truncated from `radius*10/14`.

Eleven authored variations on the same cliff/forest geometry were executed through
Clone Campaigns' original `4df9b0` runner, seed 1, fixed Tiny map, two Empire owners.
Every case matched all ordered object records, terrain/elevation/slope bytes,
owned/Gaia startup animation states and final RNG:

| Variation | Objects | Final RNG |
|---|---:|---:|
| Reverse Gaia resource rows | 6,203 | 4194478548 |
| Change Nova/Ore group counts | 6,206 | 4166862475 |
| Default mode and order-sensitive grouping | 6,210 | 885130658 |
| Temporary/permanent spacing and zone radius | 6,203 | 502114030 |
| Terrain-filtered group centers | 6,219 | 170179477 |
| Grouped trees with variance | 6,217 | 2876734422 |
| Player-count scaling | 6,206 | 1396042352 |
| Holocrons after all other resources | 6,203 | 327591995 |
| Global zone clearance | 6,205 | 1003759820 |
| Avoid-player groups with zone clearance | 6,213 | 1186593183 |
| Large global zone clearance near edges | 6,221 | 707435866 |

`tools/rms_general_object_checks.h` preserves complete record/RNG/grid regression
fingerprints against these original captures. The parser has a separate standalone
suite. Full animation comparisons and original runner captures remain in local
research (`rms-general-rows-*-oracle-2026-11-15.json` and matching comparison files).
These are executable replays with captured original assets and modeled host I/O;
no fresh live Windows playthrough was performed for these eleven cases.

The production audit remains **9/138 accepted**. General Gaia row execution does
not yet generalize owned startup, specific-land selection,
unknown unit prototypes or the terrain pipeline. Holocron modifiers retain their
verified profile. Unsupported paths reject explicitly. The normal skirmish menu
still uses procedural startup; these results concern RMS generation and import,
not complete gameplay parity.

## Historical packaged-script baseline: 2026-11-14

At commit `039f3e5`, the local audit ran 46 packaged RMS resources with three
seeds each: 138 attempts, **zero complete native maps generated**. Passing
stage fixtures must not be reported as complete packaged-map support.

The audit used 120×120 maps, two civilization-1 players and explicit
`TINY_MAP`, `RANDOM_MAP`, `2_PLAYERS` defines. These are test inputs, not proof
of the original game's injected symbols or initial RNG state. Source scripts
stay in the user's game archive and private research directory.

| Boundary found | Status |
|---|---|
| Omitted object quantity in shared startup resource 54103 | Fixed in `8a58316`; original default is one |
| Shared worker placement at distances 6..6 | Original-executable comparison; see `ORIGINAL_SYSTEMS.md` for current coverage |
| Scout construction and civilization substitution | 54 composed startup cases; bounded one/two-player support in `df02da7` |
| Near-player Nova resources | Four composed grass/forest cases in `eb40b44`; randomized 32×32/two Empire players only |
| Remaining per-player resources, spacing and zone filters | Full stock-row composition still required |
| Fixed-position player starts | 29 original cases, live Windows corroboration and settings integration |
| Mixed player/nonplayer lands, borders and random land placement | Still blocked in the integrated importer |
| Team/random zones and flat-terrain flags | Zone geometry now compared with the original; owned startup remains gated. See current evidence below |
| Packaged elevation and one conditional syntax branch | Still blocked in the loader |

Ten resources shared the initial omitted-quantity failure. Fixing that default
advances them to subsequent validation; it does not make ten maps playable.
Resource 54220 is a useful next candidate because its active terrain profile
is closer to the existing forest tests. Terrain 44 and early forest behavior
still need verification alongside the remaining object rows.

## Live Windows startup observation

QuickDesk was used to start a Standard Random Map game: Forest, Tiny (2 player),
two Galactic Empire players, Easy, Standard resources, population 75, Normal
visibility, Standard initial Tech Level and victory. No unit orders were issued.

The visible start had a Command Center, three workers and a scout; population
was 4/5, resources were carbon 200, food 200, nova 100 and ore 250. The selected
worker had 40/40 HP. These observations corroborate visible startup behavior;
they do not establish tile coordinates, constructor ordering or RNG parity.

The previous editor scenario was saved separately. The new match was saved as
`forest_tiny_empire_startup_20261114.ga1` about 21 game seconds after startup;
the AI could already have acted. Its 227375-byte file was confirmed in the
Windows user's VirtualStore SaveGame directory. Settings and worker screenshots
and `live-forest-startup-2026-11-14.json` are retained in local research.
The save was copied locally through OpenSSH, preserving the Windows file.
Bounded raw-DEFLATE decompression yielded 2280369 bytes beginning `VER 9.4`;
the stream ended cleanly without trailing bytes. This establishes the container
format only; startup seed and terrain fields have not been decoded.

### Decoded grid and live seed recovery

`python3 script/inspect_cc_save.py SAVE.ga1 --output-directory NEW_DIRECTORY`
extracts row-major terrain/elevation bytes through the verified 1.1 save prefix.
It validates the format, bounds decompression and counts, and rejects malformed
input. It does not load objects or treat saved RNG checkpoints as map seeds.
Authored fixtures run with `python3 script/test_cc_save.py`.

Original serialization evidence: `5fe970`, `40f230`, `5817f0`, `418190`,
`61ffa0`, `494560` and `625c70`. The private REA bundle is
`save-prefix-rea-evidence-2026-11-14.json`; the map-serializer record is
`ev_3b59c2169184a10b7635490bd2a4f9e4eeb52a846e414560314667bd8f043e0c`.
The live save decodes to 120×120 tiles at inflated offset 439134, four zone
records, local player 1 and three players including Gaia. Terrain SHA-256:
`14ea7ec5f7aefd0290f93134bdccbe914776acc6219bbaaba786a3b7b08ab5cf`.

Read-only Windows process inspection verified the reference executable hash
and recovered **new-game seed 28724** at application offset `0x4c` and
**map seed 16160** at offset `0x50`. The configured overrides at `0x44/0x48`
were both -1. `61df00` preserves the former; `5c9df0` preserves and reseeds
from the latter. These are separate from save-time checkpoints 28186/31754
and the current full CRT state. Raw observations and the read-only probe are
retained privately as `live-forest-startup-seeds-2026-11-14.json` and
`read-live-startup-seeds-2026-11-14.ps1`.

Original wrapper replay now establishes that Forest selects resource **54204**
and reaches the RMS generator with **16160 unchanged**. It executes the filename,
map-type and root-constructor path after the second reseed; no RNG calls occur
before generator entry. Evidence: `rms-live-mapseed-boundary-oracle-2026-11-14.json`.

Original dispatcher `4e7470`, executed with the observed live settings, injects
**`TINY_MAP`, `FIXED_POSITIONS`, `DEFAULT_RESOURCES`**, without consuming RNG.
The live size/random-placement/resource/game-mode fields are all zero.
`RANDOM_MAP` and `2_PLAYERS` are not injected. The script's `random_placement`
handler does not change the game setting.

Fixed-position mode is now connected to the native pipeline for mutually enemy
players with equal-radius player lands and default borders. The corrected native
attempt (120×120, two civilization-1 players, seed 16160 and the three confirmed
defines) initially stopped at `set_flat_terrain_only`, resource 54204:154.
The parser now accepts that flag; remaining object, elevation and connection
stages still prevent producing the complete grid. The earlier attempt with assumed randomized-position defines
was not the live setup mode. Fixed-position near-Nova composition remains
explicitly rejected until its complete startup behavior is checked.
There is **no whole-map equality result yet**. The Windows grid also includes
elevations 0..7 and local foundation painting, which must be accounted for.

The fixed-position integer model does reproduce both live Command Center
coordinates: owner 1 at **(19,36)** and owner 2 at **(42,96)**. Read-only process
inspection found original object IDs 7554/7555 at those positions, with map seed
16160 unchanged. Independently, the saved terrain has exactly 16 foundation-27
cells at x17..20/y34..37, the first center's 4×4 footprint. This is a matched
starting-position result, not a whole-map result. Private evidence:
`live-forest-starting-centers-2026-11-14.json` and its read-only PowerShell probe.
The local audit and executable-oracle JSON files
are under `Research/windows-reference` in Galactic Genie's application-support
directory; no original game scripts or saves are committed to this repository.

### Flat-terrain filtering and elevation boundary

The original terrain worker now has 72 additional exact fixtures covering three
seeds, four supplied height/slope profiles, spacing 0/1/2 and the flat-only flag
on/off. All final terrain bytes and RNG states match. Candidate height limits
are inclusive. Flat-only checks the existing slope bytes in the clipped spacing
square only when spacing is nonzero; horizontal gap cleanup bypasses both
filters. The helper accepts original height/slope bytes, while the integrated
map path still supports only zero-height terrain. It rejects elevation stages.

Forest 54204 contains explicit elevation blocks near the end of the script:
height 4 with 700 tiles/10 clumps, then height 7 with 4300 tiles/7 clumps; both
scale by groups. Their textual position does not determine execution order.
Original constructor priorities and scheduler dispatch place land at 1.0,
elevation at 1.5, cliffs at 1.75, terrain at 2.0 and connections at 2.1.
Elevation generation and slope construction must precede terrain painting
before the saved Forest grid can be compared meaningfully.

Private evidence: `rms-flat-terrain-oracle-2026-11-14.json` and
`rms-flat-terrain-findings-2026-11-14.txt`. These controlled-worker fixtures
prove filtering, not complete hill generation or whole-map parity.

The native height smoother now matches 106 original whole-map fixtures,
including rectangular maps and sparse hills on 32×32/64×64 grids, using original ceiling 8 and heights 0..8. The
comparison executes `4925d0`, `4922c0`, `491fc0`, `495bb0` and `496170`;
only final visual refresh callbacks are skipped, with no objects/local player.
The original slope classifier additionally matches 19,683 neighboring-height
cases and edge fixtures. This replaces corner-gradient guessing for RMS
geometry, but is not yet connected to full map startup. Evidence:
`rms-height-smoothing-oracle-2026-11-14.json` and
`rms-slope-oracle-2026-11-14.json` and
`rms-sparse-smoothing-oracle-2026-11-14.json`.

The complete native elevation helper now matches 180 original growth-worker
fixtures and 83 composed stage fixtures, including height reset, persistent
protection, smoothing, slope classification and exact final RNG. One fixture
executes both Forest elevation blocks on a **120×120 uniform terrain-6 grid with
stage-entry seed 1**, using the two live protection centers. It matches every
height, slope and protection-mask byte (via full-grid fingerprints) and final
RNG 1103906832. This controlled stage is **not the live Forest terrain or entry
RNG**, and does not establish whole-map equality.

Original parsing expands those blocks into four then seven successive level
rows. At 120×120, `set_scale_by_groups` produces 1008 tiles/10 clumps for each
first-block row and 6192 tiles/7 clumps for each second-block row. Elevation's
scaling differs from terrain: that keyword scales tile counts only, while
`set_scale_by_size` scales clump counts only. Original parser/finalizer execution
also confirms protection radius 13 and weight 20 at each positive-owner center.

The full-stage fixture exposed a lifecycle dependency: candidate-node links
survive between elevation rows even though the list sentinel resets. Preserving
those links is necessary to match the third and later Forest rows. The original
stage clears all node links at entry (`4d6b40`), so incoming land-stage links do
not carry into this elevation stage. Zero-row execution preserves initial
height/slope/RNG but rebuilds protection. The helper remains bounded to square
maps and already finalized rows; no map parser activation or complete
land/elevation/terrain/object pipeline parity is claimed. Private evidence:
`rms-elevation-worker-oracle-2026-11-14.json`,
`rms-elevation-stage-oracle-2026-11-14.json`,
`rms-elevation-forest-groups-oracle-2026-11-14.json` and
`rms-elevation-forest-parser-oracle-2026-11-14.json`.

### Integrated elevation and native hill import

The RMS parser now executes elevation between land and terrain, accepts late,
repeated and empty elevation sections, and preserves the original separate
scaling rules. Nine script-seed comparisons match original land/elevation/terrain
rasters and RNG; the empty object stage adds its independently verified final
scheduler draw. Reordered sections produce the same result. The integrated map
exports original tile heights and slope bytes. Post-elevation automatic trees
411/413 are now verified; nonflat owned-object startup remains rejected while
its callbacks are being composed.

`Game::initRms` imports those tile heights directly and rotates slope IDs to the
native renderer's coordinate convention. It does not reconstruct the slope from
four corners: original shapes can share those corners but differ internally.
All 17 triangulations match original `54f820` samples on the generated test map,
and scenario restart clears the RMS height mode. Original asset template
outlines confirm the rotation. `tools/fixtures/elevated-land.rms`, size16,
seed4294967295 renders with final RNG2180953274; the image was visually inspected.
This is a controlled hills fixture, not a playable stock Forest map or a claim
of complete lighting/filter-pixel equivalence.

Private evidence: `rms-land-elevation-terrain-scriptseeds-oracle-2026-11-14.json`,
`rms-original-height-sampling-oracle-2026-11-14.json`,
`rms-slope-rotation-model-2026-11-14.json` and
`rms-slope-asset-orientation-2026-11-14.json`.


### Connection integration and live Forest geometry (2026-11-14)

The parser now resolves player-land and team-land connection commands and runs
connections after terrain cleanup, before automatic scenery. Six composed
original scheduler cases (three seeds, with/without elevation) match terrain,
height, slope, starts and final RNG. Twelve source-order variants are covered by
`rms_connections_map_checks.h`. Early forest bases with connection setters remain
unsupported; team membership in the integrated map is currently all-enemy.

For the saved Windows Tiny Forest match (map seed16160, fixed starts, two Empire
players), the fully preprocessed stock resource54204 geometry now matches every
one of the **14,400 elevation bytes**. Terrain differs only on the16 cells of the
local Command Center foundation: the diagnostic deliberately omitted explicit
object rows. Both starts, (19,36)/(42,96), and7554 automatic trees also match.
The diagnostic consumes all original preprocessing choices before filtering
object rows; its entry RNG is1993207714 and final RNG2078673907. That final state
includes an empty object-stage scheduler draw, not the full game's object draws.

Private evidence: `live-forest-geometry-comparison-2026-11-14.json`,
`live-forest-geometry-native-2026-11-14.json` and
`native-live-forest-grid-2026-11-14/`. The original saved map and extracted grids
remain local. This establishes geometry equality for one seed/setup, not all
Forest seeds, all packaged maps, or complete startup equality.

### Ordered stock resource prefix

After Command Centers, workers and scouts, the integrated parser accepts the
verified holocron row followed by forage, near/medium/far Nova and near/far ore.
The sequence is deliberately bounded to120-square, two Empire owners, randomized
starts on the verified flat grass/dry-forest contexts. Earlier64-square holocron
and32-square near-Nova cases remain supported separately.

One eligibility raster must survive across resource rows. Resetting it can move
ore while leaving the final RNG unchanged. Native integration retains it and
adds every prior resource to collision occupancy. Four original ten-row startup
compositions provide240 resource positions/appearances, per-row RNG states and
final eligibility masks. The full parser/pipeline tests check all six successive
resource prefixes in those four setups. Later animal rows and elevated stock
resource startup remain unsupported. Holocron placement alone does not establish
pickup or victory gameplay parity.


### Forest starting units, connectivity and allied connections

The native Forest21 profile now composes base6/player-land6 geometry, hills,
automatic413 trees, Command Centers, packaged workers and scouts for two Empire
players on120-square maps. It rejects additional unverified terrain/scenery and
later resource rows on this elevated profile. Existing flat grass/forest paths
retain their previous supported civilizations and owner counts.

Original starting-unit placement first clones the unit's terrain restriction,
forces the start-center terrain type passable for zone lookup, and compares
terrain-only component IDs. Different components are skipped without RNG draws.
The final gate still uses the unmodified restriction threshold greater than.05,
plus occupancy; the last rejected candidate can still be forced. The cache is
shared across owner/row lookups. Workers/scouts have hillMode0, so slopes alone
do not reject them. Original tests cover1802 terrain/slope gate calls and108
component queries in12 water/hill/forest contexts; explicit cliff objects remain
unsupported.

The full native live-Forest starting prefix now matches the original replay:
terrain/elevation/slope fingerprints,7554 trees,10 owned objects with initial
poses/animation holds, and final RNG302719008. A fresh read-only Windows process
inspection independently confirms both CCs and all four local mobile units' IDs,
types and positions. Enemy mobiles had moved or changed work variants under AI,
so their current positions are not used as startup evidence. Two smaller authored
map fixtures compare original scenery/object-stage execution on separately
validated native geometry, including every tree and owned pose.

Private evidence: `rms-live-forest-owned-fullstage-oracle-2026-11-14.json`,
`live-forest-starting-objects-comparison-2026-11-14.json`,
`rms-owned-connectivity-findings-2026-11-14.txt` and authored Forest21 oracles.

Connection teams follow the original directional rule: inherit the first earlier
player regarded as allied, otherwise create a new ordinal. It is not a union of
mutually allied groups. The helper matches4096 directed four-player matrices and
100 additional mixed-state cases. Ten full parser/scheduler comparisons now
cover mutual allies and directed four-player groups. Optional diplomacy is
accepted for randomized geometry; allied owned startup remains unverified.
Fixed starts reject any directed playable-player alliance, including alliances
that do not merge connection ordinals, because original fixed placement changes
in those cases. The packaged corpus uses only the implemented63/64 commands.

### Nerf startup rows

The ordered flat120-square resource prefix now extends through two original
Nerf594 rows: four near each start, then two groups of two farther away. Each
constructor consumes seven CRT draws, including initial animation and heading.
Original collision queries show that trees, deposits and Command Centers block
Nerfs, whereas workers, scouts, holocrons and existing Nerfs do not. Row-specific
blockers preserve that distinction while retaining earlier resource-spacing
exclusions. Native import restores the initial animation frame and hold.

Four original twelve-row compositions verify64 animals and each row's RNG.
These establish startup placement/appearance, not later animal wandering,
capture, nursery or complete gameplay parity. Other herd types, hunting animals,
predators and the remaining packaged object rows are still open.


Reference-harness audit: earlier low-ID master loaders resolved null task-header
pointers. The current bounded twelve-row startup was therefore replayed with all
ten type70/80 master task pointers deliberately unmapped and instrumented. Both
forest seeds made zero accesses to those fields and reproduced all91 creation
records, states/RNG and eligibility exactly. The original controller's max-X/Y
fields were also corrected to119; both flat resource fixtures remained identical.
This establishes task-header independence for the tested startup path, not for
later AI ticks. Live Windows header reads identify the real task-list vtable as
667414 and provide counts for workers, CCs, holocrons, scouts and animals. Full
header loading is being added before extending behavior beyond that boundary.


### Mixed lands, wet resources and direct Windows object comparison

The parser now preserves source-order land centers, owners and land IDs, accepts
mixed player/neutral blocks, and runs the original implicit neutral-land sampler
before scheduler execution. It retains separate growth zones, protection and
connection ownership.96 sampler fixtures and20 complete geometry cases match
original results, including fixed enemy starts and random placement. Mixed owned
startup and allied fixed starts remain guarded.

Grouped resource placement now checks the start-connected terrain component and
the original eight-point zone7 clearance (cardinal7/diagonal5, clipped to map
edges). Persistent spacing excludes only terrain with positive restriction
values; impassable water cells retain eligibility. Authored hill/water maps
compare all resource poses, per-row RNG and the full persistent mask. Holocrons
use their actual passability gate on Forest21 terrain. These expanded profiles
remain bounded to the validated120-square two-Empire context.

A fresh read-only Windows comparison exposed a source-profile mistake: the
selected Forest script requests12 forage objects per player, whereas the earlier
controlled resource profile requested6. That fixture remains a valid diagnostic,
but is not the live map's resource sequence. The native parser/helper now support
the verified12-object variant, and the live comparison uses the **exact confirmed
preprocessed token stream**, removing only object rows beyond the tested prefix.

The resulting10-row prefix matches all77 existing static objects read from
Windows (original IDs7564..7640):5 holocrons,24 forage,30 Nova and18 ore. Types,
Gaia ownership and coordinates match. Every terrain/elevation byte also matches
the saved Windows grid, including the local Command Center foundation:

- Terrain SHA256: `14ea7ec5f7aefd0290f93134bdccbe914776acc6219bbaaba786a3b7b08ab5cf`
- Elevation SHA256: `f87e22490633baee990897fbdf14f1720b27f6af35f6afc78787f3703e771690`

Native prefix final RNG1692931439 matches the original replay boundary; it is not
a read of the current live CRT state. Evidence:
`live-forest-actual-resource-comparison-2026-11-14.json`,
`live-resource-prefix-read-2026-11-14.json`, `live-resource-tail-read-2026-11-14.json`
and `native-live-forest-actual-10-rows-2026-11-14/`. All remain local.

The separate FOODC3 hunting variant now supports Kaadu1363/Eopie1365 with original
quantity variance, eight constructor RNG draws and initial animation hold.
Eight original cases cover60 animals, and native imports check IDs, position,
phase and food amounts. This row is **not** the next selected live-Forest row:
that map instead continues with Nerfs, predators and other object rows.

The task-header audit has since been repeated with actual original-loaded task
headers and corrected controller bounds on all four flat reference contexts.
All91 creations, RNG states and eligibility remain identical; the bounded
startup-context limitation is closed. Later animal AI behavior is separate.

The exact selected Forest prefix now includes both Nerf rows:103 explicit
objects plus7554 automatic trees,7657 total. Its terminal RNG154380403 matches
the original replay. This extends startup parity through row12 of23; the
remaining predator, global resource, tree and decorative rows are not implied.


### Selected Forest predators and global deposits

The verified selected-script prefix now reaches row15:107 Gaia resources/animals,
10 owned starting objects and7554 automatic trees. Every Gaia unit ID, coordinate
and facet matches the original replay; terminal RNG is2463465860. Four Rancors
use original ungrouped mode0, including its final-candidate gate fallback. Global
Nova/ore use a full-map candidate queue and exclude the strict axis-aligned square
around every land center; they do not use per-player zone7 clearance. Spacing
preserves the shared queue and persistent passable-tile mask.

A fresh read-only comparison with Windows seed16160 independently matches all ten
global deposits (IDs7661..7670), bringing directly compared static resources to87.
Animals are checked against original startup replay because live animals can move.
Evidence remains local in `native-live-forest-actual-15-rows-2026-11-14/`,
`live-global-resources-comparison-2026-11-14.json` and the selected full-stage
oracle. Thirty small original global-placement cases cover spacing, variance,
partial exhaustion, bounds and rollback. Later explicit trees/decorations and
other maps/seeds remain separate verification work.


The selected prefix now reaches row17:117 Gaia objects,10 owned starting objects
and7554 automatic trees (7681 total), terminal RNG1616468694. All117 Gaia
unit IDs/coordinates/facets match original replay. Fresh Windows reads also match
all ten explicit trees (IDs7671..7680). Tree413 placement uses mode0 with spacing2,
restriction11, a single facet draw, and collisions against every retained object
class, including mobiles and holocrons. Four authored-water row cases compare
positions, facets, row RNG and complete persistent eligibility, including work-limit
rollback. Rows18..23 remain unsupported; startup parity is not animal-AI parity.


Row18 is now verified: eight flying816 birds (six scaled by120*120/10000),
125 Gaia objects and7689 total native objects, terminal RNG2235827064. Original
4dddf0 scales group count by map area and clamps to one; this profile remains
bounded to120-square maps. Each bird consumes one heading draw, starts at frame0
with a0.1265-second hold, ignores ground occupancy, and preserves eligibility.
227 original gate probes cover all53 terrain IDs and retained object centers.
All125 Gaia positions/types/facets and the terminal RNG match original replay.
Private evidence: `rms-live-selected-forest-bird18-fullstage-oracle-2026-11-14.json`,
`rms-bird-gate-checks-2026-11-14.json`, `rms-object-row-scale-4dddf0-2026-11-14.asm`.
The next unsupported row is the global grouped predator row19.


### Complete Forest tail and evidence

The final rows include scaled global Rancor groups, variable Eopie herds, the
empty wave row,100 globally scattered413 trees and four area-scaled69 fish.
Fish require cardinal contact with shore2/35 (diagonal contact fails), pass their
terrain restriction and consume three constructor draws. Their native idle delay
is the original animation hold minus the normal frame duration. Birds likewise
start with no extra idle delay; the normal frame timer already supplies that hold.

Private evidence: `rms-live-selected-forest-full23-fullstage-oracle-2026-11-14.json`,
`native-live-forest-actual-23-rows-2026-11-14/comparison.json`, and
`live-complete-forest-static-comparison-2026-11-14.json`. The full replay uses the
original object controller, constructors, real-loaded masters/headers/graphics,
retained world objects, zone/occupancy gates and persistent spacing state.
Terrain/elevation for that replay are independently matched to Windows. The
original executable and all extracted game records remain local.

### Controlled positive wave placement (2026-11-14)

A separate original-executable probe changes water terrain 1 to 22 immediately
before the selected Forest wave row. This is a controlled fixture, not an
unmodified packaged seed. The native aquatic helper matches all eight original
wave positions, animation frames, facet 7 and zero extra idle delay. Entry RNG
3803376597 becomes 4166964575, and the persistent eligibility mask is unchanged.
`tools/rms_wave_checks.h` retains these expected outputs and input rasters.
The full map terrain whitelist remains unchanged because earlier startup and
resource rows on terrain 22 have not yet been compared. Unsupported wave
quantities still fail atomically.

### Controlled smaller forage groups (2026-11-14)

The same original full-stage replay also ran with the forage59 quantity changed
from twelve to three per owner, keeping all other 23-row Forest inputs unchanged.
The native parser and shared placement helper now accept this verified quantity.
The packaged Forest test preprocesses the user's script, changes that single
quantity and compares all 220 resulting Gaia object poses in creation order,
unchanged terrain/elevation grids and final RNG 278519141. This checks the random
sequence's downstream effects, not just the six forage plants. Quantity two
remains an atomic rejection in the shared helper test. This controlled variation
does not establish another complete packaged seed or arbitrary group quantities.

The eight additional packaged seeds audited (1, 2, 3, 42, 12345, 16161, 32767,
65535) still reject at explicit profile boundaries. Seeds 16161 and 32767 now
pass the three-forage row and reach later unsupported rows. The current complete
packaged comparison remains seed 16160 only. The additional data inventory
identifies hunt units 822/1249, predators 812/1197 and explicit trees 348/349 as
next comparison targets; their original placement/constructor behavior is not
established by reading their metadata alone.

### Controlled Nerf quantities (2026-11-14)

Original full-stage replays on the verified Forest geometry, with three forage
plants per owner, now cover the packaged smaller and larger Nerf variants:

| Near herd per player | Far herd per group (two/player) | Total Gaia objects | Final RNG |
|---|---|---|---|
| 2 | 1 | 210 | 4161792159 |
| 4 | 2 | 220 | 278519141 |
| 8 | 4 | 235 | 2125502712 |

The packaged-script regression compares every resulting Gaia pose in creation
order, all Nerf animation frames, zero extra idle delay, terrain/elevation grids
and final random state. These are controlled object-stage variants, not three
new seed matches. The shared helper still rejects unverified quantities such as
three Nerfs, preserving RNG and the eligibility mask on failure.

### Controlled predator species (2026-11-14)

Original DAT master, graphics, sound and task loaders now provide runtime records
for 812, 822, 1197 and 1249. Controlled full-stage probes substitute predator 812
or 1197 for both Rancor rows in the three-forage Forest variation. Both original
runs produce 220 Gaia objects and final RNG 278519141. Their positions and random
consumption match the Rancor variation, while their animation frame duration
(0.1 seconds) and replay delay (1 second) change startup animation state.

The native parser/helper and packaged regression cover these two predator
substitutions, all resulting object poses and the eight predators' original
frames/extra idle delays through native import. The import regression caught and
fixed the old species whitelist discarding these new predators' animation state.
This does not establish arbitrary
predator quantities or alternative terrain profiles. Hunt species 822/1249 have
loaded runtime records but still need placement/constructor comparisons.

The paired global 1197 row requested by packaged seed 32767 has a separate
controlled comparison: four scaled groups of two, after the same owned/resource
prefix. The original produces 224 Gaia objects and final RNG 44224755. The
regression checks all poses plus twelve predator startup animations (four near
players and eight global), including native import. Other predator species still
accept only the verified single-object global groups. This adds an individual
row profile; seed 32767 still needs its hunt animals and explicit tree variant.

### Large hunt placement and clearance (2026-11-14)

Controlled original thirteen-row prefixes retain the selected Forest geometry,
forage3 and both stock Nerf rows, then substitute a large hunt row at distances
16..22. The local player remains1. All later elevation/connection sections remain
in the native RMS input even though they occur after OBJECTS in the source.

| Unit | Placement per player | Gaia objects | Final RNG |
|---|---|---|---|
| 822 | loose group of2 | 79 | 1777230500 |
| 822 | loose group of4 | 83 | 1427887360 |
| 1249 | one ungrouped object | 77 | 3550983994 |
| 1249 | two ungrouped objects | 79 | 1585104208 |

The original rejects blocking objects in the surrounding3x3 tiles and rejects
outermost map tiles. These differ from the previously supported small animals.
Both large species consume seven constructor draws, versus eight for the small
hunting species. `tools/rms_hunt_profile_checks.h` checks terrain/elevation, every
Gaia pose, terminal RNG, animation frames/extra idle delays and native import.
The prefix still cannot continue with arbitrary additional hunt rows; the distant
35-tile profiles and the full alternate packaged sequences remain unverified.

### Distant large hunt rows (2026-11-14)

The original command handler decodes the packaged distant large-hunt request as
loose count3, variance1, one group/player, minimum35, maximum-1 and spacing5.
Controlled original thirteen-row prefixes for 822 and1249 each produce five
animals, 80 Gaia objects total and final RNG3597322543. Their differing terrain
restrictions change the positions in the second group. The original checks
passability across the full3x3 clearance footprint: checking just the centre tile
incorrectly admits animals next to impassable water. The distant fixtures catch
that error while the near-start fixtures retain neighbour and edge coverage.

The helper uses a full-map outer candidate queue for this no-maximum profile,
then applies player exclusions, connected zones, spacing and large-animal
clearance. The parser validates the complete distant profile, including explicit
variance and spacing. Both original results join the packaged-data regression
with every pose, startup animation and native import checked. This supersedes
the preceding note about the35-tile profile; arbitrary row sequences remain
unsupported.

### Alternate large hunt grouping (2026-11-14)

Two additional original prefixes verify the other grouping forms present in the
audited scripts: one ungrouped822 per player (77 Gaia objects, RNG3550983994),
and a loose pair of1249 per player (79 Gaia objects, RNG1777230500). The parser
selects the profile from the grouping command and distance; absence of the loose
command keeps the ungrouped path, which consumes no group-variance draw. The
regression now contains eight large-hunt profiles with original pose/animation
expectations and native import. Quantities and row sequences outside these
verified profiles remain rejected.

The final eight-seed audit still rejects every additional complete script. Seeds
12345 and32767 now pass their nonstandard Nerf quantities but stop at the extra
hunt rows after the existing prefix; 65535 reaches its unverified small-hunt
quantity. Seeds1/16161 also need the branch that omits Nerfs. Next integration
work must preserve those script sequences, verify small-hunt count8 and explicit
trees348/349, then repeat complete original-executable and live Windows seed
comparisons. Individual row parity is not complete-map parity.

### Small hunt quantities on selected Forest geometry (2026-11-14)

Four original thirteen-row prefixes now cover both1363 and1365 after forage3 and
the stock Nerf rows on the complete selected Forest geometry. Count4/variance1
produces seven animals (82 Gaia objects, RNG2967105290); count8/variance1 produces
sixteen (91 Gaia objects, RNG3099826770). The native comparisons check every
pose, original startup frames/idle delays, grids and native import. The combined
hunt-profile checks are now in `tools/rms_hunt_profile_checks.h`; the separate
historical row20 fixture in `tools/rms_forest_hunt_checks.h` remains intact.
These prove the terminal row profiles, not sequences that omit or reorder Nerfs.

### Explicit tree species348/349 (2026-11-14)

Original full23-row replays preserve all7554 automatic413 trees and substitute
348 or349 only in the two near-start and one global explicit-tree rows. With
forage3, both replays create110 explicit trees,220 Gaia objects total and end at
RNG278519141. The original loader confirms12 facets for348 and11 for349, each
with100 carbon instead of413's125. The native regression compares every object
pose/facet/order, grids, RNG and imported explicit-tree positions/carbon.
Existing grouped348 profiles remain separate from these mode0 rows. This does
not yet establish owned startup on automatic348/349 forest terrain18/20.

### Nerf-free small-hunt prefixes (2026-11-14)

Four original eleven-row replays omit both Nerf rows before the terminal1363 or
1365 hunt. On the same selected geometry with forage3, count4 creates eight
animals (67 Gaia, RNG2951609664); count8 creates sixteen (75 Gaia,
RNG4160012160). The existing hunt-profile regression checks all object poses,
grids, original animation startup and native import. The parser accepts these
verified prefixes and still rejects their unverified later object rows.
This is controlled sequence evidence, not a second complete packaged seed.

The rebuilt CLI still rejects all eight additional audited seeds
(1,2,3,42,12345,16161,32767,65535). Seeds1/16161 now get past the omitted-Nerf
prefix, and65535 gets past its count8 hunt; they stop at later, unverified rows.
Seeds3/42 still fail the earlier expected resource profile. No audit rejection
was converted into an approximate map.

### Automatic forest18/20 startup (2026-11-15)

Controlled original-executable replays relabel the independently verified
selected Forest21 grid to18 or20, load the actual348/349 prototypes, and run
original automatic scenery plus all23 object rows. Each creates7554 automatic
trees,10 owned starts and220 Gaia objects with forage3, ending at RNG278519141.
The native fixture swaps terrain IDs in the source and connection rules to
preserve the controlled geometry, then compares grids, all tree facets/order,
Gaia poses and imported tree positions/carbon. Forest20 uses11 tree facets;
Forest18 uses12. Owned startup and resource validation now admit these species.
This proves controlled startup on those terrains, not the terrain-generation
stages of another packaged seed or mixed-owner/civilization configurations.

### Hunt-to-predator continuation (2026-11-15)

Two original controller replays insert a1365 loose count4/variance1 hunt before
the near predator and retain all later rows. On controlled Forest18 with both
Nerf rows, the24-row sequence produces226 Gaia objects and RNG2914264210.
On controlled Forest20 without either Nerf row, the22-row sequence produces211
Gaia objects and RNG2709380116. Both retain7554 automatic trees and10 owned
starts. The regression checks all Gaia poses/order, grids, tree facets and
native tree import. The parser tracks the resource profile independently of
physical row position, allowing one hunt then predators and the stock suffix.
Additional consecutive hunt rows remain rejected pending sequence evidence.
These remain controlled sequences on relabeled selected geometry, not complete
seed1/2/16161 parity or a fresh live Windows comparison.

### Forest branch without forage (2026-11-15)

An original22-row replay omits the forage row on controlled automatic Forest18
and retains the two Nerf rows and all later resources. It creates213 Gaia
objects and ends at RNG3794078108. The native regression checks complete object
poses/order, Nerf animation frames, automatic tree facets, grids and tree import.
The parser can begin the resource profiles at the near-Nova row when forage is
absent. This targets the initial rejection seen in packaged seeds3/42; their
longer hunting sequences and complete terrain generation remain unverified.

The final eight-seed audit still rejects every additional complete map. Seed42
now reaches the longer hunt-chain guard; seed3 reaches an unverified1365
count2/variance1 row. The other six stop at additional consecutive hunts.
Rejected scripts produce no map image. Full packaged parity remains limited to
the previously verified seed16160 configuration.

### Two-Eopie hunting groups (2026-11-15)

Original terminal1365 count2/variance1 comparisons cover the selected geometry
with and without the preceding Nerf rows. With Nerfs they create four Eopies
(79 Gaia total, RNG891822066); without Nerfs they create three (62 Gaia,
RNG3061237336). Regression coverage includes all resource poses/order, original
animation frames, delays and heading, unchanged grids and native import.
This verifies the quantity that blocked seed3, not that seed's complete layout.

### Three-row hunting prefixes (2026-11-15)

Full original controlled sequences now cover1365 count4 followed by822 loose4
and1249 two singles on Forest18, and1365 count4 followed by1249 loose2 and822
one single on Forest20 without Nerfs. The original26/24-row runs retain all
later rows and produce238/219 Gaia objects, ending at RNG1393824384/2530534559.
The native fixture compares all object poses/order, grids, tree facets and
native tree import. The parser permits an initial hunt followed by at most two
large-hunt rows before predators; quantities and grouping remain validated.
This is sequence evidence on controlled geometry, not complete packaged seeds.

### Late hunting rows and distant groups (2026-11-15)

Three original complete controlled sequences extend the three-row hunt prefix:
late two-Nerf group plus distant1249 on Forest18 (242 Gaia, RNG1364577121),
late single822 plus distant822 on Forest20 without Nerfs (220 Gaia,
RNG734846818), and no late near hunt plus distant822 (219 Gaia, RNG3194867101).
Each distant group uses count3/variance1, distance35 and spacing5. The native
fixture compares all resulting Gaia poses/order, grids, automatic tree facets,
Nerf animation frames and imported tree state. The parser retains the stock
suffix after these optional rows and rejects repeated distant groups.

The eight-seed audit advances seeds2/12345 past object parsing to the startup
terrain guard. The other six still reject specific quantities or species:
1249 loose count1 near/far; late1363 count3; or global126 pairs. These are not
new complete packaged parity results; seed16160 remains the only such result.
The reported startup terrain is9 for both seeds2/12345. Explicit CLI checks
also reject a fourth prefix hunt, a second distant hunt and a near-only group
in the distant slot without writing an output image.

### Mixed Forest terrain9 (2026-11-15)

A full original23-row controlled Forest18 run replaces the selected terrain5
patches with9. It retains220 Gaia objects and RNG278519141; all Gaia poses and
Nerf frames match the control, while the terrain hash changes to3296036497.
The native source fixture swaps the same terrain IDs in generation/connection
rules and checks the resulting grid, scenery, resources and import. Startup
now permits terrain9. Seeds2/12345 advance to their next guard, terrain22;
they still do not constitute complete generated or verified packaged maps.

### Water22 startup and wave/fish occupancy (2026-11-15)

The first water22 test incorrectly assumed that relabelling a completed water1
raster commuted with the fixed water1 smoothing pass. Four shoreline tiles
contradicted that assumption. The corrected oracle executes the original
object controller on an explicitly native-supplied pre-object grid; its scope
is object startup/placement, not independent terrain-generation parity.
It produces228 Gaia objects and RNG3038787869, including eight waves with
frames1,21,46,47,34,22,1,1. The regression checks all poses/order, frames and
native animation import on that supplied geometry.

This exposed an actual occupancy bug: native waves blocked a later fish,
placing it at83.5,86.5 instead of the original86.5,86.5. Original fish can share
a wave's tile. Waves now stay out of the shared blocker list, while validation
admits water22 through the mixed Forest startup/resource path.

Packaged seeds2/12345 complete native generation, with7860/7982 objects and
RNG2364297847/3553717540 in the diagnostic audit. These outputs still require
independent full original generation comparisons. The other six audited seeds
remain rejected for the specific quantities/species described above.

A fresh read-only Windows check confirms the expected executable SHA256 and
map_seed16160. All197 static resource records (unit/owner/position) in the
original ID range match the retained original reference; mobile animals and
later-created objects were excluded. This reconfirms the old live baseline,
not either newly generated seed. The Windows game was not restarted or edited.

### Remaining Forest hunt quantities (2026-11-15)

Three original controlled thirteen-row prefixes verify loose1249 count1 near
and far, and Kaadu1363 count3. They produce respectively77/77/80 Gaia objects,
with final RNG1885517358/1126655240/2341451770. Native regressions check all
poses/order, animal frames, extra idle delay and heading against those original
records. The parser and resource validation admit these quantities, including
the late Kaadu row. The complete ASan/UBSan skirmish suite passes. These are
controlled object comparisons, not additional complete packaged-map proofs.

### Paired global Rancors (2026-11-15)

The original controlled Forest18 sequence with global126 groups of two yields
224 Gaia objects, pose hash636226797 and final RNG44224755. Native parsing,
placement and import now accept that verified group size; the full-stage
fixture checks the terrain, automatic trees, object order/poses and Nerf frames.
The eight-seed native audit now generates seeds2/3/12345; remaining rejections
include near822 count1, distant822 count6 and base12 startup. Seed3 is not yet
an independently verified complete original map.

### Live Windows seed2 raster and static placement (2026-11-15)

The unmodified reference executable restarted with map seed2, set through its
configured-map-seed field at app+0x48; that field was restored to UINT_MAX after
generation. All14,400 terrain, elevation and slope cells match the native map
exactly. FNV hashes are4035986315/3707759835/3939991058. Command Centers are at
47,17 and17,81. All202 checked static resource IDs/types/owners/positions match
the native sequence; the corresponding position hash is582877992. The new
regression passes the full ASan/UBSan skirmish suite.

This does not certify the full seed: animals had already started moving.
A separate appearance comparison found19 facet differences (18 forage59, one
tree348); startup versus later runtime changes remain under investigation.
The old seed16160 save remains available; no executable on disk was patched.

### Single near and six-animal distant Bantha groups (2026-11-15)

Original controlled prefixes verify near822 loose count1 and distant822 count6
with variance1, minimum distance35 and group spacing5. They yield77/87 Gaia
objects and final RNG1885517358/4044577126, with pose hashes880263998/660531056.
Native admission is limited to those verified near/far quantities. Regression
fixtures compare all poses, startup frames/delays/headings and native import;
the full sanitizer suite passes.

### Live Windows seeds3/12345 and simulation appearance boundary (2026-11-15)

Both additional live Windows restarts match all14,400 terrain/elevation/slope
cells. Seed3 hashes are1730168867/94274854/3441657481; seed12345 hashes are
519134464/169086623/2102275482. Their180/193 static resource identities, owners
and positions match in creation order (hashes195710362/4181115470). The native
regression now covers seeds2/3/12345 and passes ASan/UBSan. Each temporary
configured map seed was restored to UINT_MAX after generation.

The forage appearance discrepancy is a simulation boundary, not evidence of
a mismatched generation draw: original0054ef00 changes zero-HP forage59 from
state2 to3 on its first update and draws a fresh random facet, even when the
graphic stays unchanged. An original-code replay verifies this on six bushes;
a fresh Windows seed2 capture confirms state3/HP0. The controlled constructor
facets remain unchanged through the end of object placement. Do not replace
those generation fixtures with later live facets or consume the simulation
draws inside map generation. Matching later appearance still requires the
original simulation RNG initialization and update ordering; it is not claimed.

After the Bantha quantity fix, six of the eight audited seeds generate natively
(1,2,3,42,12345,16161). Seed32767 still rejects base12 startup;65535 rejects
distant1249 count6. Newly accepted seeds1/42/16161 need live comparisons.

### Base12 starts and distant1249 count6 (2026-11-15)

An original full23-row controlled Forest18 run swaps terrain6 and12. Startup,
resources and cleanup retain220 Gaia objects, pose hash3933298748 and final
RNG278519141; the final raster hash is2620373331. Native mixed Forest startup
now admits base12 with matching player-land terrain. A separate original
prefix verifies distant1249 count6 with variance1 and spacing5:87 Gaia objects,
pose hash2226817864 and RNG4044577126. Both retain strict existing prototype
and other startup validation.

Live seed32767 independently matches every terrain/elevation/slope cell after
this startup change (hashes1119165674/3881025133/4054086905). Seed65535 also
generates natively. All eight audit seeds now generate, although live proof
remains scoped to the captured grids and static objects.

## Additional Forest quantities and live seeds: 2026-11-15

Controlled original 13-row prefixes independently verify ungrouped Bantha822
count2, loose hunt1249 count4, and Kaadu1363 count2. Each uses the original
16160 geometry, forage3, both Nerf rows, and actual executable factories.
The fixtures compare all preceding Gaia positions/facets/order, final RNG,
and terminal animal frames, idle delays and headings through native import.

| Terminal row | Final RNG | Gaia pose/facet FNV | Terminal animals |
|---|---:|---:|---:|
| Ungrouped822 count2 | 1585104208 | 3911607922 | 4 |
| Loose1249 count4 | 1427887360 | 99082249 | 8 |
| Kaadu1363 count2 | 891822066 | 1187128642 | 4 |

Private evidence is `rms-controlled-{bantha-ungrouped-two,near1249-four,kaadu-two}-fullstage-oracle-2026-11-15.json`.
Live Windows evidence additionally covers seeds1,32767,65535, using the same
read-only raster/object readers and seed guards as the earlier comparisons.
No later live facet is treated as a constructor reference. The broader seeds0–31
audit found 18 supported seeds before these quantity fixes; that audit is coverage
of native generation, not independent parity evidence. Remaining rejections include
predator quantities, terrain4 and other hunting-row combinations.

## Predator pairs and distant single Bantha: 2026-11-15

An independent full23-row original replay verifies global812 pairs:224 Gaia
objects, final RNG44224755, pose/facet FNV3286888937. All12 predator frames and
idle delays match the existing1197 pair fixture, now checked for812 as well.
A controlled13-row distant822 count1 replay yields77 Gaia objects, final
RNG1126655240 and pose/facet FNV3564246435. It retains group variance and
constructor RNG, including the original's two resulting animals.

Private evidence: `rms-controlled-predator812-pairs-fullstage-oracle-2026-11-14.json`
(the inherited date in this filename is historical; this replay ran November15),
and `rms-controlled-far822-one-fullstage-oracle-2026-11-15.json`.
Live seeds42 and16161 also match all terrain/elevation/slope bytes and respectively
172 and178 static resources. The temporary in-memory map-seed override was
restored to UINT_MAX after the eight-seed comparison; no executable was patched.

## Terrain4 and omitted early herds: 2026-11-15

The original controller replay accepts the Forest grid with terrain1 replaced
by4, retaining forest18 and its348 trees. The216 Gaia objects, final
RNG2887979497 and pose/facet FNV2551677122 differ from water1 because fish
are no longer placed there. The fixture checks native terrain FNV2438347840,
all object poses/order and unchanged Nerf animation FNV513271022. This
controlled object replay alone does not establish terrain4 generation parity.

A separate original21-row replay omits both early Nerf rows and goes directly
to near812 predators. All later rows execute:203 Gaia objects, final
RNG1423244924, pose/facet FNV1233270215. The native fixture additionally
checks all eight predator frames/delays and their import into the game.
The parser enables precisely the observed812 transition; other unverified
no-herd species sequences remain rejected.

Private evidence: `rms-controlled-forest18-terrain4-native-input-fullstage-oracle-2026-11-15.json`
and `rms-controlled-predator812-no-herds-fullstage-oracle-2026-11-14.json`
(the latter retains its template's historical date; replay performed November15).

The initial synthetic terrain4 experiment relabelled an already generated water1
grid. Four shoreline cells differ from generating the modified RMS itself; it is
retained separately with terrain FNV85196936. The committed fixture uses a second
original object-stage replay on the native pre-object grid (restoring the local
Command Center's16 foundation cells to their saved original terrain). It reproduces
the same object poses/RNG and terrain FNV2438347840. Independently, live packaged
seed13 validates terrain4 generation against Windows, and seed19 validates the
no-early-herd branch. Both match all three grids and their static resource records.

The expanded native audit now accepts all256 seeds0–255 under the stated Tiny
Forest/two-Empire configuration. This is a generation coverage result; only the
independently compared seeds and controlled branches constitute parity evidence.

## Full live automatic scenery and distributed seed audit: 2026-11-15

The read-only Windows object reader now batches its memory reads in C# rather
than making thousands of PowerShell calls. It verifies the executable hash, image
base, table bound and each object ID before serializing records. It made no game
or system changes. Every automatic tree matches native identity, owner, creation
order, position and sprite facet in three fresh live maps:

| Seed | Tree type | Trees | Live pose/facet FNV |
|---|---:|---:|---:|
| 19 | 348 | 7622 | 3968719120 |
| 32767 | 349 | 7687 | 1594315501 |
| 65535 | 413 | 7639 | 1630944130 |

The six stationary starting objects also match in each capture. Three AI workers
and the AI scout have already moved or changed jobs, so these captures do not
certify their original startup pose. The committed fixture checks the full tree
hashes independently of the static-resource hashes. Private evidence is
`live-seed{19,32767,65535}-full-scenery-comparison-2026-11-15.json` and the complete
original object snapshots beside it. The seed override was restored after capture.

Consecutive seeds0–255 all generate, but a reproducible Python Random(0x53475742)
sample of256 unsigned32-bit seeds initially generated189. The remaining67 expose
domesticated Bantha833, Ronto1364, explicit411 trees, and1197 predators without early herds.
These are unsupported branches, not certified mismatches. The distributed audit
is retained as `forest-spread256seed-audit-2026-11-15.json`.

A further original21-row replay verifies1197 with both early herds omitted:
203 Gaia objects, final RNG1423244924, pose/facet FNV639490319. Its eight predator
frames/delays equal the independently checked812 no-herd sequence. Evidence is
`rms-controlled-predator1197-no-herds-fullstage-oracle-2026-11-14.json` (template
filename date retained; execution on November15).

## Explicit411 trees and forest10: 2026-11-15

Actual original411 masters/graphics verify near, distant and global explicit
tree rows on forest18 and forest10. Each complete23-row replay creates220 Gaia
objects, ending at RNG278519141 with Gaia pose/facet FNV2615402066. The forest10
raster hash is1196292149; a separate original automatic-scenery capture retains
all7554 records before starting objects. The native fixture checks its full hash
as well as complete object placement and game import. Tree411 uses restriction4,
graphic5292,12 angles and100 carbon, distinct from413's restriction11/125 carbon.

Private evidence: `rms-controlled-forest{18,10}-explicit411-fullstage-oracle-2026-11-15.json`
and `rms-controlled-forest10-scenery-records-2026-11-15.json`. The forest18 replay's
extra tree-gate diagnostics use348 as a comparison prototype; only its actual411
controller/factory output is used for the411 fixture.

Distributed seed1409540336 now matches live Windows on all terrain/elevation/slope
cells, every static resource identity/position, and all7689 automatic trees including
facets (FNV3285574391). Its script omits both forage and early herds and uses1197
near predators with812 global predators. This is independent live coverage of the
combined optional-row path, beyond the controlled isolated1197 replay.

## Ground41 startup and a live forest10 map: 2026-11-15

The original controlled23-row replay with ground41/player lands41 and forest10
retains220 Gaia objects, RNG278519141 and pose/facet FNV2615402066; its terrain
FNV is415015038. Native admission is limited to the same verified120-square,
two-Empire worker/scout profile. Other startup configurations remain guarded.
Evidence: `rms-controlled-forest10-base41-fullstage-oracle-2026-11-15.json`.

Fresh live packaged seed2912922832 independently matches all14400 terrain,
elevation and slope cells,172 static resources including explicit411 trees,
and all7691 automatic411 trees including facets (FNV3170254571). The helper
and fixture static-resource filters now include411. The live script omits
forage and early herds; later optional hunts are absent too. This validates
its full generated geometry/static placement, not the AI's later unit movements.

## Domesticated Bantha833 herds: 2026-11-15

Original full23-row controller replays replace both early Nerf rows with833,
using its actual original master, unit header, graphics and sounds. This species
has radius/clearance0.35, restriction19,11 animation frames and training sound615;
the native validator retains those distinctions. All following rows execute.

| Near/far quantity | Gaia objects | Final RNG | Pose/facet FNV | Herd-frame FNV |
|---|---:|---:|---:|---:|
| 2/1 | 210 | 4161792159 | 2122489821 | 1095685733 |
| 4/2 | 220 | 278519141 | 2149940932 | 1248656011 |
| 8/4 | 235 | 2125502712 | 2865837869 | 3128446147 |

All8/16/32 Banthas respectively retain zero extra idle delay. The native fixtures
check full object counts/order/poses, RNG, every herd frame, and imported Bantha
identity, position and animation. Evidence is `rms-controlled-forest18-bantha833{,-half,-double}-fullstage-oracle-2026-11-15.json`.
Later optional833 rows and mixed Ronto chains require additional comparisons.

## Ronto1364 placement and constructor: 2026-11-15

Eight original13-row prefix replays use actual1364 master/header/graphics/sound
records, with forage3 and both Nerf rows before the terminal Ronto row. Unlike
822/1249, its collision radius and clearance are0.3; it does not require the
entire surrounding3×3 tile footprint. Native placement now consults validated
clearance for that rejection test. The prototype retains restriction19,8 frames,
0.12-second duration,0.5-second replay delay,400 food and training sound624.

| Row | Requested per group | Rontos created | Final RNG | Full Gaia pose/facet FNV |
|---|---:|---:|---:|---:|
| Loose near | 2 | 4 | 3957987938 | 3952837900 |
| Loose near | 1 | 2 | 261303900 | 3832532001 |
| Loose near | 4 | 8 | 426697310 | 2164337889 |
| Loose far | 1 | 2 | 1126655240 | 98383283 |
| Loose far | 3 | 5 | 3597322543 | 2006571828 |
| Loose far | 6 | 12 | 4044577126 | 2025509104 |
| Ungrouped near | 1 | 2 | 3550983994 | 492535568 |
| Ungrouped near | 2 | 4 | 1585104208 | 863600152 |

The fixture also verifies each Ronto's frame, extra idle delay and heading, then
checks native game import. These are isolated terminal-row comparisons; later
Ronto chains still need full-script/live coverage. Evidence files are
`rms-controlled-ronto1364-{two,near-quantities,far-quantities,ungrouped}-fullstage-oracle-2026-11-15.json`.

## Late domesticated Bantha row: 2026-11-15

The original23-row controller replay also replaces the late Eopie row with
833 count2 near each player, after global predators and before waves/trees/fish.
With both early833 rows retained it creates219 Gaia objects, including20 Banthas,
ending at RNG3202634963. Full Gaia pose/facet FNV is3606605597 and all20 herd
frames hash to210905748. The fixture preserves subsequent placement and verifies
native import. Evidence: `rms-controlled-forest18-bantha833-late-fullstage-oracle-2026-11-15.json`.

Before enabling this row, the same distributed256-seed audit improved from189
to211 after Bantha support and239 after Ronto support. Its remaining17 failures
were late833 rows, retained in `forest-spread256seed-after-ronto1364-2026-11-15.json`.
These counts measure accepted generation; independent comparisons are listed above.

## Combined512-seed audit and mixed live branches: 2026-11-15

All512 inputs (consecutive0–255 plus the fixed distributed256-seed sample) now
generate successfully using the current native exporter. This is acceptance
coverage, not512 independent original comparisons. The retained audit is
`forest-combined512seed-after-late-bantha833-2026-11-15.json`.

Three additional live Windows maps independently match all terrain/elevation/slope
bytes, all static resources, and every automatic tree including facets:

| Seed | Combination | Automatic trees | Tree pose/facet FNV |
|---|---|---:|---:|
| 2666028048 | Early833 herds, Kaadu/Ronto chain, far822 | 7353 | 520122316 |
| 2766341764 | No early herds, late833 | 7551 | 1939473913 |
| 3878309407 | Kaadu/Ronto chain and distant Ronto | 7690 | 608848445 |

These full-script comparisons include forest10/ground41 and retain the same
mobile-AI limitation as earlier live captures. Evidence is the matching
`live-seed*-comparison-2026-11-15.json`, `*-full-scenery-comparison-*` and raw
Windows object/raster snapshots in the private reference directory.

### Two Gungan Forest owners (2026-11-15)

A controlled original-executable replay now covers both owners using civilization2,
including Gungan scout552 and foundation terrain4. On the existing seed16160
Forest geometry with forage3 and predator 812 substitutions, all10 owned objects
and220 Gaia objects match creation order, coordinates and facets. Final RNG is
278519141; terrain FNV is1056424125, owned-pose FNV613198960 and Gaia-pose
FNV1670957952. The existing generator needed only its verified-profile guard
extended to the two-Gungan case; shared placement logic already matched.
Native import also checks all10 starting identities, owners and positions.

Private evidence: `rms-controlled-gungan2-forest-fullstage-oracle-2026-11-14.json`
(replayed November15; filename inherited from its harness). This first replay is controlled object-stage evidence.
At that checkpoint, civilization pairs beyond Empire/Gungans and other map sizes
remained outside this Forest profile; later same-civilization coverage is recorded below. The512-seed acceptance audit and15 live comparisons above
used two Empire owners.

A subsequent live Windows two-Gungan startup at seed16160 also matches all14400
cells of terrain, elevation and slopes (FNV1056424125/908132044/458332910),
all197 static object identities/positions/order (FNV163032056), and all7554
automatic trees including facets (FNV2138192714). Moving AI workers/scout and
first-tick forage facets are excluded from static startup claims. Evidence is
`gungan-live-seed16160-comparison-2026-11-15.json` and its full-scenery companion.
The temporary seed override was restored to the original unset value.

Both mixed Empire/Gungan orders also match controlled original23-row replays:
terrain FNV3348257725 for1/2 and1056424125 for2/1; owned-pose FNV3019737774
and888513054 respectively. Both retain220 Gaia objects, Gaia-pose FNV1670957952
and final RNG278519141. Fixtures also verify Gungan scout animation frame7 and
normalized initial hold times, including native import. Private evidence:
`rms-controlled-mixed-gungan-forest-fullstage-oracle-2026-11-14.json` (replayed15th).

The same512 native-generation seed cases also complete for two Gungan owners
(`forest-combined512seed-gungan-2026-11-15.json`). This is an acceptance audit,
not512 independent original-engine comparisons.

### Remaining same-civilization Forest pairs

Original23-row object-controller replays also match each same-civilization pair
for civilizations3 through8. Every case matches the complete terrain raster,
all10 owned poses and all220 Gaia poses, including creation order and facets.
Civilization4 changes the scout RNG consumption: final state1059939153 and Gaia
pose hash2499735454; the others retain278519141 and1670957952. Civilization6
uses foundation terrain6 (terrain hash1487786509). The remaining foundations
retain terrain hash3348257725. Regression fixtures verify scout animation and
hold normalization plus native import for each pair.

Private evidence: `rms-controlled-six-civs-forest-fullstage-oracle-2026-11-14.json`
(replayed November15). These six cases are controlled original-executable
comparisons, not live Windows startup captures. All eight same-civilization pairs
are now accepted in the verified Tiny Forest profile; mixed pairs remain limited
to Empire/Gungans. Other sizes, settings, maps and simulation parity are not proven.

The subsequent live Windows two-Wookiee seed16160 map matches all terrain,
elevation and slope cells (1487786509/908132044/458332910), all197 static placements
(hash163032056), and all7554 automatic tree positions/facets (hash2138192714).
Evidence: `wookiee-live-seed16160-comparison-2026-11-15.json` and full-scenery
companion. The seed override was restored; four moved AI owned objects and
first-tick forage facets are treated separately from startup comparisons.

### Mixed foundation/scout coverage and live Naboo check

Controlled original replays now cover every two-owner order among Empire(1),
Gungans(2), Royal Naboo(4) and Wookiees(6), plus the other four same-civilization
pairs:20 pairings total. All match the full terrain raster, starting-object and
Gaia creation order/poses, final RNG, and scout initial frames/hold times.
The regression table retains per-case animation values because changing the
first scout's sequence changes the second scout's random state. Other mixed
civilization pairs remain outside this verified profile.

Evidence adds `rms-controlled-mixed-scouts-forest-fullstage-oracle-2026-11-14.json`
and `rms-controlled-mixed-foundations-forest-fullstage-oracle-2026-11-14.json`,
both replayed November15. The original Empire/Empire fixture supplies the20th
case;19 additional cases exercise native import.

Live Windows two-Royal-Naboo seed16160 independently matches terrain/elevation/
slopes (3348257725/908132044/458332910), all197 static placements (hash3153695046),
and7554 trees including orientation (hash2138192714). This correctly differs
from the Empire/Gungan/Wookiee static placement hash. Evidence:
`naboo-live-seed16160-comparison-2026-11-15.json` and its full-scenery companion.
The temporary seed override was restored after capture.

### Player-land borders

The integrated importer now accepts bounded left/right/top/bottom borders on
`create_player_lands`. Original player-placement results match translating the
existing routine into the border rectangle:190 original fixed/random fixtures
match centers and final RNG. Another42 degenerate fixtures have insufficient
room for the base radius and remain rejected by the native bounded helper.

Sixteen original full geometry runs combine asymmetric20/5/30/10-percent player
borders with PL/LP/PLL/LPL land ordering, both placement modes, two seeds, terrain
painting and connections. Native terrain bytes, final RNG, all land centers and
ownership metadata match. Invalid/empty rectangles fail without changing RNG or
leaving partial output. Bordered owned-object startup remains explicitly gated;
this change does not make another packaged map fully supported.

Private evidence: `rms-bordered-fixed-player-starts-oracle-2026-11-15.json`,
`rms-bordered-random-player-starts-oracle-2026-11-15.json` and
`rms-bordered-mixed-geometry-oracle-2026-11-15.json`.

A fresh46-resource/three-seed audit with Tiny/FIXED/DEFAULT inputs accepts only
Forest (3/138 attempts). Remaining failures include player zones, additional
resource rows, mixed owned-land startup and parser branches. This is native
acceptance evidence, not original-map parity; the input defines are independently
confirmed for Forest only. Results remain in
`rms-packaged-fixed-default-audit-2026-11-15.json` (before this border change).

### Explicit player-land zones

The importer now preserves explicit `zone` values on player lands instead of
rejecting them or overwriting them with owner IDs. Eighteen original full geometry
comparisons cover zone2 and zone-10 (internal zero), player/neutral land order,
fixed/random starts, terrain painting and connections. Terrain bytes, final RNG,
centers and ownership metadata match. Out-of-range zones fail atomically.
Owned-object startup with explicit player zones remains gated pending its own
comparison. Evidence: `rms-zoned-mixed-geometry-oracle-2026-11-15.json` and
`rms-zerozone-mixed-geometry-oracle-2026-11-15.json`.

### Team-based player-land zones

`set_zone_by_team` now uses the original directional rule: for each player, find
the first earlier player whose relation to that player is allied; use that earlier
player's index plus one, or the current player's index plus one if none qualifies.
It neither compacts the zone numbers nor inherits an earlier player's assigned
zone. The existing connection-team numbering therefore cannot be reused.

Evidence combines 32 original parser cases over 1..8 players with 32 original full
geometry cases, including four-player allied pairs and both directions of
asymmetric diplomacy. Native terrain, final RNG, centers and land ownership match.
The directive takes no argument and consumes no RNG. Explicit numeric zones and
team zones obey their source order. Owned startup with either override remains
gated. Random-zone timing is covered in the following section.

Private evidence: `rms-teamzone-parser-oracle-2026-11-15.json`,
`rms-teamzone-mixed-geometry-oracle-2026-11-15.json`,
`rms-teamzone-four-geometry-oracle-2026-11-15.json`. Ghidra handler0x4e2c40
case0x1d corroborates the rule, retained as
`rms-player-zone-handler-ghidra-2026-11-15.json`, evidence
`ev_830e5a531f99f1c3a87bb24ae20dfbb38ab2742af75b931276cce6f6a139a2e1`.


### Random land zones and interleaved script RNG

`set_zone_randomly` consumes one original CRT draw per selected land, assigning
`floor(draw * playerCount / 32767) + 2`. Neutral lands use the same player-count
multiplier. These draws occur during command dispatch, before subsequent script
random choices, and still occur if a later zone directive replaces their result.

The preprocessor now lets the map importer consume command RNG as active tokens
are emitted. The importer retains those zone values for land parsing. Inactive
branches consume nothing; failed map generation preserves the caller's RNG.
Existing preprocessing callers retain their previous behavior without a visitor.

Evidence includes 112 executions of the original dispatcher and land handler
(one to eight players, player/neutral lands, seven seeds), checking zone bytes,
RNG state and the following `start_random` roll. Twenty-four geometry cases cover
player-only, neutral-only and both kinds of random zones. Eight additional
composed cases execute the original subsequent random roll, select the radius
using the previously verified inclusive 50-percent threshold, then execute the
original finalizer and geometry scheduler. These test command/branch interleaving;
they do not execute the original file tokenizer. Native terrain bytes, final RNG,
land centers and ownership match all 32 geometry cases.

Private evidence: `rms-randomzone-dispatch-oracle-2026-11-15.json`,
`rms-randomzone-mixed-geometry-oracle-2026-11-15.json`, the corresponding
`randomzone2` / `randomzone3` files, and
`rms-randomzone-branch-geometry-oracle-2026-11-15.json`.
Owned player starts with zone overrides remain gated until object-stage comparison.


### Live Forest comparison for every original civilization

The seed-16160 Tiny/FIXED/DEFAULT Forest case now has live Windows comparisons
for all eight same-civilization pairs. The additional Rebel Alliance, Trade
Federation, Republic and Confederacy runs match every terrain, elevation and
slope byte, all 7,554 automatic tree positions/facets, and all 197 stationary
resource positions/order. Their terrain/elevation/slope hashes are
3348257725 / 908132044 / 458332910; automatic tree pose hash is 2138192714.
Earlier Gungan and Wookiee comparisons retain their different local foundation
terrain hashes; Naboo retains its different later resource placement.

Captures occur after simulation begins. The AI's three workers and scout have
already changed position/activity, and forage facets change on the first update.
These live runs therefore corroborate raster/static placement, not moving-unit
startup poses or post-startup simulation RNG. Controlled original startup replays
cover initial worker/scout placement and animation separately. The temporary
Windows seed override was restored to 4294967295 after capture.

Private evidence uses the `rebel`, `trade`, `republic` and `confederacy` prefixes:
`<prefix>-live-seed16160-comparison-2026-11-15.json` and
`<prefix>-live-seed16160-full-scenery-comparison-2026-11-15.json`.

A fresh production-CLI audit evaluates raw packaged RMS, including zone/branch
RNG interleaving, over 46 resources and three seeds. Only Forest passes (3/138).
Zone and border parsing now advance affected resources to later unsupported
resource-row/startup cases; this does not establish additional playable maps.
Input settings remain independently confirmed only for Forest. Results:
`rms-packaged-zone-integration-audit-2026-11-15.json`.


Four live mixed-civilization runs also match at seed 16160: Empire/Naboo,
Naboo/Empire, Republic/Confederacy and Confederacy/Republic. All three grids,
7,554 tree poses/facets and 197 stationary resource records match. The two Naboo
mixtures have stationary-resource pose hash 2934879652; the Clone Campaigns
Republic/Confederacy mixtures have 163032056. This checks actual poses rather
than inferring equivalence from a converged final RNG state. The same moving-unit
and first-update forage-facet limitations apply. Private capture filenames use
`empire-naboo`, `naboo-empire`, `republic-confederacy` and
`confederacy-republic` with the comparison suffixes above. The reference game was
left paused and its default seed setting restored; remote sessions were closed.


### All 64 ordered civilization pairs on controlled Forest startup

The remaining 44 ordered pairs pass original-executable replay, extending the
previous 20-pair coverage to the complete 8×8 matrix. The importer no longer
rejects an otherwise supported two-player Forest start because its civilizations
are mixed. The original 1..8 civilization bounds and other map/startup gates remain.

The controlled input is seed-16160 Forest geometry with three forage objects per
player and predator 812 substitutions. Each comparison checks all terrain bytes,
7,554 automatic tree poses/facets, ten owned objects, all 220 later Gaia objects,
final RNG, and both scouts' initial frames/holds. Static Naboo scout sprites have
no dynamic hold field; their native extra delay is zero. These are object-stage
replays on previously verified geometry, not 64 executions of the original RMS
file loader or 64 full gameplay comparisons. Stock live-map comparisons above
provide separate evidence for all eight same-civilization pairs and four mixtures.

The new regression fixtures retain independent original terrain/pose hashes,
RNG states and scout animation values, and exercise native game import. Private
per-pair originals are `rms-pair-A-B-forest-fullstage-oracle-2026-11-15.json`;
`rms-remaining-pairs-native-comparison-2026-11-15.json` records all 44 successful
full-array/object comparisons. The replay's inherited method string describes
an older 17-row boundary; these runs execute all 23 controller rows, as recorded
in their row snapshots and creation logs.

The trace harness now hooks specific entries and observed return addresses
instead of every controller instruction. Complete evidence for baseline pair 1/3
is identical before and after that change; subsequent runs take about 19–24 seconds
instead of roughly 90 seconds. Original instructions and emulated behavior are unchanged.
Evidence: `rms-pair-tracing-optimization-2026-11-15.json`.


### Cliff path stage: original-executable comparison

`planRmsCliffs` matches 90 controlled original-generator cases for ordered map
segment calls and final RNG. Coverage includes flat ground, all seven excluded
terrain IDs, uneven heights, protected starts, curl and spacing, zero-count and
short-length stages, map dimensions not divisible by three, and seeds forcing
32767 at the bucket, initial-direction and curl draws. Sanitized checks also
verify invalid inputs and excessive work leave caller output/RNG unchanged.

The implementation preserves the original two-pass 100-bucket shuffle, reversed
path emission, initial zero-length segment, and the direction helper's unusual
period-three wrapping outside 0..3. On square maps, the original bottom-bound
clearing bug only touches unused coarse-grid rows; native clearing stays within
the logical grid. Rectangular maps are not accepted by this helper.

This is a **path-stage boundary**, not newly playable cliff maps. The original
map virtual+0x20 was replaced by an inert segment recorder in these fixtures.
The real map vtable is 0x66759c: line callback 0x5cbbc0 delegates to 0x493300,
which calls point callback 0x5cba10 and topology worker 0x5cb4b0. Object creator
0x5cb1b0 consumes RNG when an alternate graphic exists, before calling Gaia's
object factory. Those effects must be interleaved with path generation before
integrating the stage into `generateRmsMap`; replaying all paths afterward would
not preserve the original random sequence. Production cliff maps remain gated.

The private oracle is `rms-cliff-path-oracle-2026-11-15.json`, produced by
`rms-cliff-path-probe-2026-11-15.py` plus the build-directory extension probe.
The executable SHA-256 is
`c01d78a039514211a845b41338c6f342e0d9c9b3396c8ff558f05d00ae67420d`.
Generator addresses: 0x4d76b0, initialization 0x4d7700, walk 0x4d79c0,
direction 0x4d7c70 and spacing 0x4d7d50. No binary modification is involved.

A separate private diagnostic skips explicit object blocks while retaining RNG
preprocessing to locate earlier blockers across 46 packaged resources and three
seeds. Its successful geometry-only runs are **not original comparisons or full
map support**. Many other resources stop at cliff generation; elevation/scenery
and connection/forest combinations remain additional blockers. Evidence:
`rms-geometry-only-audit-2026-11-15.json`.

Cliff graphic selection now has a separate verified helper. The original map
constructor registers 20 supported E/S/W/N edge patterns with unit IDs 264–272,
facets and half-tile offsets. Four straight patterns have alternate facets;
only those patterns consume a selection draw, choosing the alternate above
16383. `selectRmsCliffArt` matches 486 original selection cases (all 81 ternary
edge patterns × six seeds, including draws 16383, 16384 and 32767). Unsupported
patterns leave output and RNG unchanged. The original game's Gaia construction
and game-event calls were recorded without effects; their behavior, topology
replacement/destruction and actual object construction still need comparison.
Private evidence: `rms-cliff-art-oracle-2026-11-15.json`.

### Cliff objects and interleaved RNG: complete stage boundary

`generateRmsCliffs` now matches 72 executions of the original cliff stage,
including real Gaia factories, type-10 constructors, destructors, map object
registration and game events. Checks cover surviving unit IDs, facets, positions,
creation ordinals (including gaps from replaced pieces), order and final RNG.
Inputs span flat/water/split-height/protected maps, eight seeds and three
count/length/curl/spacing profiles on 120×120 empty worlds. Zero spacing is
rejected: intersecting paths and pre-existing objects are outside this helper's
verified domain. It is not yet called by the packaged RMS importer.

The earlier inert-callback and graphic helpers remain independent tests. Thirty
real constructor cases for units 264–273 show no constructor draws, a static
sprite pointer, and original Gaia registration. Twelve simple connected-path
cases then match synthetic topology replays with real constructors/destructors
and events. The complete-stage comparison exposed additional behavior that those
simple paths missed: when extending an endpoint, 0x5cb340 runs for all three
non-incoming directions, even absent edges. A path that bends back near itself
can destroy/recreate neighboring straight pieces and consume extra selection
draws. The native implementation preserves that order. Seed 1 diverged at the
38th segment call before this correction; the corrected full-stage fixtures pass.

No source executable was patched. The replay configures world state directly and
models external allocation/time boundaries; it does not run the RMS file parser,
scheduler, later terrain/connection stages, or a complete live match. Native-world
import, DAT compatibility validation at integration, zero-spacing topology, and
later stages interacting with existing cliffs remain work before playable support.

Private evidence: `rms-cliff-constructor-oracle-2026-11-15.json`,
`rms-cliff-real-topology-comparison-2026-11-15.json`, the twelve
`rms-cliff-real-stage-{profile}-{seed}-oracle-2026-11-15.json` baselines, and
`rms-cliff-real-stage-expanded-oracle-2026-11-15.json` (60 additional cases).
The expanded replay also asserts all 14,400 terrain, height and slope bytes are
unchanged by cliff construction; object occupancy is recorded separately.

The settings defaults now match the original reset routine 0x4dfdf0:
count 3..9, length 5..9, curl 36, water distance 2 and cliff distance 2.
Twenty-eight executed handler cases verify direct parameter writes and no RNG:
opcodes 35..39 set count/length/curl, 40 (`min_distance_cliffs`) sets cliff
spacing, and 41 (`min_terrain_distance`) sets water exclusion. Three additional
real-stage default-setting fixtures bring the full-stage total to 75.
Evidence: `rms-cliff-parameters-oracle-2026-11-15.json` and
`rms-cliff-default-stage-oracle-2026-11-15.json`. The final Ghidra evidence bundle
and reusable snapshot are saved locally; the analysis process is closed.

### First composed cliff RMS profile and native import

The initial RMS integration accepted one explicitly bounded cliff-only profile:
120×120, base/land terrain 6 (`DIRT1`), one neutral land at 50%/50%, zero base size and
zero requested land tiles; no elevation, connections or explicit objects.
The later grass-painting extension below permits one bounded terrain-0 (`GRASS1`) row. Original cliff masters/graphics are checked. Other combinations remain
rejected, including normal packaged cliff maps. This supersedes the earlier
statement that the stage helper had no importer caller.

Nine original composed runs include the actual no-player-land setup routine
0x4e0740, scheduler 0x4d6660, land, cliff, empty terrain and empty object stages.
They cover three seeds with original defaults, explicit settings and zero cliff
counts. The native parser also tests equivalent late-section placement. It must
retain setup's permutation/offset draws even without player lands; the original
scheduler-only replay starts at a different RNG boundary. The committed fixtures
compare from script-entry RNG after accounting for actual original setup.
Source tokenization remains native; the original comparison uses resolved module
inputs rather than the original file loader.

`RmsMap::cliffs` preserves surviving creation ordinals. Native import puts these
objects before later scenery, offsets IDs by one for native ID0 reservation, and
retains replacement gaps. Asset-backed checks cover IDs, unit/player identity,
positions and the facet-facing projection. With the authored
`tools/fixtures/cliff-diagnostic.rms`, seed1 produces 29 surviving objects and
final RNG 1150416911. `swgbtool render-rms` renders those original game assets;
the private image is `cliff-diagnostic-native.png` in the external build directory.
This is a generated diagnostic scene, not a playable skirmish or visual Windows
comparison.

The 19 algorithm suites, asset-backed skirmish lifecycle/AI/player-victory tests,
and RMS CLI tests pass. The new integration evidence is
`rms-cliff-scheduler-cases-oracle-2026-11-15.json`. Next integration boundaries
are land/elevation variations, cliff interactions with later terrain/scenery and
connections, starting objects, and native collision/UI comparisons. Empty-world
stage success must not be counted as packaged-map or full-game parity.


### Cliff boundary settings and later grass painting

The composed cliff fixtures now include 24 additional original replays: path
lengths 0/1/2/3, dense cliffs with curl 0/100, spacing 39, and 999 short attempts.
Each runs under three seeds, with both ordinary and late native section order.
This gives 33 original composed inputs and 66 native parser-order checks.
Even attempts producing no objects retain the original random draws.

The importer additionally permits one terrain-0 row painted over base 6 after
cliffs, without player-start avoidance or custom height bounds. Nine composed
original replays cover 30/2000/8000 requested tiles, 1/3/20 clumps, spacing 0/1/2,
clumping 0/10/20 and flat-only on/off. Checks compare every terrain tile via an
ordered hash, surviving cliff unit/facet/coordinates/creation IDs, final RNG and
absence of later scenery. Other terrain types, multiple rows, elevation,
connections and owned starts remain gated for cliff maps.

The first exploratory reference row accidentally selected terrain 3: resolved
row offset +8 is the terrain ID, not offset +4. Those expectations were discarded;
the corrected oracle asserts that only terrain 0/6 is present. This illustrates
why matching RNG and object counts alone does not establish map equivalence.

Private evidence: `rms-cliff-scheduler-boundaries-oracle-2026-11-15.json` and
`rms-cliff-terrain-cases-oracle-2026-11-15.json`, from the same original executable
and configured-world/scheduler boundary as above. This is no additional packaged
map claim and does not establish runtime cliff collision or live Windows visuals.


### Elevation before cliff placement

Cliff import now also accepts one level-1 elevation row on the same neutral
120×120 DIRT1 profile, with no terrain-painting row. The cliff stage receives
the generated height bytes rather than an assumed zero-height raster. Other
levels, empty elevation sections and combined elevation/terrain painting remain
gated pending composed comparisons.

Nine original configured-world replays run setup, land, elevation 0x4d9950,
cliffs, empty terrain and empty objects through the actual scheduler. They cover
400/1000/8000 requested elevation tiles and 8/2/30 clumps under three seeds.
Native tests compare every height and slope byte via ordered hashes, all surviving
cliff records and final RNG. Both section orders are tested, since writing the
cliff section first must not move its execution before elevation.

Private evidence: `rms-cliff-elevation-cases-oracle-2026-11-15.json`. The boundary
remains configured original modules with original constructors and modeled CRT
allocation/time, not original RMS file loading or a live Windows screenshot.

The 8000-tile/30-clump seed-1 import checks the original object-Z values against
native rendering heights in surviving-ID order: 24 cliffs at height 1 and 23 at
height 0. The headless render contains 47 objects with final RNG 2269132341;
`cliff-elevated-native.png` is retained in the external build directory. This
checks height placement, not visual equality to an original Windows frame.


### Combined elevation, cliffs and grass painting

The one-level elevation and single grass-0 terrain row can now be combined on
the same bounded neutral-land profile. This supersedes the combination rejection
above. Twenty-seven original replays cross all three elevation profiles with all
three grass-painting profiles and three seeds. Both native section orders match
the original scheduler's fixed elevation → cliff → terrain order.

The checks cover terrain, height and slope arrays, surviving cliff records and
final RNG. Original terrain painting is also asserted to preserve the preceding
height/slope arrays. The reference row layout remains explicit: terrain ID at
+8, not +4. Local evidence is `rms-cliff-composed-cases-oracle-2026-11-15.json`.
Forests, connections, owned starts and multiple elevation levels still require
further composed evidence; no additional packaged map is claimed.


### Multiple elevation levels before cliffs

One terrain-6 elevation block with levels 1–7 is now accepted before cliffs on the
same neutral-land profile. Multiple elevation blocks remain rejected. Painting a
later grass row is currently verified only with level 1, so higher-level plus
terrain-painting combinations remain gated.

Twenty-seven additional original replays cover levels 2/3/7, all three elevation
size/clump profiles and three seeds. The native checks retain both section orders
and compare full height/slope hashes, surviving cliff records and final RNG.
The level-7, 8000-tile, 30-clump seed-1 case has 33 surviving cliffs with final RNG
2215531909: 16 at height 0, 9 at height 2 and 8 at height 7. Native import checks
original creation IDs/positions and rendering-height hashes at these objects.

Evidence: `rms-cliff-multilevel-cases-oracle-2026-11-15.json`. Original setup,
scheduler, elevation and cliff callbacks run under the same configured-world
boundary as the earlier fixtures. These are authored diagnostics, not packaged
maps or proof of full engine/rendering equivalence.


### Cliff collision during automatic forest placement

A flat terrain-21 (`TIMBERG`, unit 413) row is now accepted after cliffs on the
bounded neutral DIRT1 profile. Elevation plus this forest row remains rejected.
Six original runs cover 2000/8000 requested forest tiles and three seeds. The
native pipeline matches terrain, every surviving cliff/tree record, creation
IDs and final RNG under ordinary and late section ordering.

The original rejects 16/67/50 centered trees in the smaller cases and 104/145/115
in the larger cases. Those rejected placements consume no appearance draw and
allocate no object ID. The native pipeline previously ignored existing cliffs
when generating automatic scenery. It now supplies an occupied-tile mask to the
shared scenery pass, rasterized from verified original cliff collision sizes.
Touching edges do not overlap. Clearance sizes are not interchangeable: that
model rejects up to 57 extra trees in these fixtures.

REA/Ghidra analysis of original 0x48e180 confirms strict X/Y collision-box overlap
and return code 6. The cliff masters are class 22, collision height 0.1, with
positive X/Y sizes and no can-be-built-on flag. Native metadata guards now check
those properties and the original obstruction fields before using the mask.
The shared scenery pass validates mask dimensions and skips occupied cells
before drawing a facet. Calls without a mask retain their previous behavior.

The configured object module must have auto-scenery byte +0x1ddf set to 1;
without it, original 0x4ddd40 intentionally skips the forest scan. The first
exploratory forest run exposed that missing harness setting. Earlier dirt-only
cliff fixtures had this scan disabled; three new original runs with it enabled
confirm unchanged objects and RNG on DIRT1. This distinction remains part of the
reference boundary, rather than treating configured modules as original file loading.

Private evidence: `rms-cliff-forest-cases-oracle-2026-11-15.json`,
`rms-cliff-forest-collision-comparison-2026-11-15.json`,
`rms-cliff-auto-empty-cases-oracle-2026-11-15.json` and
`rms-cliff-collision-ghidra-evidence-2026-11-15.json`. The seed-1 smaller forest
imports 29 cliffs and 2036 trees, final RNG 1567879473, with original replacement
ID gaps preserved. No packaged-map, live Windows visual or runtime pathfinding
parity claim follows from this startup comparison.


App integration exposed an existing coordinate normalization: `Assets::init`
swaps footprint X/Y for native world axes, whereas RMS retains the original
raster axes. `DatFile::footprintAxesSwapped` now records that conversion and resets
on a successful raw reload. RMS cliff validation and the occupancy mask read the
original axes explicitly. The algorithm fixtures exercise both raw and normalized
DAT representations; accepting either shape without recording its orientation
would silently transpose narrow cliff footprints. Runtime movement/collision
orientation remains a separate comparison boundary from this startup mask.


### Cliff collisions with automatic forest types 18 and 20

The same flat cliff/forest profile now accepts terrain 18 (unit 348) and terrain
20 (unit 349). Twelve additional original configured-world runs cover both forest
sizes and three seeds for each type, with real loaded masters and graphics.
Their collision exclusions, creation IDs and RNG agree with terrain 21, while
unit 349 uses 11 appearance angles rather than 12. Fixtures compare the original
unit IDs and facet values independently for each terrain type, under both native
section orders and both raw/normalized footprint representations.

Native import tests cover all three tree types, including the original 11/12-angle
facet-to-facing projection and IDs after rejected placements. Evidence is retained
in `rms-cliff-forest-types-cases-oracle-2026-11-15.json`. This extends the bounded
cliff diagnostic profile; it does not claim new packaged-map or live pathfinding
parity. Forests combined with elevation remain gated.


### Cliff protection follows explicit neutral land positions

The bounded cliff profile now permits any explicit neutral land position, still
with one terrain-6 land, zero base size/target tiles and the existing stage gates.
The cliff exclusion follows that resolved position with radius 15 rather than
using a fixed map center. Randomly placed neutral lands remain rejected.

Forty-eight original composed runs cover all four corners, off-center positions,
plain DIRT1, grass painting, forest types 18/20/21 and level-3 elevation. They
compare all objects, terrain, heights, slopes and final RNG under both native
section orders and both raw/normalized DAT representations.

Six additional runs execute original finalizer 0x4dfe90, including its virtual
0x4e0740 setup call, before the scheduler. They confirm the resolved protection
triples and identical outputs to the configured-module cases. The finalizer's
team grouping requires valid player diplomacy arrays (+0xe0); the harness now
supplies two mutually hostile players rather than permitting null-array reads.
The declaration remains neutral and creates no player-owned objects.

Evidence: `rms-cliff-center-cases-oracle-2026-11-15.json`,
`rms-cliff-center-composed-oracle-2026-11-15.json` and
`rms-cliff-finalizer-center-cases-oracle-2026-11-15.json`. The seed-1 origin-corner
case imports 19 cliffs with final RNG 958887679. Multiple lands, player lands,
nonzero land growth and packaged-map startup remain separate boundaries.


### Cliffs around two randomized player lands

The bounded DIRT1 cliff profile now accepts two randomized player lands with
zero base size and target tiles. Protection follows both finalized positions
with radius 15. This creates land ownership metadata, not starting units.

Nine original runs use the create-player-lands handler 0x4e2c40 and land
initializer 0x4e33c0, finalizer 0x4dfe90 (including player setup 0x4e0740), then
the real land/cliff/empty-terrain/automatic-scenery scheduler. Three seeds cover
default cliffs, custom settings and zero cliffs. Native fixtures compare both
player positions, surviving unit/facet/position/creation IDs, terrain and final
RNG, with early/late section order and raw/normalized DAT footprints. Seed 1
with default settings produces 44 cliffs and final RNG 1152740336.

Evidence: `rms-cliff-player-lands-cases-oracle-2026-11-15.json`. The harness runs
original executable code in a synthetic world with resolved module inputs;
allocation/time/log boundaries are modeled and original RMS file loading is
not exercised. Fixed positions, extra lands, nonzero land growth, terrain or
elevation composition with these player lands, and owned startup remain gated.
This is diagnostic coverage, not a newly verified packaged map.


### Player-land growth before cliffs

Nine more original scheduler runs extend the two-player DIRT1 profile to nonzero
land size and growth: radius/target pairs (3,1000), (10,2000), and (0,8000), each
at seeds 1, 12345 and UINT32_MAX. Both lands retain their original separate zones.
Although these lands paint the same terrain as the base, the land module consumes
random numbers during growth and changes subsequent cliff placement.

All player starts, surviving cliff objects and final RNG match. The native bound
is radius <=10 and target <=8000 per player, still without subsequent painting or
owned objects. Seed 1 at radius 3/target 1000 creates 63 cliffs and finishes at
RNG 1003445079. Evidence: `rms-cliff-player-growth-cases-oracle-2026-11-15.json`,
using the same original handler/finalizer/scheduler harness and limitations as
above. This does not establish terrain transitions, full packaged maps or live
startup callback parity.


### Player-land cliffs followed by grass and forest placement

Thirty-six additional original composed cases cover grass0/forest21 painting
with and without `set_avoid_player_start_areas`, three seeds, and zero-growth,
radius3/target1000, and radius10/target2000 player lands. The finalizer's two
terrain-protection rows (radius13/weight20) are copied into the original terrain
module, alongside the separate radius15 cliff protection. Static inspection of
0x4e69e0 confirms terrain rows at module+0x1140 and count at +0x1770.

Native fixtures match every terrain tile, player position, cliff/tree unit,
facet, coordinate, creation ID and final RNG. Both RMS section orders and both
DAT footprint representations are exercised. All eighteen non-avoiding cases
also match a control run without terrain protection, confirming that the flag
selects the protection behavior rather than changing unrelated placement.

The seed1, radius3/target1000 forest case creates 2053 objects without avoidance
(final RNG405893282) and 2055 with avoidance (RNG2281347096). Native import and
CLI rendering fixtures cover both. Counts are outcomes of the original placement
algorithm, not a guarantee that protection always reduces total tree count.

Evidence: `rms-cliff-player-protected-terrain-cases-oracle-2026-11-15.json`,
`rms-cliff-player-avoiding-terrain-cases-oracle-2026-11-15.json`, and
`rms-cliff-player-terrain-protection-disassembly-2026-11-15.json`.
The configured-world original-code harness limitations still apply. Player-land
cliffs with elevation, other forest types, extra lands, fixed positions or owned
startup remain gated; no new packaged map is claimed.


### Player-land cliffs with forest types 18 and 20

The same two-player land/cliff composition now accepts forest18 (tree348) and
forest20 (tree349). Thirty-six additional original runs cover both start-area
avoidance modes, three land-size/growth profiles and three seeds. The real tree
masters and graphics are loaded, including unit349's 11 appearance angles.
Terrain, protection, surviving cliffs, tree placement/IDs/facets and final RNG
are compared under both section orders and raw/normalized DAT footprints.

Evidence: `rms-cliff-player-forest-types-cases-oracle-2026-11-15.json`. Native
import and CLI rendering cover all three forest types with both avoidance modes.
This extends the existing flat profile; player-land elevation and owned startup
are still outside the verified cliff composition.


### Fixed-position player lands with cliffs

Forty-five original cases now exercise finalizer 0x4dfe90 with its virtual setup
bound to the original fixed-position implementation 0x4e76a0. They cover bare
land growth and grass/forest21 painting, with both start-area avoidance modes,
three land profiles and three seeds. Owners remain two mutually hostile players.
The native fixed-position path matches the original positions, complete cliff
and tree records, terrain raster and final RNG. The seed1 radius3/target1000
forest case places starts at (104,28) and (32,99), creates 2069 objects without
avoidance (RNG685587785), and 2048 with avoidance (RNG3019377153).

Evidence: `rms-cliff-fixed-player-terrain-cases-oracle-2026-11-15.json` and
`rms-cliff-fixed-player-growth-cases-oracle-2026-11-15.json`. Native import and
CLI checks cover both avoidance modes. Fixed-position forest18/20, allied fixed
positions, player-land elevation and owned cliff startup remain gated. The
configured-world harness still does not execute the original RMS file loader.


### Owned startup after cliffs and forests

A bounded two-Empire profile now runs land growth, cliffs, forest21 scattering,
and Command Center/worker/scout startup together. Each land has radius13 and
7200 target tiles; the forest row uses 6000 tiles, 60 clumps, spacing2, clumping20
and player-start avoidance. Owned rows are the stock109,83,550 sequence with
0/0,6/6,7/9 placement distances. Additional resource rows, fixed positions and
other civilization pairs remain gated for this composition.

At seeds 1,12345,UINT32_MAX, the actual original handler/finalizer/scheduler and
owned-object callbacks match every cliff/tree/starting-unit record, replacement
ID gap, terrain tile and final RNG. The native import additionally checks health,
initial animation frame/delay, deferred foundations, population and cost counters.
The seed1 case creates6045 surviving objects, with the final original allocation
ID6065 and RNG2896867181. Source fixture: `tools/fixtures/cliff-owned-start.rms`.
Evidence: `rms-cliff-owned-startup-cases-oracle-2026-11-15.json`.

These remain configured-world original-code comparisons, without the original
RMS file loader or a new live Windows screenshot comparison. The authored map
has forest and starting units, but lacks the stock food/ore/Nova resource rows;
it is not a claim of a complete balanced skirmish or a new packaged map.

### Research-completion counter discovered during startup comparison

Original resource21 increases only when the completed technology has location
>=0 and button>0. Runtime writes at0x4c1860 originate from the completion branch
ending at0x5bffc5; the definition fields are location+0x34 and button+0x32, not the
icon field. Hidden automatic technologies and repeated completion do not add to
this counter. Native explicit and automatic completion now maintain resource21.

The startup graph normally yields1 counted completion before a Command Center
and2 after its unlock cascade. Civilization2 starts at2 and reaches3; Trade
Federation remains1. Tests exercise all
civilizations, both missing-field cases and duplicate explicit completion. Free
population is compared through native capacity minus usage, since the native
engine derives that value rather than maintaining original resource4 verbatim.
Evidence: `rms-cliff-owned-accounting-1-oracle-2026-11-15.json` and
`rms-research-counter21-disassembly-2026-11-15.json`. Counter values are verified;
this does not establish parity of intermediate UI/event callback ordering.


### Completed-research cost statistics

The same original completion branch accumulates resource99 from the three cost
slots returned by0x5c0285. Controlled original-code probes on technology486
confirm totals175 for three enabled slots,125 when the50-cost slot is disabled,
and20 when an invalid resource slot is ignored but a signed negative cost remains.
An unscaled100+32767 modifier is narrowed to a signed16-bit value for this
statistic: with the other50/25 slots, the original total is-32594. This narrowing
is specific to the statistic; the wider unscaled cost-query result is unchanged.

Native explicit and automatic completions now share this accounting. Costs are
summed as signed integers and added once to the float counter. Automatic cascade
statistics are recorded in reverse completion order, after the dependent effects,
matching the original recursive refresh structure. Repeated completion adds
neither the research count nor its cost again. These controlled-input tests do
not represent normal shipped technology prices.

Evidence: `rms-research-counter99-cases-oracle-2026-11-15.json` and
`rms-research-counter99-overflow-1-oracle-2026-11-15.json`. Original resource writes
reach0x4c1860 through the completion return at0x5c001c. Unit cost and research
payment/refund behavior is covered by the existing independent tests.

### Hills and cliffs around player starts

The two-player120 DIRT1 cliff profile now accepts one elevation block before the
cliff stage, with randomized or fixed enemy-player positions. Existing land
radius/target limits remain10/8000. Terrain painting, owned startup, connections
and explicit zone overrides remain excluded from this elevated composition.

Original finalizer0x4dfe90 supplies separate protection arrays: elevation uses
radius13/weight20, while cliffs use radius15. Native generation already carried
both arrays through the corresponding stages; this change opens the composed
profile after comparison, without replacing either terrain algorithm.

The original handler, finalizer and scheduler provide54 randomized cases across
three land-growth profiles, sparse/dense elevation rows, levels1/3/7 and seeds
1/12345/UINT32_MAX. Another12 cases use original fixed-position setup0x4e76a0,
two growth profiles and levels1/7. Regression fixtures compare every height and
slope through hashes, surviving cliff records including replacement ID gaps,
player starts, terrain and final RNG. Representative native imports also compare
cliff rendering heights against original object z values. Both RMS stage orders
are exercised; redundant player-case order permutations are omitted.

Evidence: `rms-cliff-player-elevation-cases-oracle-2026-11-15.json` and
`rms-cliff-fixed-player-elevation-cases-oracle-2026-11-15.json`. These run actual
original code in the configured-world harness; they do not execute the original
RMS file loader or establish full packaged-map/skirmish parity.

The algorithm test runner now usesO1 with ASan/UBSan retained, keeping the expanded
map comparisons within the existing timeout. Command-line rendering and native
Game imports are checked independently against installed Clone Campaigns assets.

### Civilization startup with cliffs

The bounded cliff/forest109/83/550 startup now accepts all64 ordered Clone
Campaigns civilization pairs. All192 original comparisons at three seeds match
every object record, terrain tile, final RNG, deferred foundation and animated
sprite phase. Raw static-sprite offsets are not interpreted as animation timers.
Evidence: `rms-cliff-owned-civ-matrix-2026-11-15.json`, with losslessly compressed
per-case originals and source hashes. The configured original
world runs research restrictions/automatic unlocks before RMS, but not the later
full civilization-bonus pass. Function0x5c5dc0 handles research-effect types
101/102/103; it does not apply ordinary resource or unit-stat bonuses.
Consequently, its raw free-population value1 is not the final native Trade
Federation capacity, and its raw Confederacy worker HP40 precedes the class58
+15HP bonus. Native import tests retain the independently verified200 population
cap and55 worker HP. Those differences are capture boundaries, not engine fixes.


### Cliff blockers during resource startup

Holocron and grouped-resource placement now receive the same cliff collision
footprints that already excluded automatic trees. Previously, later rows only
received tree blockers. This changed holocron candidates at seedUINT32_MAX and
Nova placement/RNG at seed12345, despite identical earlier terrain and objects.
Reusing the existing occupied-cell mask fixes those differences without changing
candidate ordering or random draws in the shared placement helpers.

The authored `tools/fixtures/cliff-resource-start.rms` profile extends the verified
two-Empire startup with five holocrons,12 food bushes per player, near/medium/far
Nova groups and near/far ore groups. Three seeds with default cliffs and the same
three with dense20-cliff settings match the complete original object lists,
terrain and final RNG. The default seed12345 case has6100 objects and final RNG
146046165; dense seed1 has5556 objects and RNG2424374048. Native import checks also
cover IDs after cliff replacements, resource positions and subsequent allocation.

Evidence: `rms-cliff-resource-prefix-cases-oracle-2026-11-15.json`; six original
configured-world runs through object row10. Resource compositions remain restricted
to this two-Empire prefix. Other civilizations with resources, animals, later
resource rows, elevations and connections remain unverified in this cliff
composition. This is not a full packaged-map or complete gameplay parity claim.

### Full23-row cliff startup and Gaia animation state

The same two-Empire cliff/forest profile also accepts the authored23-row sequence
in `tools/fixtures/cliff-full-start.rms`: the earlier resources plus herd/hunt
animals, predators, distant Nova/ore, explicit trees, birds, waves and fish rows.
This controlled sequence uses three food bushes per player; the earlier10-row
fixture uses12. Its unit/count sequence is validated separately. It is not a
claim that these two authored inputs are interchangeable or a packaged map.

All six default/dense-cliff cases match the complete original object records,
terrain and final RNG. The default seed1 case has6260 objects and RNG3558270440;
dense seed1 has5694 objects and RNG2453120652. Separate original recaptures leave
the baseline unchanged and verify222 animated Gaia sprite frames/holds across
those six cases. Native import fixtures additionally check their health and
animation timers after insertion into Game. Terrain here is dry: the authored
water-object rows execute, but this does not verify water/cliff placement.

Evidence: `rms-cliff-resource-full-cases-oracle-2026-11-15.json` and
`rms-cliff-resource-poses-cases-oracle-2026-11-15.json`, with compressed per-case
pose captures. Extra herd-count variants, other civilizations with resources,
fixed owned starts, hills, connections and other map sizes remain gated for this
composition. The original RMS text/file-loader boundary remains outside these
configured-world comparisons.

### RMS import uses the scenario world axes

`RmsMap` retains original coordinates and unchanged oracle hashes. `Game::initRms`
now imports that raster and those object coordinates through the normal scenario
transform: original `(x,y)` becomes native `(y,mapSize-x)`. Previously the import
undid that transform while asset loading still swapped collision footprint axes;
this misaligned asymmetric objects such as narrow cliffs. Heights rotate with the
raster and keep their original slope IDs for the existing slope sampler.

A regression compares equivalent RMS and scenario imports, including the terrain,
object positions and worker passability around asymmetric cliffs. The original
17 slope-shape samples and existing object/startup fixtures use native coordinate
queries without changing their original reference values. This checks coordinate
consistency, not exact original pathfinding. The desktop short skirmish still uses
its procedural `initSkirmish` layout; these RMS imports are currently exercised by
the diagnostic renderer and tests, not the default menu game.

### Full cliff startup across all eight civilizations

The authored23-row cliff/resource profile now accepts all64 ordered pairs of the
original eight civilizations. Each pair matches the configured original engine
at seeds1,12345 and4294967295:192 comparisons of complete object records, terrain,
final RNG, owned animation/foundation state and animated Gaia state. Original
captures are retained compressed with SHA256 identities in
`rms-cliff-full-civ-matrix-2026-11-15.json`.

Native regression fixtures add26 representative full startups, covering each
civilization in both owner slots and all seven distinct seed/wildlife animation
outcomes. They check imported positions, population, health and animation after
native initialization. The original captures still precede the full civilization
bonus pass; native Trade Federation population and Confederacy worker HP are
checked separately, as in the earlier owned-only matrix. The shorter10-row
resource prefix remains restricted to Empire/Empire. The new192 captures use
default cliffs; arbitrary packaged maps, fixed owned starts, mixed hills and
water placement remain outside this evidence.

### Fixed player starts with forest18 and20 on cliff maps

The flat two-player cliff profile now accepts forest18 and20 with
`FIXED_POSITIONS`, alongside forest21. Thirty-six original configured-world runs
cover three land sizes (radius/tile target0/0,3/1000,10/2000), both forest types,
start-area avoidance on/off and seeds1,12345,4294967295. The original fixed-start
finalizer supplies both cliff and terrain protection areas before the real
land/cliff/terrain/object scheduler runs.

The regression checks ordered object hashes, terrain, starts and final RNG for
all36 cases, in both textual stage orders and both raw/normalized DAT layouts.
Native imports and CLI rendering also exercise both new forests with and without
start protection. Evidence is retained in
`rms-cliff-fixed-player-forest-types-cases-oracle-2026-11-15.json`. These cases have
no owned startup objects or hills; those compositions remain gated.

### Conditional stage headers and unfinished conditions

The original command interpreter (`0x4e1fa0`) permits stage headers in active
conditional/random branches. Its file-reader EOF path (`0x4e16f0`) retains the
condition stack instead of rejecting an unfinished `if`. Native loading now
accepts those cases while preserving validation of braces, random blocks and
unknown stage names. Inactive branches still contribute no stage directives.

The packaged Mos Espa script (55014) has `else if SMALL_MAP` and only one matching
`endif`, leaving the outer Tiny condition open. It now loads and preprocesses;
Tiny excludes the trailing elevation/cliff stages, while Small retains them.
This preserves the shipped control flow rather than adding an inferred `endif`.
It does not yet make Mos Espa a supported complete generated map.

Evidence: `rms-conditional-parser-ghidra-evidence-2026-11-15.json` and
`rms-conditional-stage-oracle-2026-11-15.json`: four original nested-condition
cases, two random-stage cases and two EOF cases. Command cases supply decoded
condition arguments; EOF cases model CRT file operations with immediate EOF and
run the actual reader cleanup. These are not complete original text-loader
captures. Native tests additionally use the installed Mos Espa archive source.
The malformed `elseif` in packaged55012 remains a separate unsupported case.
EOF compatibility does not relax resource/include limits or unknown-stage checks.

### Missing `elseif` argument in Dagobah

The original text reader consumes whitespace-separated words. When an `elseif`
argument resolves to another registered command, the argument decoder returns
that command to the reader and discards the incomplete `elseif`. Native
preprocessing now preserves this behavior using the94 command names registered
by the original engine. EOF during that argument also leaves the branch unchanged.

The shipped Dagobah script (55012) now preprocesses past its empty `elseif`.
In a controlled equivalent, an active first branch emits land IDs20 then25;
an inactive first branch emits26. Inferring the missing symbol or treating the
line as `else` would produce different results. Complete Dagobah generation is
still unsupported at later map stages.

`rms-text-parser-oracle-2026-11-15.json` records four runs of the actual original
command registration, text reader, argument decoder and conditional interpreter,
plus the recovered command registry. CRT whitespace scanning/formatting, memory
allocation and language callbacks are modeled; stage handlers are intercepted to
record their decoded arguments. This verifies text/control behavior, not world
generation. Native regressions cover both branch states, EOF recovery and loading
the installed Dagobah script. Other parser restrictions remain in place.

### Packaged text/control corpus comparison

A separate parser audit covers46 packaged scripts × Tiny/Small × three seeds
(1,12345,4294967295):276 cases. Both sides receive the same explicit
`RANDOM_MAP`, `2_PLAYERS`, `FIXED_POSITIONS`, `DEFAULT_RESOURCES` and size labels.
The original executes command registration, text reading, include recursion,
argument decoding and branch/RNG handling. Active tokens are captured immediately
before dispatch at `0x4e26d0`. CRT I/O, allocation, resource extraction and language
lookups are modeled; generation handlers are intercepted. This is a preprocessing
comparison, not a complete map or live startup-settings comparison.

261 cases match the full active token/argument stream and final RNG. Their
original token hashes/counts and RNG states are checked against installed archives
by `tools/rms_packaged_parser_checks.h`. The remaining15 are recorded separately:

| Resource | Cases | Difference |
|---|---:|---|
| 55014 (Small) | 3 | Undefined `ANIMAL_SAARLAC`; the original discards that `create_object` command |
| 55016 (Tiny/Small) | 6 | Original ignores unrecognized `set_avoid_player_start_area` |
| 55019 (Tiny/Small) | 6 | Undefined `ANIMAL_SAARLAC`; the original discards that `create_object` command |

The defined label is `ANIMAL_SARLAAC`. Native preprocessing retains those unknown
words; interpreting the resulting generation rows still needs separate work.
Do not silently replace the typo with a valid unit: that would add an object that
the original does not create. Discarded object commands may leave subsequent
parameters acting on the previous row, so full row interpretation matters.

Evidence: `rms-packaged-token-parser-matrix-2026-11-15.json` and per-case captures;
`rms-parser-corpus-2026-11-15/provenance.json` records archive/resource hashes.
The earlier decoded-command matrix matches the same261 cases; its15 adapter
errors are superseded by the complete token captures, not treated as passing.

### Full resource startup at fixed cliff starts

The authored23-row cliff/resource profile now accepts `FIXED_POSITIONS` for
Empire/Empire. Six original comparisons cover default and dense cliff settings
with seeds1,12345,4294967295. Complete ordered object records, terrain rasters,
final RNG, pending foundations and animated owned/Gaia poses match. Native
regressions also check import coordinates and resource/population state.

Evidence: `rms-cliff-fixed-full-cases-oracle-2026-11-15.json` and its compressed
per-case captures. The original fixed-start finalizer and generation callbacks
execute in the configured-world harness; the RMS file loader and full civilization
bonus pass are outside that capture. Other fixed-start civilizations remain gated
pending comparison. This does not establish complete packaged-map parity.

The original object handler also confirms the undefined `ANIMAL_SAARLAC` behavior
in55014/55019: the following `number_of_objects 1` modifies the preceding Womprat
row, retaining its variance2. Object-row captures are saved as
`rms-packaged-object-rows-*-2026-11-15.json`. Native generic row interpretation
still needs to reproduce that behavior before these maps can be enabled.

### Whitespace-separated directive arguments

Directive arguments and DRS include arguments now accept line breaks, matching
the original whitespace scanner. Required preprocessor arguments still reject a
following registered command rather than consuming it as a symbol; the separately
verified incomplete-`elseif` recovery remains unchanged. Include filename, ID,
recursion and resource limits are retained, as is the unverified cross-resource
argument restriction.

Four original text-reader cases and four random-wrapped variants verify split
`#define`, `#const`, `if` and numeric arguments. A separate original Dagobah include
with its directive/name/ID on separate lines retains all641 active tokens and
final RNG196285776. Evidence: `rms-multiline-parser-oracle-2026-11-15.json`,
`rms-multiline-random-parser-oracle-2026-11-15.json` and
`rms-multiline-include-parser-55012-TINY_MAP-1-2026-11-15.json`.
Native regression checks cover expansion, branch output, RNG and source locations.

### Fixed full startup across civilizations and composed hills

The fixed-position23-row cliff/resource profile now accepts all64 ordered original
civilization pairs. All192 original comparisons (three seeds per pair) match the
complete ordered object list, terrain raster, final RNG, owned foundations/poses
and animated Gaia poses. Native import regressions retain25 representative cases,
covering each civilization in both owner slots and all six distinct seed/Gaia
animation outcomes. Original research/civilization-bonus capture boundaries remain
as documented above. Evidence: `rms-cliff-fixed-full-civ-matrix-2026-11-15.json`.

Fixed Empire/Empire startup additionally supports hills composed with the same
cliffs, forest21 and full resources. Thirty comparisons pass: requested levels1..7
with400 tiles/eight clumps, and levels1/3/7 with8000 tiles/30 clumps, each over
seeds1,12345,4294967295. Comparisons include complete height and slope rasters as
well as terrain, object order/placement, RNG and animation. The small-hill seed1
case reaches only level3 even when requesting7; the large level7 case actually
contains3769 level7 tiles, so high-level coverage is not inferred from the request.
Native regressions check every case, Gaia poses and imported flat-tile heights.

Evidence: `rms-cliff-fixed-elevated-full-cases-oracle-2026-11-15.json` and
`rms-cliff-fixed-elevated-full-large-cases-oracle-2026-11-15.json`, plus compressed
per-case originals. These execute original fixed-start finalization and the real
land/elevation/cliff/terrain/object scheduler in a configured world. The RMS file
loader and complete gameplay are outside this comparison. Elevated startup with
other civilizations, random positions, other hill density profiles, connections,
water placement and arbitrary packaged maps remain unverified and gated.

### Packaged parser coverage across all six map-size labels

The text/control audit now covers46 packaged scripts, six explicit size labels
(Tiny through Gigantic) and three seeds:828 cases. The additional552 runs contain
516 exact token-stream/RNG matches and36 differences. Together with the earlier
Tiny/Small audit,777 cases match and51 remain different. All777 matching originals
are retained in the native installed-archive regression test.

The remaining differences are unchanged in kind:55014 discards the undefined
Sarlacc command on every size except Tiny (15 cases);55019 does so on all sizes
(18 cases);55016 ignores the singular unknown terrain command on all sizes
(18 cases). There were no harness errors. These are parser comparisons with
explicit identical labels and intercepted generation handlers, not828 complete
map generations. Evidence: `rms-packaged-token-parser-large-matrix-2026-11-15.json`,
per-case captures and the prior Tiny/Small matrix. The native baseline is frozen
at4ca5212 for the additional sizes; source and binary hashes are recorded.

### Original command lookup and argument recovery

The shared preprocessor now decodes the original94-command registry and its
argument kinds. Unknown words are ignored. Commands with missing required labels
are discarded; a following recognized command remains available to the reader.
Only complete decoded commands reach the generation/RNG visitor. Defined labels
resolve to zero when used as required value labels. Numeric parameters use the
original `atoi` behavior: numeric prefixes are accepted and nonnumeric words become
zero, without substituting constant labels into numeric-only fields.

All828 installed packaged-script cases now match their captured original active
token streams and final RNG, including the51 previously different cases. This is
a preprocessing milestone, not complete generation of828 maps. The unknown
Sarlacc command is discarded without replacing it with another unit; following
braces/parameters remain. The generation layer still needs original row-update
semantics and unsupported unit/resource profiles before those complete maps work.

`rms-command-recovery-oracle-2026-11-15.json` contains11 authored original reader
comparisons, including unknown words/labels, pending commands, EOF, define values,
numeric prefixes and invalid signs. Native tests use ten matching cases. The
remaining case explicitly demonstrates an existing native extension: authored
numeric IDs are accepted where original scripts require named labels. Signed32
overflow, include/resource bounds, unknown stages and other unverified parser
paths remain guarded. Generation tests separately verify that unknown terrain
words are harmless while registered but unsupported commands still reject the map.

### Complete original RMS runner: packaged Forest

The local original-executable harness now calls the actual `4df810` constructor
and `4df9b0` runner. This executes command registration, nested resource reading,
all stage handlers, row finalization, module construction and stage scheduling.
It no longer relies on manually constructing the module rows for this comparison.
The first authored cliff case reproduced all 6,202 ordered records, HP, terrain,
startup poses and final RNG from the earlier controlled original replay.

Packaged Forest54204 then passed at 120×120, two Empire players, with explicit
TINY_MAP/RANDOM_MAP/2_PLAYERS/FIXED_POSITIONS/DEFAULT_RESOURCES labels:

| Seed | Live objects | Final RNG |
|---|---:|---:|
| 1 | 7,802 | 2591164073 |
| 12345 | 7,982 | 3553717540 |
| 16160 | 7,802 | 3740942338 |

Every ordered ID/owner/unit/facet/position, terrain/elevation/slope byte, owned
foundation state and animated owned/Gaia startup pose matched the production
native generator. `rms_packaged_forest_checks.h` retains the original ordered
record and three-grid hashes for all three seeds. The private full-array and
animation comparisons are saved as `rms-text-full-forest-*-comparison-2026-11-15.json`.
Original executable, helper, asset capture and native exporter hashes accompany
the local evidence. Game scripts and executable bytes remain outside the repo.

This remains a configured-world harness: language, CRT I/O/allocation/time and
diagnostic logging boundaries are modeled; original gameplay callbacks execute.
The fixed-placement virtual method and five settings labels are explicit, not
supplied through the original game UI. This does not certify full game startup,
later simulation, all maps or every seed. The updated 46-script/three-seed native
audit still accepts only Forest (3/138); the other 135 attempts reject unsupported
object/resource sequences or attributes. Parser coverage remains a separate
828-case result, not 828 complete generated maps.


### Packaged Reytha: full generation and native import

Reytha54220 now runs directly from the installed archive. The original full RMS
runner and production native implementation agree for these fixed Tiny120 cases,
with two Empire players and DEFAULT_RESOURCES/RANDOM_MAP/2_PLAYERS labels:

| Seed | Live objects | Final RNG |
|---|---:|---:|
| 1 | 1,981 | 3962920155 |
| 12345 | 2,013 | 1129739132 |
| 16160 | 1,940 | 4000893853 |

Comparison covers every ordered object ID/type/owner/facet/position, all14,400
terrain, elevation and slope values, owned pending foundations, and animated
startup frames/holds. Native-import regressions additionally verify every live
object's ID/type/owner/position, flat-tile elevation and202 captured owned/Gaia
health/animation records across the three cases. CLI regressions render all three
maps from the original archive.

The added behavior is a late Kaadu group at minimum distance19 with no outer
limit,43 scaled global tree411 placements with exclusion8/no spacing, and two
global ore groups at exclusion40/spacing9. Existing original queue and placement
algorithms handle these rows. The cliff composition is gated to the compared
Reytha geometry: base41, two1800-tile/radius9/fuzz15 lands, five terrain rows,
seven elevation levels and the original30–60 cliff settings. Terrain44 is now
accepted by the shared dry-ground resource/holocron checks. The new Kaadu range
accepts verified counts4/8; count2, other ranges and unmatched cliff/civilization
profiles remain rejected. Invalid inputs and work-limit failures preserve RNG
and eligibility.

Local evidence is `rms-text-full-reytha-complete-1-1-*-oracle-2026-11-15.json`
and the corresponding comparison files. The harness validates that every Gaia
object row has its actual captured prototype before running the modules. Early
Reytha outputs without Bantha833 were explicitly invalidated in
`rms-text-full-reytha-incomplete-assets-audit-2026-11-15.json`; the original silently
skips unavailable prototypes, so those outputs are not complete-map evidence.
All final runs include Bantha833/Ronto1364 and the other required original assets.

The repeated production audit accepts6/138 combinations: Forest and Reytha for
all three seeds. The remaining132 attempts still reject unsupported placement
rules. These are local original-executable comparisons, not a fresh live Windows
UI/settings comparison. The desktop's normal skirmish launcher still uses its
procedural setup; RMS-backed menu integration and later simulation remain open.

### Packaged Arid: Tatooine and Zaloriis

Arid54201 now has complete original-runner comparisons for fixed Tiny120,
DEFAULT_RESOURCES, two Empire players. Three cases cover the Tatooine branch;
seed16160 covers Zaloriis, including its automatic roots and scaled explicit trees.

| Seed | Branch | Live objects | Final RNG |
|---|---|---:|---:|
| 1 | Tatooine | 2,002 | 1324588119 |
| 12345 | Tatooine | 2,040 | 3205565334 |
| 16160 | Zaloriis | 2,061 | 1931636252 |
| 4294967295 | Tatooine | 2,091 | 3111280523 |

The original full runner and native generator agree on all ordered object
ID/type/owner/facet/position records, terrain/elevation/slopes, owned foundation
state, animated startup poses and final RNG. The fourth case specifically covers
the unbounded late Eopie group of8; the first covers4. Count2 remains gated.
New captured assets include automatic carbon217, explicit roots350, Jawa1250 and
Krayt1129. Exact original DAT loader spans, master/graphic/sound/task-header data
and executable/source hashes are retained in the private Arid provenance record.

`rms_packaged_startup_checks.h` shares the Reytha and Arid regression machinery:
seven complete-map cases and404 original owned/animated Gaia records. A native
import failure exposed a fixed species list that discarded Jawa/Krayt animation
state. Import now applies the pose carried by every generated resource instead
of maintaining a second species list. Original HP, animation time and hold checks
cover the fix, alongside object IDs/positions and flat-tile elevation.

Arid geometry is gated to its compared base14/26 profiles, five terrain rows,
seven6000-tile elevation levels, and10–15 cliffs of length3–10. Existing scenery
validation already covered carbon217 and roots350; the resource and owned-startup
paths now accept the verified compositions. Additional tests keep global Jawa/
Krayt pairs and the unverified100-root profile rejected without advancing RNG or
changing eligibility. Only43 global roots at minimum distance8 are added.

Evidence: `rms-text-full-arid-1-1-*-oracle-2026-11-15.json`, matching comparison
files, and `rms-arid-assets-provenance-2026-11-15.json`. These are configured-world
original-executable runs, not new live Windows UI or later gameplay comparisons.


The final Arid production audit accepts9/138 standard combinations and rejects
129 unsupported cases. Forest/Reytha/Arid native import,19 algorithm suites,
archive rendering and desktop smoke checks pass. The smoke check also verifies
effects and streamed music; it does not establish original sound mixing parity.

### Mixed-land cliffs and selected resources

Two additional complete original-runner cases combine fixed Tiny120 two-Empire
startup, cliffs and one zero-growth neutral land. A center neutral land produces
6,067 objects and RNG112705475; a worker-edge neutral land produces6,077 objects
and RNG2361844694. Ordered objects, all three terrain/elevation/slope grids,
owned and animated Gaia poses match. Independent resource replays also agree.
The general regression suite now covers52 complete-map cases.

The gate permits exactly one extra neutral seed land with cliffs; growing neutral
lands, elevation/connections and additional cliff neutral lands remain excluded.
Evidence is retained locally in `rms-selected-cliff-findings-2026-11-16.json`
and `rms-selected-cliff-source-provenance-2026-11-16.json`. This is bounded
original-executable evidence, not universal RMS or live Windows parity.

### Packaged Hoth: snow, carbon and predators

The fixed Tiny120, two-Empire, default-resource Hoth55004 seed1 case matches
the complete original runner:2,334 ordered objects, all terrain/elevation/slope
cells, owned and animated Gaia poses, and final RNG1985962519. This includes
explicit carbon1160, rocks1170, Wampa1252 and automatic carbon1341. Their
validators use captured original DAT loader metadata;1341 remains distinct from
explicit1160. The packaged startup regression imports the result into Game.

Hoth reuses the existing cliff controller with its exact four terrain rows and
seven elevation levels. Original554953 classifies snow by the building's center
tile in{32,33,34,36,47};557d8c replaces raw foundation27 with36 for the whole
footprint before civilization overrides. The native RMS startup now follows that
rule. This does not yet replace the later gameplay construction heuristic.

Original full runs and independent resource replays also exist for seeds12345
and16160, including optional mountains1166/1165. Both mountain rows now match in native generation:seed12345 has2,374 objects
and RNG2432524620;seed16160 has2,402 objects and RNG1898746486. All ordered
objects, grids and startup poses match, including native import. Original gate
traces confirm integer centers,6×6 terrain footprints and zero constructor RNG
draws. Support remains limited to one mountain as the final Hoth object row;
multiple mountains and subsequent rows are explicitly rejected until their
collision propagation is compared. The packaged suite now has10 complete cases.
Private evidence: `rms-packaged-hoth-full-findings-2026-11-16.json`,
`rms-hoth-assets-provenance-2026-11-16.json`, and the matching Hoth comparison
and snow-flag disassembly files. This is configured-world original executable
evidence, not a new live Windows UI/settings comparison.

The Hoth production audit accepts12/138 standard combinations, up from9:
Forest, Reytha, Arid and Hoth each at seeds1,12345,16160. The remaining126
cases reject unsupported rules. Full startup/import regressions, the algorithm
suites, production CLI include/define/rejection checks and desktop smoke pass.
The smoke uses dummy video/audio; it verifies the audio pipeline, not listening
or original sound-mixing parity. Audit and PNGs remain local.

### Packaged Zaloriis and consecutive mountains

Zaloriis55011 reuses Arid's verified base26 geometry. Three complete original
runs and independent resource replays now match native ordered objects, terrain,
elevation, slopes, owned/Gaia startup poses and RNG:

| Seed | Objects | Final RNG |
|---|---:|---:|
| 1 | 2,405 | 3103567552 |
| 12345 | 2,485 | 786711914 |
| 16160 | 2,514 | 2011336731 |

Actual DAT loader captures supply plants1123, rocks1171 and mountains1019/1020.
The original48e180 collision gate excludes zero-height1123 both as a candidate
and as an existing blocker. Its terrain checks and random facet draw remain.
This matters: treating the plant like rocks preserved counts and RNG while
placing the plants at incorrect coordinates. Complete ordered comparisons
expose that error; final-count checks alone would miss it.

Zaloriis16160 and Hoth4 exercise two consecutive mountain rows. Hoth4 matches
2,415 objects and RNG2003801244. Native collision occupancy includes the first
mountain's6×6 footprint for the second row. The supported bound is now one or
two trailing mountain rows, one object per row, within the compared Hoth or
Zaloriis geometry. Three rows, multi-object rows and mixed later objects remain
rejected. This supersedes the earlier final-row-only Hoth restriction.

The shared packaged regression has14 complete cases, plus the separate Forest
suite and52 general object-row cases. Evidence stays local in
`rms-packaged-zaloriis-full-findings-2026-11-16.json`, the Hoth ledger,
`rms-zaloriis-assets-provenance-2026-11-16.json` and
`rms-zaloriis-plant-collision-findings-2026-11-16.json`. These bounded cases do
not establish all-seed, all-size, all-civilization or live Windows parity.

A separate original48e180 matrix isolates one real mountain: candidate offsets
0/±5 collide and±6/±7 pass on both axes, without RNG changes. Native regression
checks preserve all14 outcomes and integer centers. This supports the footprint
propagation independently of the two complete-map cases, whose successful
mountains happen to be farther apart. Ledger:
`rms-consecutive-mountain-findings-2026-11-16.json`.

The subsequent production audit accepts15/138 standard combinations: Forest,
Reytha, Arid, Hoth and Zaloriis across the three audit seeds. The remaining123
cases still reject unsupported rules. Full import regressions, the focused
mountain-boundary checks and production CLI tests pass. This is acceptance
coverage for fixed Tiny/two-Empire/default-resource settings, not a percentage
of overall engine parity.

### Packaged Kessel: Gaia buildings and craters

Kessel55008 now has complete original-runner comparisons for fixed Tiny120,
two Empire players and default resources:

| Seed | Objects | Final RNG |
|---|---:|---:|
| 1 | 2,058 | 2472476762 |
| 12345 | 2,062 | 1548149991 |
| 16160 | 2,119 | 158063007 |

Every ordered object, terrain/elevation/slope cell and startup pose matches.
The native import also checks mine heights on slopes and pending-foundation
state. Original mine1307 startup consumes nine draws, then reseeds with the
last15-bit result. It completes at frame0 without terrain painting, research or
annex effects. The original reference needed its real air-manager initialization
and previously missing heap-owned damage graphics; failures are retained, and
no unknown engine callbacks were replaced with successful stubs.

Crater1329/1330/1331 placement uses its actual radius1/1.5/2 and terrain
restriction29. Small/large centers are integer-aligned; medium centers are
half-tile aligned. Their zero-height, build-over behavior ignores object
collisions, while bounds and terrain footprint checks remain. Their static
constructors consume no random draws.

Gaia accounting exposed an import omission. RMS startup now records Gaia costs
and original storage grants, including five holocrons granting resource11.
For seeds1/12345 the Gaia unit/building/total costs are2600/475/3075; for16160
they are2850/425/3275. Building completion grants flagged population storage;
owned civilian/military counters remain separate. Original instructions
54c395,5544c8,55a2c3 and554aad support these rules.

Evidence: `rms-packaged-kessel-full-findings-2026-11-16.json`,
`rms-kessel-assets-provenance-2026-11-16.json`,
`rms-kessel-gaia-stats-findings-2026-11-16.json`, and matching native comparison
files in local research. The shared packaged fixture set now has17 complete
cases. This does not establish untested building/diplomacy overlap branches,
all settings or later-game simulation parity.

The Kessel production audit accepts18/138 standard cases;120 remain rejected.
Complete import/pose/height/resource regressions, all52 general object-row cases
and production CLI checks pass. The reference comparison remains local and
configured-world; these figures are not whole-engine completion percentages.

### Packaged Tatooine: settlements and Sandcrawlers

Tatooine55009 now matches three complete original runs at the same fixed
Tiny120/two-Empire/default-resource settings:

| Seed | Objects | Final RNG |
|---|---:|---:|
| 1 | 2,175 | 778802560 |
| 12345 | 2,199 | 524660488 |
| 16160 | 2,206 | 890442689 |

The comparison includes all ordered objects, terrain/elevation/slopes and
startup poses. All five Gaia building types1184–1188 are exercised, including
towers in12345. Their completed constructors consume seven draws and reseed;
they retain frame0 and no pending foundation. Houses use half-tile centers,
while integer-radius buildings retain integer centers. The vaporator's zero
clearance remains distinct from its half-tile collision radius. Shared footprint
handling now carries these buildings into later placement rows.

Sandcrawler938 uses six constructor draws and a nonanimated standing sequence;
its resource grants contribute population−1, unit count+1 and military count+1.
Predator1251 keeps its distinct speed, restriction and animation timing. Gaia
unit/building/total cost counters match3150/450/3600,3050/575/3625 and
3350/475/3825 respectively; each case has two Sandcrawlers and five holocrons.

The packaged fixture suite now contains20 complete cases, with Gaia building
height, animation, health, pending-foundation and resource checks at import.
Evidence: `rms-packaged-tatooine-full-findings-2026-11-16.json`,
`rms-tatooine-assets-provenance-2026-11-16.json` and matching comparisons.
These remain bounded original-executable tests, not all-settings or subsequent
AI/gameplay parity.

The Tatooine production audit accepts21/138 standard cases, with117 unsupported
cases still rejected. All20 shared packaged startup cases,52 general object-row
cases, production CLI checks and desktop smoke pass. Desktop smoke uses dummy
video/audio and verifies effects/music streaming rather than audible mixing.

### Growing neutral lands and aquatic boundaries (2026-11-16)

Raw packaged54209 now matches the complete original4df9b0 runner for fixed
Tiny120/two-Empire/default-resource starts. This composition adds two growing
neutral lands before the player lands, explicit player zones, elevation on two
base terrains, flat-only water and cliffs. The existing geometry stages match
without changing their algorithms; the acceptance gate remains limited to the
compared composition.

| Seed | Objects | Final RNG |
|---|---:|---:|
| 1 | 2846 | 2542443735 |
| 12345 | 2805 | 4168222063 |
| 16160 | 2793 | 3585658713 |

All ordered object records, terrain/elevation/slopes and startup animation poses
match. Three shared-controller corrections were necessary: global holocrons
exclude neutral land centers as well as player centers; loose-group members
individually check the requested terrain before placement (4dee03); and
zero-height aquatic prototypes bypass object overlap (48e81b), including nearby
cliff footprints. Moving objects also retain the4a1440 boundary clamp: the
seed12345 fish enters its factory at x0.5 and exits at float0.51. Stationary
waves retain their half-tile positions. Neither rejected loose-group terrain
nor the boundary adjustment consumes random draws.

The shared packaged suite now holds23 complete cases. New checks cover native
import, Gaia cost counters3850/3800/3350, five holocrons, exact imported fish
boundary position and atomic rejection of uncompared random-position starts.
The private full comparison uses full-precision coordinates; the historical
half-tile object hash alone would not detect the fish boundary difference.
Evidence: `rms-packaged-mixed54209-full-findings-2026-11-16.json`, the three
`rms-text-full-mixed54209-*-comparison-2026-11-16.json` reports and targeted
loose-group/aquatic trace supplements. These execute the original PE locally
with modeled host boundaries; they are not new live Windows captures or proof
of all map settings, civilizations or subsequent gameplay.

Validation passes all23 shared packaged fixtures,52 general object-row cases,
Forest/holocron regressions, strict integrated RMS tests and production CLI
checks. The production audit accepts24/138 sampled cases across eight map
families;114 remain rejected. Native import also preserves zero-HP Gaia fish
instead of raising them to1HP. The rebuilt desktop passes menu/preferences and
headless effects/music smoke; audible mixing was not rechecked.

### Object parameters after unresolved labels (2026-11-16)

Original55019 contains `ANIMAL_SAARLAC`, distinct from the defined
`ANIMAL_SARLAAC`. The reader discards that unresolved create command but keeps
its parameter block. Original4e3850 applies the block to the previous Womprat1475
row: per-group count becomes1 while mode1, variance2, one group, Gaia ownership
and per-player land selection remain. The native reader already discarded the
command correctly; the object-row controller now continues the previous row
across the orphan block instead of rejecting it. A missing previous row or
invalid modifier still rejects atomically. Strict sanitizer object-row and
integrated map tests pass. This prepares55019; its remaining unit constructors
and Gaia foundation behavior are not yet enabled.

Evidence: `rms-packaged-object-rows-55019-TINY_MAP-1-2026-11-15.json` and
`rms-tatooine-new-inventory-2026-11-16.json` retain original parser output and
source hashes. The malformed shipped script is not rewritten.

The broader20-suite asset-independent run exposed one old synthetic assertion
that expected loose-group members on the wrong terrain. It is corrected to the
original4dee03 behavior already exercised by the complete54209 captures; the
single eligible tile now yields one object. All20 suites pass after rerunning
the corrected suite and the remaining candidate/AI suites.

### New Tatooine settlements and deferred Gaia foundations (2026-11-16)

Raw55019 (Tatooine New) now matches the full original runner with fixed Tiny120,
two Empire players and default resources, including the shipped misspelled label.

| Seed | Objects | Final RNG | Gaia unit/building costs |
|---|---:|---:|---:|
| 1 | 2197 | 65450833 | 3400 / 875 |
| 12345 | 2220 | 126653571 | 3250 / 1000 |
| 16160 | 2227 | 4224403267 | 3550 / 900 |

All ordered objects, terrain/elevation/slopes, startup poses, native import and
resource counters agree. Six additional Gaia building prototypes275/518/519/524/
536/537 use seven draws followed by reseeding. Sarlacc1465 uses six draws with
no heading or military-timer draw; Womprat1475 uses eight. New resource blockers
include rock1171 in animal placement. Original5c9572 skips type70 objects only
for the direct animal-gate argument; building overrides retain those blockers.
This distinction is independent of the existing unit's movement speed.

Jawa camp519 and Tusken tent537 retain pending foundation27 at startup. Separate
original496e80 executions prove4×4 and2×2 footprints respectively, raw Gaia
terrain27 and no RNG change. Their fog mode1 permits dispatch in explored128
and visible15; unseen0 retains the pending flag. Native rendering now uses the
prototype footprint and this visibility rule, while the existing enemy Command
Center regressions still retain foundations in remembered fog. New checks cover
both sizes, all three visibility states, untouched neighboring tiles and one-time
consumption. The native importer preserves the original pending flags and
building height on slopes.

The shared packaged suite contains26 complete cases. Full comparisons and
resource replays are in `rms-packaged-tatooine-new-full-findings-2026-11-16.json`;
asset closure and original loader provenance are in
`rms-tatooine-new-assets-provenance-2026-11-16.json`. The original harness needed
Gaia diplomacy storage for a newly reached building gate; its values were set
by executing the original player-constructor initialization loop (self0, others3),
not by bypassing that gate. These remain local original-executable comparisons
at bounded settings, not fresh Windows runs or universal gameplay parity.

Validation passes26 complete shared packaged cases,52 general object rows,
Forest/holocron regressions, Gaia and owned-foundation render checks, strict
integrated RMS tests and production CLI tests. The audit now accepts27/138
sampled cases across nine map families, with111 unsupported cases rejected.
The rebuilt desktop passes preferences, menus and headless effects/music smoke.

### Endor mixed water/forest startup (2026-11-16)

Raw54207's fixed Endor profile now matches the complete original runner at
Tiny120/two-Empire/default resources. It reuses the growing-neutral-land/cliff
pipeline with water1, neutral grass0, player terrain12, forest21, deep water23
and player zones1/2. All three terrain/elevation/slope grids match without new
geometry algorithms.

| Seed | Objects | Final RNG | Gaia unit/total cost |
|---|---:|---:|---:|
| 1 | 2414 | 3714391971 | 2450 |
| 12345 | 2393 | 2516654529 | 2900 |
| 16160 | 2360 | 3431027007 | 3850 |

The comparison also covers every ordered object and startup pose. Each map
creates36 deep-water fish456 at integer centers, using three constructor draws
and an original2×2 terrain footprint. Their zero-height collision ignores
objects. Two each of marine predators998/1033 consume eight draws and can share
positions with one another. Their exact placement terrain23 agrees with the
original master gate; restriction27 independently permits only23 in the supplied
DAT. Native placement checks both constraints rather than relying on that
coincidence if restrictions change.

The shared packaged suite now includes29 complete cases, native fish health and
animation, Gaia cost/storage checks and rejection of uncompared random starts.
Evidence: `rms-packaged-endor54207-full-findings-2026-11-16.json`,
`rms-endor-assets-provenance-2026-11-16.json` and
`rms-endor-marine-terrain-gate-findings-2026-11-16.json`. Original full runs and
independent resource replays agree for all three seeds. These bounded captures
do not establish other civilization/settings combinations or subsequent gameplay.

Validation passes all29 shared packaged cases,52 general object rows, Forest,
Gaia/owned-foundation rendering, strict integrated RMS and production CLI tests.
The production audit accepts30/138 cases across ten profiles;108 remain rejected.
Desktop preferences/menu/effects/music smoke passes using dummy video/audio.
The final explicit marine master-terrain check also passes all three full Endor
comparisons with full-precision coordinates.

The specialized mixed-land acceptance gates now retain the common cliff-master
validation. Previously they bypassed that validation along with the older geometry
gates. A malformed/missing cliff prototype now rejects before generation with
unchanged RNG and empty output. Both mixed-land profiles have negative fixtures;
all29 complete packaged startup cases still pass.

### Four-biome connection composition (2026-11-16)

Raw54210 now matches complete original runs in all four biome branches at fixed
Tiny120/two-Empire/default resources. It combines water-based land growth,
explicit or randomized zones, seven elevation levels, cliffs, eight terrain
rows and connections replacing water1/22/23 with terrain4. No connection or
cliff algorithm changes were necessary.

| Seed | Biome | Objects | Final RNG | Gaia unit/total cost |
|---|---|---:|---:|---:|
| 1 | Yavin | 2860 | 42721692 | 2250 |
| 12345 | Yavin | 2843 | 805080015 | 1000 |
| 16160 | Kashyyyk | 2900 | 3916911490 | 950 |
| 3000 | Naboo Forest | 2764 | 2227137235 | 2950 |
| 8000 | Reytha | 2807 | 1162255447 | 1250 |

Every ordered object, full terrain/elevation/slope grid, startup pose and native
import matches. The actual Kashyyyk random zones are3/2; native preprocessing
consumes their draws before subsequent script choices. Both player separation
values7/10 are exercised. Native acceptance validates the exact connection
settings and all four compared geometry compositions.

Kashyyyk and Naboo include rows that paint terrain9 onto9 or6 onto6. They must
still execute the queue/growth work. The earlier native validation rejected
these rows; removing that rejection lets the existing algorithm reproduce the
original RNG. Eight isolated9×9 original-worker cases confirm unchanged terrain
but71/68 draws for two clumps (seeds1/12345), or20 draws with zero clumps, for
both height limits7/255. An initial private probe supplied base0 in the wrong
argument slot; its invalid-input artifacts are retained separately. Corrected
worker-entry/gate traces and the five independent full-map captures agree.

The shared packaged suite now has34 complete cases, with negative tests for
uncompared random positions and missing cliff assets. Evidence:
`rms-packaged-composed54210-full-findings-2026-11-16.json` and
`rms-same-terrain-worker-oracle-2026-11-16.json`. Full original runs and separate
resource replays agree for all five seeds. This remains bounded startup evidence,
not proof of all map sizes, player counts, civilizations or later gameplay.

Validation passes all34 shared packaged cases,52 general object rows, Forest,
Gaia/owned-foundation rendering and the strict integrated RMS test. The production
audit accepts33/138 cases across eleven profiles;105 remain rejected. Desktop
preferences/menu/effects/music smoke passes using dummy video/audio.

### Connection-map boundary seeds (2026-11-16)

Seven additional fixed Tiny120/two-Empire runs of raw54210 match the complete
original runner and independent resource replay:

| Seed | Objects | Final RNG | Gaia unit/total cost |
|---:|---:|---:|---:|
| 0 | 2796 | 3947895317 | 1650 |
| 2 | 2860 | 1434243024 | 2200 |
| 3 | 2810 | 807623464 | 1250 |
| 4 | 2792 | 892659483 | 2800 |
| 42 | 2834 | 313647106 | 1400 |
| 99999 | 2777 | 2364668520 | 2550 |
| 4294967295 | 2772 | 1897108669 | 650 |

The original harness initially stopped on missing animal1197. Its previously
captured master/header referenced uncaptured task graphic39; that graphic was
loaded through the original loader before rerunning. Original probe sources
remain intact, with a separate expanded probe and asset-provenance ledger.
All ordered objects, full grids and captured poses agree; four1197 poses each
are additionally covered at seeds0/2/3/4294967295. Gaia building cost stays0 and
storage counter11 stays5. Seed4 retains its earlier full capture, independently
checked by the expanded resource replay. Evidence:
`rms-packaged-composed54210-expanded-findings-2026-11-16.json` and
`rms-composed54210-expanded-assets-provenance-2026-11-16.json`.

All41 shared packaged cases pass with ASan/UBSan, including native import and
startup resource checks, alongside the retained Forest/general-row/foundation
suites. Strict integrated RMS checks pass. No fresh live Windows session was
used for this expansion.

### Inland mixed-land and large fish (2026-11-16)

Raw54203 composes one growing neutral shallow-water land with two player lands,
40 border fuzziness on the neutral land, eight terrain rows, cliffs and two
successive elevation passes over the same ground. The first pass creates five
levels; the second creates seven. Original finalizer arrays independently confirm
the expanded terrain/elevation parameters, including the script's last-wins
scaling directives. Native generation uses the existing algorithms with a bounded
admission profile for fixed Tiny120/two-Empire/default resources.

| Seed | Biome | Objects | Final RNG | Gaia unit/total cost |
|---:|---|---:|---:|---:|
| 1 | Naboo Grass | 1717 | 3082523881 | 1900 |
| 12345 | Naboo Grass | 1724 | 3299116862 | 3750 |
| 16160 | Reytha | 1752 | 682418526 | 2300 |
| 8000 | Zaloriis | 1703 | 147225625 | 1800 |

Full ordered objects, terrain/elevation/slopes, captured startup poses and final
RNG match. Independent original resource replays also agree. Holocron exclusion
now handles the three land centers; large fish450/451/455 reuse456's integer
centers,2x2 terrain footprint, nonblocking collision and three-draw construction.
Their metadata and graphics were loaded through original loaders. Fish450/451
have35 frames at.1s and350 food;455 has30 frames at.13s and225 food.

Zaloriis explicitly creates43 type20 carbon rocks1161 after map-size scaling.
Unlike type10 resources or type30 moving resources, they consume two draws and
retain object facet0. The base constructor's random facet is cleared at54fe56
following sprite creation. The second draw selects the sole sprite frame and
still consumes RNG. Static sprite/render tracing confirms the temporary angle
is not retained;54a0f0 only dispatches graphic sounds, which are absent for5158.
Native placement now follows this distinct constructor path and preserves HP100.
The new resource remains a blocker for subsequent resource and herd placement.

Evidence: `rms-packaged-inland54203-full-findings-2026-11-16.json`,
`rms-inland54203-startup-ledger-findings-2026-11-16.json`,
`rms-inland54203-assets-provenance-2026-11-16.json`,
`rms-inland54203-carbon1161-factory-findings-2026-11-16.json`, and the individual
`rms-text-full-inland54203-1-1-SEED-oracle/resources-2026-11-16.json` captures.
This establishes bounded startup behavior; it does not certify later fishing,
resource depletion, all settings or live rendered-frame parity.

All45 shared packaged cases pass with ASan/UBSan. The retained full Forest,
52 general rows, foundation and transport checks also pass, as do strict RMS
integration, production CLI tests and the desktop dummy-video/audio smoke.
The production audit accepts36/138 attempts across twelve profiles;102 reject.

### Flat Tiny Mos Espa script behavior (2026-11-16)

Raw55014 Tiny retains the shipped malformed `else if SMALL_MAP`: after the Tiny
Sandcrawler block, the original interpreter suppresses the remaining objects,
elevation and cliffs. Native preprocessing already reproduced the conditional
behavior. The flat composition now admits the same Tatooine land/terrain pattern
and verified Gaia buildings without requiring a cliff stage.

| Seed | Objects | Final RNG | Gaia total/unit/building cost |
|---:|---:|---:|---|
| 1 | 2079 | 3909827769 | 3650/3150/500 |
| 12345 | 2097 | 3952924120 | 3600/3050/550 |
| 16160 | 2090 | 109627149 | 3850/3350/500 |

Every ordered object, grid and captured pose matches the full original runner;
independent resource replays confirm startup costs and Sandcrawler counters
(population4=-2, units11=7, military40=2). All elevation and slope cells remain0.
The shared test treats native omitted flat grids as zero-filled original grids.

`set_avoid_player_start_areas` appears inside the Sandcrawler object block.
Actual object-handler opcode77 warns and returns success without row mutation;
native parsing now preserves that specific no-op. Other unsupported directives
still reject. The resulting row has two loose groups of one object each and a
20-tile exclusion distance, rather than the previously compared10. The existing
placement algorithm reproduces it unchanged.

Evidence: `rms-packaged-mosespa55014-full-findings-2026-11-16.json` and
`rms-55014-object-avoid-starts-op77-2026-11-16.json`. These captures establish
Tiny/fixed/two-Empire startup only. Small/larger Mos Espa layouts and the suppressed
building/mountain rows remain unverified and are not enabled by this change.

All48 shared packaged cases pass with ASan/UBSan, alongside retained full Forest,
52 general rows, foundation and transport checks. Focused parser, strict RMS
integration and production CLI tests pass. The audit accepts39/138 attempts
across thirteen profiles;99 still reject explicitly.
The rebuilt desktop preferences/menu/effects/music smoke also passes with dummy
video/audio. No new live Windows or audible-mixing check was performed.

### Migration and selected-land holocrons (2026-11-16)

Raw54216 places the two player islands before a larger neutral island. Its object
rows select the neutral island using script land ID21 (internal31). Five complete
original runs cover all three biomes at fixed Tiny120/two-Empire/default resources:

| Seed | Biome | Objects | Final RNG | Gaia unit/total cost |
|---:|---|---:|---:|---:|
| 1 | Alaris | 1305 | 2998338829 | 2000 |
| 12345 | Alaris | 1273 | 729864312 | 800 |
| 16160 | Reytha | 1233 | 1961976023 | 1200 |
| 8000 | Reytha | 1305 | 2144920549 | 1050 |
| 5000 | Naboo Grass | 1278 | 2980740548 | 800 |

All ordered objects, full terrain/elevation/slopes and captured poses match.
Independent original resource replays agree (Gaia building cost0, storage11=5).
The Command Center row's group radius14 is accepted for its ungrouped single
placement. Existing selected-land resource dispatch handles the later rows.

Holocrons now support a selected neutral land: construct the global candidate
queue for unlimited maximum distance, exclude25 around every land center, force
the selected center's terrain passable for zone lookup, and retain only its
connected zone. The normal master placement gate still uses the original terrain
restriction. Temporary spacing20 removes candidates without changing persistent
eligibility. Static4de830 analysis and full captures verify these distinctions.

The selected handler also forces the last actual queued candidate after a master
gate rejection. It does not force candidates rejected by distance or zone
prefilters. A bounded original probe with nine eligible tiles(70..72,70..72),
seed1 and selected center(40,40) verifies the fallback and queue order. Eligibility
filters before queue insertion, and temporary spacing deletes future queue nodes;
native fallback therefore uses the last remaining eligible/unremoved candidate.

Real original-gate controls distinguish the paths: an entirely shallow-water map
returns gate failure for all nine candidates but creates one holocron at(71.5,72.5),
RNG2073138905 (6962 queue draws plus6 constructor draws). With only the nine
eligible tiles underwater, zone filtering creates none, RNG166830707. Empty
eligibility also creates none while retaining all6962 queue draws. Separate
forced-rejection controls prove controller flow rather than physical collision
geometry; normal-gate and minimum-distance controls are retained too.

Evidence: `rms-packaged-migration54216-full-findings-2026-11-16.json`,
`rms-migration54216-selected-holocron-findings-2026-11-16.json` and
`rms-selected-holocron-fallback-findings-2026-11-16.json`. The resource supplement
retains an inherited cosmetic case label; source/raw-script hashes and actual
rows identify54216. These remain startup comparisons, not whole-match parity.

All53 shared packaged startup cases pass with ASan/UBSan, alongside the retained
Forest/general-row/foundation/transport suites. Focused selected-holocron tests
include the real-water, zone-rejection and empty-eligibility controls. Strict RMS
integration and production CLI tests pass. The production audit accepts42/138
attempts across fourteen profiles;96 remain explicitly unsupported.
The rebuilt desktop smoke passes using dummy video/audio; no fresh live Windows
or pixel/audio-mixing comparison is claimed.

### Five-land islands and wider connections (2026-11-16)

Raw54217 combines two player lands with three neutral islands, seven elevation
levels and water connections (no cliff stage). Three full original runs cover
Kessel, Alaris and Endor at fixed Tiny120/two-Empire/default resources:

| Seed | Biome | Objects | Final RNG | Gaia unit/total cost |
|---:|---|---:|---:|---:|
| 1 | Kessel | 1726 | 3072405541 | 2050 |
| 12345 | Alaris | 1763 | 3707918282 | 2400 |
| 16160 | Endor | 1735 | 999382854 | 1350 |

All ordered objects, grids and captured poses match; independent original
resource replays agree (Gaia building cost0, storage11=5). Native startup now
admits the compared player-border combinations and five growing lands. The
existing fixed-start algorithm correctly places players inside the reduced
border rectangle. Global holocrons exclude all five centers.

The neutral islands retain internal IDs30,35,35 and owner0. Two tight groups of
four nova deposits select only ID30; the duplicate35 islands receive neither
group. Player-only connection kind63 excludes all three neutral owners and uses
water width3/variance1, replacing terrain1/22/23 with4. Exact original metadata
replays capture all99 terrain connection settings and the seven finalized terrain
rows, independently of native preprocessing.

Evidence: `rms-packaged-islands54217-full-findings-2026-11-16.json`, its three
metadata supplements and individual full/resource/comparison files. Metadata
supplement raw records begin four bytes into the16-byte land record and are
labeled[y,id,owner,nextRowX]; IDs and owners are read directly, while full land
records independently supply positions. No new game assets were required.
These captures do not establish larger sizes, other player settings or later
match behavior.

All56 shared packaged cases pass with ASan/UBSan, along with retained Forest,
52 general rows, selected-holocron edge cases, foundation and transport checks.
Strict RMS integration and production CLI tests pass. The audit accepts45/138
attempts across fifteen profiles;93 remain unsupported. The rebuilt desktop
preferences/menu/effects/music smoke passes with dummy video/audio.

### Central basin, random zones and repeated water passes (2026-11-16)

Raw54206 combines a neutral island created before the players, bordered player
lands, random player zones, twelve terrain passes, seven elevation levels,
cliffs and active player-only water connections. Three complete original runs
match at fixed Tiny120/two-Empire/default resources:

| Seed | Objects | Final RNG | Player zones | Gaia unit/total cost |
|---:|---:|---:|---|---:|
| 1 | 1278 | 1896101015 | 2,3 | 1800 |
| 12345 | 1289 | 2743095053 | 3,3 | 3150 |
| 16160 | 1284 | 1733658282 | 3,2 | 3050 |

All ordered objects, grids and captured startup poses agree. Independent resource
replays verify the same output plus owner counters, actual land metadata,
terrain/elevation arrays and all connection settings. The repeated water passes
repaint shallow/rough/deep terrain before the forest rows. The existing workers
and connection algorithms reproduce the composition without changes.

Random-zone draws execute during parsing, before later random object choices.
Native generation's existing runtime preprocessing callback preserves that
ordering. Standalone token dumps without the callback are not used as final
object-row evidence. Seed12345 verifies equal random player zones without
implicitly treating the enemy players as allies.

Evidence: `rms-packaged-basin54206-full-findings-2026-11-16.json` and individual
`rms-text-full-basin54206` full/resource/comparison captures. This remains bounded
startup parity, not evidence for other sizes, settings or subsequent simulation.

Validation: all59 shared packaged cases and retained Forest/general-object,
holocron, foundation and transport regressions pass. The strict RMS suite and
production CLI checks pass; the desktop smoke verifies60 render frames and
audio streaming without a live display or listening comparison. The production
audit accepts48/138 attempts, with90 unsupported attempts rejected.

### Two-player allied roads (2026-11-16)

Raw54218 is compared with mutual owner1/owner2 alliances, Gaia enemies, fixed
Tiny120, two Empire players and default resources. The original alliance check,
fixed-position routine, team finalizer and route worker execute unchanged.
This is an active road comparison: the two player lands form one kind64 record,
not two singleton enemy records that would produce no route.

The original fixed-position routine traverses the shuffled owner list twice,
placing each unassigned ally of the current owner. For exactly two mutual allies,
this produces the same placement order and RNG draws as the existing enemy
helper. Twelve bounded executions verify that equivalence across three seeds
and two border rectangles. Native regression fixtures retain the resulting six
coordinate/RNG cases. Larger allied groups remain rejected.

The profile preserves literal script asymmetries: Alaris paints forests50/20
but replaces terrain10 with road25; Naboo paints forests10/18 but replaces18
with road24. Road terrains24/25/38 now pass the bounded holocron validation;
placement, route search and random-number algorithms remain unchanged.

Evidence: `rms-two-player-allied-fixed-starts-proof-2026-11-16.json`,
`rms-two-player-allied-fixed-starts-oracle-2026-11-16.json` and
`rms-packaged-allied54218-full-findings-2026-11-16.json`. This establishes RMS
startup with captured prototypes and restriction initialization. Complete team
bonuses, shared sight and later allied gameplay are outside this comparison.

| Seed | Biome | Objects | Final RNG | Route draws | Changed route tiles |
|---:|---|---:|---:|---:|---:|
| 1 | Zaloriis26 | 1550 | 3127025553 | 208 | 105 |
| 5000 | Alaris12 | 1577 | 2171223389 | 264 | 243 |
| 16160 | Naboo0 | 1441 | 3058030090 | 244 | 327 |

All three native captures match ordered objects at full coordinate precision,
complete terrain/elevation/slope grids, startup poses and final RNG. The active
route counts and changed tiles above are trace observations from the original.

Independent original resource replays verify Gaia unit/total costs2450,1200,1400
for seeds1,5000,16160 respectively, zero building costs and five Gaia units.
Both player accounts retain575 total/200 unit/375 building costs. All62 shared
packaged fixtures pass with sanitizers, including native import and these counters.
Strict RMS integration, production CLI checks, fixed-start tests and the desktop
menu/render/audio-streaming smoke also pass. The20-suite algorithm run passed
before this profile addition; affected integration/startup paths were rerun after it.


### Central water and enemy starts sharing a zone (2026-11-16)

Raw54212 at fixed Tiny120/two-Empire/default resources grows a large neutral
water land before two smaller player lands. Both enemy players explicitly use
zone11; the water uses zone26. This is separate from allied diplomacy. Ten
terrain rows, seven elevation levels and cliffs compose without connections.

| Seed | Biome | Objects | Final RNG |
|---:|---|---:|---:|
| 1 | Zaloriis26 | 1734 | 3896178188 |
| 12345 | Zaloriis26 | 1771 | 696640726 |
| 16160 | Naboo0 | 1712 | 3193406899 |

All ordered records at full coordinate precision, terrain/elevation/slopes,
startup poses and final RNG match actual original execution. Existing growth,
resource grouping and three-center holocron exclusion need no algorithm changes.
The branches cover variable hunt groups, carbon rocks and the repeated Nova
quantity directive whose last value wins. Uncompared random-position settings
and missing cliff assets remain rejected transactionally.

Evidence: `rms-packaged-central54212-full-findings-2026-11-16.json` plus the
`rms-text-full-central54212` original/resource/native-comparison captures. This
remains bounded startup evidence, not later gameplay or other sizes/settings.

Independent resource replays verify Gaia total/unit costs1550,3950,2350,
zero building costs and five Gaia units. All65 shared packaged cases pass with
ASan/UBSan, retained Forest/general-row/holocron/foundation/transport regressions,
strict RMS integration and production CLI tests. The audit accepts51/138 enemy
map/seed attempts;87 remain explicitly rejected. The separate allied profile
adds three full comparisons without changing those audit figures. Desktop
preferences/menu/render/effects/music-streaming smoke passes with dummy output.

### Motherlode forest land with an inner lake (2026-11-16)

Raw54225 uses four lands: a large neutral forest, an inner neutral lake, then
two enemy player lands sharing zone11. Forest/water zones are26/25. Global
bases46/0/41 are nonforest; a forest land row does not itself select the early
forest creation path. The original phase trace distinguishes that behavior from
a forest global base.

For the compared branches, the original world registry counter is zero on entry
to the object controller. Five rectangle operations run during generation, with
no495020 scenery calls. The automatic phase runs one rectangle operation and
14400 actual495020 calls before manual RMS rows. These observations and the full
ordered object comparisons support the existing deferred scenery scan. The
registry counter is not used as a live-object count, and tracing5cfad0 alone
would miss the separate automatic factory path.

Terrain50 creates automatic carbon objects217; carbon1161 is a separate explicit
RMS row. The native profile keeps both identities, the original object order and
their different constructor draws. Holocron exclusion uses all four land centers.
No generation algorithm or callback stub was added for this profile.

Evidence: `rms-packaged-motherlode54225-full-findings-2026-11-16.json` and
`rms-text-full-motherlode54225` full/resource/native comparisons. Settings remain
fixed Tiny120, two Empire players and default resources; later simulation and
other settings are not established by these startup captures.


| Seed | Biome | Objects | Final RNG |
|---:|---|---:|---:|
| 1 | Kessel46 | 5271 | 980332046 |
| 16160 | Naboo0 | 5485 | 1304177538 |
| 8000 | Reytha41 | 5341 | 3198581591 |

All three native captures match complete ordered objects at full coordinate
precision, all three map grids, captured startup poses and final RNG. The phase
observations described above hold for all three original biome runs.

Independent resource replays verify Gaia total/unit costs1400,2100,1350 for
seeds1,16160,8000, zero building costs and five Gaia units. All68 shared packaged
cases pass with ASan/UBSan, together with the retained Forest/general-row,
holocron, foundation and transport regressions. Strict RMS and production CLI
checks pass. The audit accepts54/138 enemy configurations;84 remain rejected.
The desktop menu/render/effects/music-streaming smoke passes with dummy output.

### Owned Troop Center placement and completion order (2026-11-16)

A separate authored flat120 cliff/forest fixture appends the original54208
Troop Center87 row after Command Centers, workers and scouts. Three seeds and
a duplicate-row control run the actual owned controller and constructors with
captured Empire87 master/header/graphics/sound assets. This does not enable the
whole54208 map, its other buildings or its wall controller.

| Seed | Troop Center rows | Objects | Final RNG |
|---:|---:|---:|---:|
| 1 | 1 | 5989 | 1745024857 |
| 12345 | 1 | 5973 | 3433587427 |
| 16160 | 1 | 6065 | 3908054248 |
| 1 | 2 | 5991 | 2727130514 |

All ordered objects at full coordinate precision, map grids, captured poses and
RNG match. Four constructor draws precede completion reseeding. Local87 paints
its3×3 foundation immediately; enemy87 retains pending27 until visible rendering.
Placement uses strict footprint overlap, including mobiles and earlier buildings.
The duplicate fixture directly exercises rejection against the first87.

RMS import now completes each building's technology refresh in creation order.
Previously, importing all completed buildings together could grant marker31
before the Command Center's dependent451. The original per-owner sequence is
0,486,22,451,31,85,209; effect70 enables307. Ordinary scenario import retains its
existing initialization path. The first87 raises research counter21 from2 to3;
additional87 buildings add160carbon to recorded building cost without repeating
research or population grants. No startup resource charge is applied.

`tools/rms_owned_building_checks.h` verifies these four full fixtures, native
research order/unlock, costs, health/animation and deferred foundation rendering.
Wrong foundation metadata and randomized-position variants reject atomically.
Support remains limited to the compared flat two-Empire composition. Slopes,
mixed additional object rows and forced boundary placement remain unverified.
The subsequently verified last-candidate overlap path is described below.

Evidence: `rms-owned87-bounded-findings-2026-11-16.json`, actual-loader provenance
`rms-owned87-assets-provenance-2026-11-16.json`, and the original full/resource/
research-v2/native comparison captures under `rms-text-full-owned87`.
All68 packaged cases plus the four authored87 fixtures and retained regression
suite pass with ASan/UBSan; strict RMS and production CLI checks also pass.
The rebuilt desktop preferences/menu/render/effects/music-streaming smoke passes
with dummy output; no fresh live Windows visual/audio comparison was performed.

The owned87 guard also rejects quantity-scaling modifiers before generation.
A dedicated negative fixture prevents a scaled group count from being accepted
by the currently single-building-per-owner path; the four completion fixtures
pass again after this admission fix.


### Owned87 forced placement retains overlapping objects (2026-11-16)

Separate actual-controller probes force87 onto a forest tree, an existing scout,
and a local forest tile. All overlapping objects remain registered in state2.
The local foundation still paints nine tiles27, including four formerforest21
cells; the enemy foundation remains pending27. Original4de1b0 unlinks candidate
queue nodes, not world objects. A minimum-distance control exhausts its queue
without invoking the gate, creating a building, charging cost or granting tech.

An additional authored full map uses the87 row at min0/max0, forcing both
Troop Centers over their owners' Command Centers. Native output matches all5989
objects, complete grids/poses and RNG524140293. Import verifies that the existing
buildings survive and new buildings receive the original research/cost/foundation
state. The five owned-building regression fixtures pass with sanitizers.

Native placement now uses the original last-rejected candidate after distance
and zone filtering, preserving overlapping objects. The compared8..14 ring and
0..0 control are admitted; out-of-map forced footprints still reject atomically.
Evidence: `rms-owned87-forced-findings-2026-11-16.json` and the
`rms-text-full-owned87-on-cc` full/research-v2/native comparisons.


### Owned Prefab placement and completion (2026-11-16)

The bounded flat120, two-Empire cliff/forest startup now supports Prefab70:
one per owner, a repeated second row, and the raw54208 loose group of four.
Seven complete comparisons against the original executable match ordered object
records, terrain/elevation/slopes, final RNG, Gaia and owned animation, and
pending foundations. These are authored fixtures, not full54208 support.

| Row form | Seed | Objects | Final RNG |
| --- | --- | --- | --- |
| Single | 1 | 5989 | 1040066035 |
| Single | 12345 | 5973 | 3797195514 |
| Single | 16160 | 6065 | 1428071604 |
| Repeated single | 1 | 5991 | 2617341845 |
| Loose four | 1 | 5995 | 2723706306 |
| Loose four | 12345 | 5979 | 2206864911 |
| Loose four | 16160 | 6071 | 1753002939 |

Prefab centers snap to integer coordinates before collision checks. Each
constructor consumes seven random draws and reseeds on completion. Loose groups
use a separate radius-three candidate queue and consume the quantity-variation
draw even with zero variance. Members pass their own collision checks without
repeating the outer player-distance filter. The existing candidate queue helper
and owned-building placement path handle this; no separate map generator was added.

Each completed Prefab contributes five population capacity and25 carbon to
construction accounting. Tech16 unlocks only on the first completion, with no
research effect or repeated technology counter increment. Native import checks
these counters and chronology, HP800, reset animation, and local/deferred enemy
2x2 foundations. The same test runs retain the five Troop Center cases, including
forced overlap. Unsupported scaling, foundation metadata, population storage and
randomized start configurations reject before generation.

Evidence: `rms-owned70-mode0-findings-2026-11-16.json`,
`rms-owned70-loose-findings-2026-11-16.json`, original loader captures and
`rms-text-full-owned70-{single,double,loose}` full/research-v2/native comparisons.
All research stays local. Slopes, other civilizations, mixed building rows,
partial loose-group exhaustion and boundary fallback are not established by
these fixtures. Farm50, defense building79 and barrier117 still block full54208.


An additional loose-group seed8000 comparison matches all6088 objects, all grids,
poses and RNG1640586513. The shared68 packaged cases and twelve authored building
fixtures pass under ASan/UBSan; strict integrated RMS and standalone CLI checks
also pass. This extra seed is retained as a local full comparison, not counted
as an additional shared regression fixture.


### Wall controller investigation (2026-11-16)

Static original-executable evidence shows that class6 walls take a separate
placement path (`4df5b0`), rather than the ordinary single/group candidate loop.
It caches per-owner boundary segments produced by `499a60`, using player-start
ranges, path search, reachable-terrain filtering and a further pruning pass.
The segment walker can insert gate IDs667,659,64,88, limiting each orientation
to two insertions and skipping four wall positions for each inserted gate.
A ring drawn directly from the requested minimum/maximum distances would omit
this behavior. Gate constructors also require their own annex/head/transform
asset closure. This is investigation evidence, not enabled wall generation.

The six function records and snapshot are retained locally as
`rms-wall117-{4df5b0,499a60,49a030,49a660,49abe0,499d10}-rea-2026-11-16.json`
and `rms-wall117-rea-snapshot-2026-11-16.json`. They identify the original PE
hash and Ghidra12.1.4 provider. Full original execution, native implementation
and seed-matched wall/gate tests remain required before enabling that path.


### Owned Farm placement and completion (2026-11-16)

Five authored flat120/two-Empire cases now match the complete original runner:
three single-Farm seeds, the raw54208 five-per-owner row, and a blocked one-tile
candidate queue over the existing Command Centers. Every comparison covers
ordered objects, all grids, animation, pending foundations and final RNG.

| Case | Seed | Objects | Final RNG |
| --- | --- | --- | --- |
| Single | 1 | 5989 | 1626247642 |
| Single | 12345 | 5973 | 2524091778 |
| Single | 16160 | 6065 | 2983090062 |
| Five per owner | 1 | 5997 | 1477568208 |
| Blocked over Command Centers | 1 | 5987 | 2551954224 |

The ordinary owned placement loop now continues through the shared candidate
queue for repeated single objects. Farm50 skips forced last-candidate placement.
Actual gate controls over existing, unmodified world objects confirm that farms
ignore moving workers/scouts, but reject overlapping farms and Command Centers;
zero vertical collision extent does not mean all collisions are ignored.
The blocked full case produces no farms, no cost or research changes, and no
constructor random draws.

Completed farms have480HP and fifteen stored food, consume four constructor/
completion draws including reseeding, and record50 carbon cost each. Tech20
completes only for the first Farm per owner. Native import checks these values,
including the repeated five-Farm row, unchanged population, and local/deferred
enemy3x3 foundation terrain7. The Farm metadata guard rejects altered storage.

Evidence: `rms-owned50-mode0-findings-2026-11-16.json`,
`rms-owned50-real-gate-controls-2026-11-16.json`, original loader captures and
`rms-text-full-owned50-{single,five,on-cc}` full/research-v2/native comparisons.
Only the compared row quantities and geometry are enabled. Mixed building rows,
slopes, other civilizations, harvesting and depletion remain outside this proof.

The68 packaged cases and seventeen owned-building fixtures pass under
ASan/UBSan after this change. Strict integrated RMS checks also pass.


### Defensive-building startup and further Farm seeds (2026-11-16)

Defense79 now uses the shared owned-building candidate loop for one per player
and the raw54208 four-per-player row, at distances10..13 and spacing6. Four full
original comparisons match every ordered object, terrain/elevation/slope grid,
startup animation, pending foundation and final RNG.

| Row form | Seed | Objects | Final RNG |
| --- | --- | --- | --- |
| Single | 1 | 5989 | 3117704239 |
| Single | 12345 | 5973 | 2132019962 |
| Single | 16160 | 6065 | 510229448 |
| Four per owner | 1 | 5995 | 313705913 |

The original constructor consumes six draws including completion reseeding.
Its random initial heading is overwritten by adjacency handling: isolated
buildings finish at facet2. The verified spacing keeps these buildings apart;
touching-building configurations remain rejected. Spacing removes the inclusive
square from the current candidate queue and persists passable-cell exclusions
for the next owner's queue. Enemy1x1 foundation27 remains deferred until seen.

Native import tests verify1250HP, facet2,125 ore+25 carbon construction
accounting per building, no population grant, and tech11 completion only once
per owner. Tests also reject an unverified zero-spacing row before generation.
Evidence: `rms-owned79-findings-2026-11-16.json`, original loader provenance,
`rms-owned79-facing-static-2026-11-16.txt`, and the
`rms-text-full-owned79-{single,four}` full/research/native comparisons.

Two additional five-Farm cases now belong to the shared building regressions:
seed12345 produces5981 objects/RNG3311600017; seed16160 produces6073 objects/
RNG1320910692. Both place five Farms per owner, with food15 and one-time tech20
confirmed by independent original resource replays. No partial group was found
in these seeds; the separate blocked case still verifies zero-placement handling.

This brings the authored owned-building suite to23 cases, separate from the68
packaged cases. Full54208 still requires mixed rows, walls/gates and its actual
terrain composition; this section does not claim those are enabled.

All68 packaged and23 owned-building regressions pass under ASan/UBSan;
strict integrated RMS checks pass after the defensive-building change.


### Mixed owned-building startup (2026-11-16)

The same owned-building placement path now accepts the compared ordered mix:
Troop Center87 single, Prefab70 loose-four, Farm50 five. Each row validates its
own captured prototype before generation. The common geometry remains the
flat120, two-Empire cliff/forest fixture; other row combinations are rejected.

| Seed | Objects | Final RNG |
| --- | --- | --- |
| 1 | 6007 | 659122895 |
| 12345 | 5991 | 1730317561 |
| 16160 | 6083 | 4222011319 |

Complete native/original comparisons match all ordered objects, all terrain,
elevation and slope bytes, startup poses and pending foundations. Native import
also matches the interleaved completion order: base CC technologies,31/85/209,
then16 and20. Each owner has one Troop Center, four Prefabs and five Farms, with
resource4=21 (remaining population capacity),21=3,98=1085,164=200,165=885.
A malformed Farm prototype in the final row rejects the entire generation
atomically, checking that validation covers later rows as well as the first.

The three cases bring authored building regressions to26; packaged coverage
remains68 cases. Evidence: `rms-owned-mixed-87-70-50-findings-2026-11-16.json`,
the disjoint original-loader installer plan, and
`rms-text-full-owned-mixed-87-70-50` original/research/native captures.
This enables the proved building sequence, not the complete fortified map.

The original wall reference has separately advanced beyond static analysis:
full seed1 executes actual cached boundary generation, gates and annexes after
supplying captured Gaia83 and required original-constructor host context.
It produces6095 objects/RNG3334285395, with an independent replay matching
objects, grids, poses and boundary segments. This remains reference evidence;
no native wall generator is enabled by the mixed-building change.

All68 packaged and26 owned-building regressions pass under ASan/UBSan;
strict integrated RMS checks pass after per-row validation was introduced.


### Persistent building-row spacing and partial Prefab groups (2026-11-16)

An authored fixture now follows the packaged building order with the wall row
omitted: four Defense79, four loose Prefab70, one Troop Center87, five Farm50.
It exposed a real controller interaction: permanent tower spacing must survive
into later object rows, including the Prefab group's inner candidate queue.
The native building path now uses the existing shared row-eligibility grid
instead of resetting its own spacing mask for each building row.

| Seed | Objects | Final RNG | Prefabs, owners1/2 |
| --- | --- | --- | --- |
| 1 | 6014 | 332111031 | 4/3 |
| 12345 | 5999 | 2037640229 | 4/4 |
| 16160 | 6091 | 4185843122 | 4/4 |

For seed1, original tower placement excludes1314 cells; that exact eligibility
grid persists unchanged through the Prefab, Troop Center and Farm rows. The
second owner's inner Prefab queue exhausts after three placements. No fourth
Prefab cost or population grant occurs. Native import therefore matches
resource4=21/16,98=1685/1660,165=1485/1460 for owners1/2 respectively.
Completion order is11,16,31,85,209,20 after the base Command Center technologies.

All three full comparisons match every ordered object, all grids, animation,
deferred foundations and RNG; shared native import tests check the partial
counts and resources. Evidence:
`rms-owned-mixed-79-70-87-50-findings-2026-11-16.json` and its full/research/native
captures, including actual before/after eligibility grids for every owned row.
The29 authored cases remain distinct from the68 packaged cases. Full54208,
wall insertion and elevated building gates are still not enabled by this change.

All68 packaged and29 authored building regressions pass under ASan/UBSan,
and strict integrated RMS checks pass after sharing the eligibility grid.


### Wall boundary controller (2026-11-16)

The native controller now reproduces original499a60's obstruction grid,
consumed direction bytes, eight side routes, reachability, pruning and ordered
wall segments for three authored flat120 Empire fixtures (seeds1,12345,16160).
The shared tests construct its inputs from native-generated cliffs, surviving
scenery and starting objects; they do not replay captured object coordinates.
All16 stage hashes per seed match the original executable. Unsupported
obstructions and malformed grids reject without replacing the output.

Evidence: `rms-wall117-native-prototype-findings-2026-11-16.json` and the three
`rms-text-full-wall117-gatelist-1-1-SEED-stage-inputs-2026-11-16.json` captures.
Only the low direction byte consumed by this controller is reproduced; this is
not a claim of complete original hierarchical pathfinding. Gate creation,
wall-row integration and full packaged54208 remain separate work. These three
boundary comparisons do not increase the complete packaged-map case count.


### Wall and cardinal gate startup integration (2026-11-16)

The authored flat120 Empire wall row now runs through native RMS generation
and import. For seeds1,12345,16160, the complete original comparisons match
all ordered objects, terrain/height/slope grids, startup poses and final RNG:

| Seed | Total objects | Added walls/gates/posts | Final RNG |
| --- | --- | --- | --- |
| 1 | 6095 | 108 | 3334285395 |
| 12345 | 6076 | 105 | 222964401 |
| 16160 | 6161 | 98 | 3621490841 |

The original consumes each owner's ordinary candidate queue before special wall
dispatch, even though wall routes do not use those candidates. Native generation
preserves those draws and the constructor/completion reseeding order. Gate posts
are explicit ordered placements with parent references; RMS import suppresses
implicit annex creation, while regular scenario import retains it.

Shared tests verify all257 imported wall facets, every new object's identity,
position, HP and startup animation, exact wall costs, technology10 completion
without gate-head technology17, and absence of duplicate posts. A native gate
kill also verifies that explicit post links retain existing destruction behavior;
that is an integration regression, not a fresh original death comparison.

Evidence: the three `rms-text-full-wall117-gatelist-SEED-comparison-2026-11-16.json`
results, `rms-wall117-emission-api-findings-2026-11-16.json` and
`rms-wall117-lifecycle-review-2026-11-16.json`. Prototype guards account for
both raw DAT axes and the native asset loader's rotated footprints. This covers
one authored wall-row composition; full packaged54208 and diagonal gate dispatch
remain unadmitted. Separate controlled original diagonal-constructor evidence
is retained for the next integration step.


### Packaged Fortress54208, actual Tiny Naboo branch (2026-11-16)

The unchanged packaged map now executes through native land/elevation/terrain,
scenery, resource, tower/wall/gate, Prefab, Troop Center and Farm startup. The
original reference uses the production derived reader and actual Tiny/fixed/default
settings, with independent resource/research replays. Shared tests cover:

| Seed | Objects | Final RNG | Owner1/2 recorded total cost |
| --- | --- | --- | --- |
| 1 | 1852 | 472822087 | 2200 / 2160 |
| 12345 | 1808 | 3283216374 | 2085 / 2160 |

Every ordered object, all terrain/height/slope bytes and final RNG match. Native
import additionally checks every owned object's absolute ground height and HP,
all trailing identities/positions, wall facets, deferred foundations, population,
costs, and research order22→451→11→10→16→31→85→209→20 after native bootstrap.
Both players have remaining population capacity resource4=21. Gaia startup cost is450.

Two integration fixes were necessary: original ground-building collision uses
hard and late passes, so zero-height bird816 does not block Prefab70 while
ordinary positive-height workers still can; later scenery must include the
footprints of newly created owned buildings. Troop Center hill-mode3 checks the
original two footprint edges against the reference corner height, not the whole
footprint's height range. Modes0 used by other supported buildings do not add a
slope restriction.

Wall routing now includes the original class29/30 deposit query and retained
path-cache bytes. Actual observers verify every obstruction/direction byte in
three authored wall fixtures and both Tiny Fortress cases. Untouched shallow
water can retain the initial passable cache; recomputing the entire grid would
be wrong. The bounded reconstruction uses the verified registration update
rectangles. General terrain edits or unmatched object removals still require
ordered cache-update history; broader cache lifecycle parity is not claimed.

Evidence: `rms-fortress54208-tiny-derived-findings-2026-11-16.json`,
`rms-fortress54208-tiny-cache-findings-2026-11-16.json`,
`rms-owned-building-collision-filter-findings-2026-11-16.json`, and
`rms-building-height-findings-2026-11-16.json`. The base-reader seed1/12345
worlds also match privately (1844/1799 objects), but are not counted as Tiny cases.
Reytha/Zaloriis Fortress branches, diagonal gate dispatch, other civilizations,
settings and later gameplay remain outside this newly admitted profile.

The70 packaged cases,29 authored building cases, three authored wall cases and
strict integrated RMS checks pass under ASan/UBSan. The rebuilt production CLI
passes its file/archive tests and accepts56/138 audited attempts; both new
Fortress Tiny cases render successfully. No live Windows UI/audio check was
performed for this change.
The desktop rebuild and headless menu/game/render/audio-stream smoke also pass.


### Fortress Reytha and Zaloriis branches (2026-11-16)

Two more actual derived-reader Tiny cases match complete ordered objects,
startup poses, all grids and RNG, and pass native import/height/health/cache checks:

| Seed | Biome | Objects | RNG | Prefabs, owners1/2 | HUD population, owners1/2 |
| --- | --- | --- | --- | --- | --- |
| 16160 | Reytha | 1857 | 1539544777 | 1 / 4 | 4/10 / 4/25 |
| 8000 | Zaloriis | 1829 | 2585261580 | 3 / 4 | 4/20 / 4/25 |

The loose Prefab group stops when its placement candidates are exhausted. The
native engine does not force the requested fourth building. Remaining capacity
(resource4) is6/21 and16/21 respectively; total capacity shown in the HUD also
includes the four existing population. Recorded total costs (resource98) are
2015/2140 for Reytha and2010/2185 for Zaloriis, with exactly the original research
order and no grants for absent Prefabs.

The implementation reuses the same terrain, elevation, object and wall controllers.
Only the evidenced biome metadata and object-row composition admission changed.
Zaloriis adds the19/46/50/45/14 terrain sequence and1161/1249 object rows; Reytha
uses10/9/10/6/44 and411. Original caches now match seven fixtures (three authored,
four packaged), including every direction byte and obstruction word.

Evidence: `rms-fortress54208-tiny-derived-metadata-{16160,8000}-2026-11-16.json`,
matching full/resource-replay captures, and
`rms-fortress54208-tiny-cache-{16160,8000}-findings-2026-11-16.json`.
The shared suite now contains72 packaged cases; strict RMS and native desktop
smoke checks pass. The production CLI audit accepts57/138 configurations.
Optional resource rows and other randomized quantities are being compared
separately; these samples do not establish every seed or setting as1:1.

### Fortress optional food rows (2026-11-16)

Five additional actual-derived Tiny starts match the original complete ordered
objects, poses, terrain/elevation/slopes and final RNG:

| Seed | Biome | Objects | RNG | Branch exercised |
| --- | --- | --- | --- | --- |
| 0 | Naboo | 1866 | 3055721841 | No near forage or late hunt row |
| 13 | Naboo | 1804 | 1253119621 | Three forage, two hunt animals requested per player |
| 10 | Naboo | 1889 | 527864596 | One hunt animal requested per player |
| 4000 | Reytha | 1844 | 553662306 | Three forage, one Falumpaset requested per player |
| 7000 | Zaloriis | 1910 | 2138941861 | Two Rontos requested per player |

The shipped54103/54208 scripts independently select omitted/3/6/12 forage and
omitted/1/2/4 hunt rows. Zaloriis omits forage; hunt species are822 on Naboo,
822/1364 on Reytha,1249/1364 on Zaloriis. Admission now recognizes those choices
while retaining all other row-field and geometry checks. Placement itself uses
the existing controllers. These requested quantities are not forced when the
original placement queue exhausts.

The five permanent fixtures also retain original cache, resource, research,
owned height/HP and imported population expectations. Seed10 creates only three
Prefabs for owner2: remaining capacity16, HUD4/20. The other new starts have
remaining capacity21 per owner. Original cache observers independently reproduce
the complete baseline worlds before exporting cache hashes.

Evidence: `rms-fortress54208-derived-sweep-findings-2026-11-16.json`,
`rms-fortress-0-13-10-case-initializers-2026-11-16.json`,
`rms-fortress-4000-7000-case-initializers-2026-11-16.json`, and the corresponding
`rms-fortress54208-tiny-derived-native-{seed}-2026-11-16.json` comparisons.
Nine full Fortress samples establish these branches, not arbitrary seeds,
civilizations, map sizes, diagonal gates or subsequent gameplay parity.

Validation:77 packaged cases plus the retained Forest/general-row/authored
building/wall suites pass under ASan/UBSan. The production CLI audit with the
three actual preset symbols still accepts57/138 attempts (19 resources);
acceptance is not full-original comparison coverage. CLI file/archive tests,
strict RMS tests and desktop headless menu/game/render/audio-stream smoke passed.
No live Windows UI or audio comparison was performed in this continuation.

### Shoreline54205 mixed land, cliffs and water connections (2026-11-16)

Six full original comparisons use the actual derived-reader Tiny/fixed/default
presets. Private evidence files use the label `coastal54205`.

| Seed | Biome | Objects | RNG | Gaia unit costs |
| --- | --- | --- | --- | --- |
| 1 | Zaloriis | 1733 | 1818769083 | 2300 |
| 12345 | Reytha | 1715 | 3269173345 | 2000 |
| 16160 | Yavin | 1723 | 31752613 | 1600 |
| 4000 | Kashyyyk | 1689 | 622934016 | 1950 |
| 5000 | Krant | 1713 | 1581241569 | 1450 |
| 8000 | Naboo | 1704 | 1841981369 | 1250 |

The existing land/elevation/terrain/cliff/connection/object algorithms reproduce
every ordered object, XY position, facet, startup pose, grid byte and final RNG
in these references. Native import also matches all823 retained owned/Gaia
poses and health values, deferred foundations, player costs and population.
Player costs remain575 (200 units,375 buildings), population used4 with remaining
capacity1. Gaia costs are observed directly in each full reference; seed1 also
has an independent complete replay matching objects, poses, grids and resources.

The admission predicate checks the six exact biome terrain profiles, seven
height rows, all99 connection settings, and original cliff settings
5..8/4..10/curl10/water2/cliff3. It admits three per-player land targets
3744/4320/4680 and four original border arrangements, keeping both player rows
consistent. A34-case original parser sweep covers every biome and11 of the12
land-target/border combinations; the six full references cover each individual
choice. This is not an exhaustive cross-product or arbitrary-seed proof.

Evidence: `rms-coastal54205-derived-original-findings-2026-11-16.json`,
`rms-coastal54205-derived-geometry-sweep-findings-2026-11-16.json`,
`rms-coastal54205-six-biome-matrix-2026-11-16.json`, and
`rms-coastal54205-branches-4000-5000-8000-findings-2026-11-16.json`.
Shared packaged coverage is83 cases. ASan/UBSan regressions, strict RMS checks,
CLI file/archive checks and rebuilt desktop headless smoke pass. The rebuilt
production audit accepts60/138 configurations across20 resources; acceptance
alone is not original parity evidence. No live Windows/UI/audio comparison.

### Neutral resource islands and player zones (2026-11-16)

Actual derived-reader Tiny/fixed/default full references now cover Satellites54211
and Watermass54202. Both create two neutral resource islands after the player
lands: original source IDs20/23 become finalized IDs30/33. The existing target
selector and object controller preserve those identities and resource placement.

| Resource | Seed | Biome | Player zones | Objects | RNG | Gaia unit costs |
| --- | --- | --- | --- | --- | --- | --- |
| 54211 | 1 | Alaris | 1 / 2 | 1137 | 3534373653 | 1250 |
| 54211 | 4000 | Naboo | 1 / 2 | 1119 | 50054625 | 1150 |
| 54211 | 16160 | Zaloriis | 1 / 2 | 1109 | 4264635455 | 1450 |
| 54202 | 1 | Yavin | 2 / 3 | 1145 | 2022788982 | 1500 |
| 54202 | 4000 | Endor | 18 / 18 | 680 | 194355643 | 1200 |
| 54202 | 16160 | Reytha | 3 / 2 | 687 | 3389064271 | 2250 |
| 54202 | 8000 | Zaloriis | 18 / 18 | 1126 | 810679061 | 2400 |

All seven comparisons match complete ordered records, XY positions, facets,
startup poses, terrain/elevation/slopes and RNG. The permanent native tests also
verify952 retained poses/health values, deferred foundations, land ownership/IDs,
costs and population. Every player retains cost575 split200/375, population used4
and remaining capacity1. Gaia has five holocrons, no population usage, and no
building cost. These counters are captured directly in each full original run.

One bounded geometry predicate reuses the original controllers for both maps.
It validates the shared four-land layout, exact terrain rows, borders and
land-ID order, while distinguishing ordinal Satellites zones from Watermass's
shared18 or randomized2..4 zones. The original runs above cover shared zones and
both observed random assignments; zone4 and arbitrary seed combinations are not
claimed as newly full-map compared. Other sizes, civilizations and team setups
remain outside this profile.

Evidence: `rms-islands54211-derived-original-findings-2026-11-16.json`,
`rms-watermass54202-derived-original-findings-2026-11-16.json`, and corresponding
`rms-{islands54211,watermass54202}-tiny-derived-native-{seed}-2026-11-16.json`.
The90 packaged regressions, retained authored suites, strict RMS checks and
CLI file/archive checks pass. No live Windows UI/audio comparison was performed.
Rebuilt desktop headless menu/game/render/audio-stream checks also pass. The
production CLI audit now accepts66/138 configurations across22 resources;
remaining rejected profiles still fail explicitly rather than silently using
a different generator.

### Arena54223 early trees, holocrons and wider walls (2026-11-16)

Three actual derived-reader Tiny/fixed/default full runs match generated active
objects, original IDs/positions/facets, startup poses, all grids and final RNG:

| Seed | Biome | Active records | Retained state7 records | RNG | Owner costs98,1/2 | Gaia costs98/164 |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | Endor | 7009 | 157 | 1629495980 | 930 / 1100 | 1500 |
| 4000 | Alaris | 8256 | 141 | 2591708538 | 940 / 1000 | 1300 |
| 16160 | Krant | 6911 | 116 | 3017032858 | 920 / 990 | 1550 |

Raw nonnull world-table counts are7166/8397/7027. Lifecycle captures identify
exactly157/141/116 early-tree IDs becoming state7 during automatic scenery;
they remain state2 through the connection stage in these samples. They are
excluded from active comparisons using the observed states, not inferred from
unit type or position. Native import omits inactive entries while preserving
all creation-ID gaps; it does not claim the same retained-pointer representation.

The map reuses the existing land, dry connection and early-forest controllers.
Connection postprocessing explicitly smooths terrain1 (4e432e/4e4339). Saved
assembly shows its setter is reached only through matching terrain1 neighbors;
a raster without1 and replacements that cannot introduce1 therefore has no
smoothing setter callbacks. The admitted Arena geometry/table enforces those
conditions, and generation also rejects a wet raster before connecting it.

Four separate original controls corroborate the lifecycle distinction. Dry
forest10/20/21 routes repaint429 cells without deleting early trees. One early
tree standing on repainted ground survives final scenery; the other58 are
replaced and become state7. A no-connection sibling replaces all59. This is why
native code must not delete a tree simply because a route repaints its tile.
Water/forest interactions remain rejected outside the evidenced profile.

Arena's holocron row additionally requires the biome's ground terrain, exclusion
30 from every land center, and permanent spacing5. The shared holocron helper
now implements those modifiers and exports the restricted eligibility mask for
later rows; legacy temporary spacing20 and Migration fallback remain unchanged.
The wall controller now accepts the original18..22 bounds and receives bounds
from the RMS row. Original cache observers and native fixtures match obstruction
words and every direction byte for all three Arena starts. The full original
11-stage captures and ordered segments remain local for deeper comparisons.

The reused walled-startup tests cover all active object IDs, native positions,
owned height/HP, completion animation, costs, research order and population.
Arena has used population4, remaining capacity1 and building counter2 for both
players; it does not acquire Fortress's additional building bonuses. Negative
checks cover unsupported holocron modifiers and mismatched wall-distance pairs.

Evidence: `rms-arena54223-actual-tiny-seed1-findings-2026-11-16.json`,
`rms-arena54223-branch-lifecycle-findings-2026-11-16.json`,
`rms-arena54223-case-initializers-2026-11-16.json`,
`rms-arena54223-branch-cache-findings-2026-11-16.json`,
`rms-54223-early-forest-connections-gap-review-2026-11-16.json`, and
`rms-54223-dry-forest-connections-controls-findings-2026-11-16.json`.
Other map sizes, civilizations, diagonal gate emission, wet forest connections
and subsequent gameplay are not established as1:1 by these startup comparisons.

Validation: all93 retained packaged startup cases plus the general/authored
regressions pass, as do strict integrated RMS, production CLI file/archive
checks and the desktop headless menu/render/audio-stream smoke. The actual
Tiny/default production audit accepts69 of138 configurations across23 map
resources; this is an acceptance count, not a percentage of engine parity.

### Tundra54219 barren trees, Cu-pa and ice shores (2026-11-16)

Actual-derived Tiny/default, two-Empire starts now match the full original
runner for seeds1/4000/16160/8000:2765/2704/2723/2692 active objects and final
RNG2106313254/374573099/2541837053/3515303544. These cover all three
source biome branches and both bordered-land orientations. All ordered object
IDs, owners, units, facets and exact positions match, as do all14400 terrain,
elevation and slope cells and captured owned/Gaia startup animation poses.

The geometry reuses existing controllers: two snow32 lands, five elevations,
cliffs and fourteen terrain rows including flat ice patches and barren forests.
The profile retains explicit bounds on map size, civilization, land metadata,
terrain/elevation rows and cliff settings. Native import additionally checks
473 original animation/health records, resource accounting and population.

Explicit barren-tree351 placement now uses its actual static graphic5295 and
carbon100 catalog. Cu-pa1367 uses the existing hunt constructor with verified
HP10, food170, speed1.2, restriction26 and graphic80 (9 frames, duration0.12,
replay0.5). Masters, task headers, graphics and sounds were loaded through the
original routines with byte-consumption and relocation checks before full
startup execution. No placeholder master or skipped constructor was used.

The first comparison exposed a real placement mismatch: original48e33d–48e352
adds side terrain37 when either required side terrain is35. Shore fish69 must
therefore accept cardinal neighbors2/35/37. All33 fish in the first three
references required37; restoring this rule also restores subsequent object
placement and final RNG. This is an explicit original rule, not a rendering
alias approximation. Negative tests reject modified351/1367 health metadata
without changing output or caller RNG.

Evidence: `rms-tundra54219-full-startup-findings-2026-11-16.json`,
`rms-tundra54219-geometry-findings-2026-11-16.json`,
`rms-tundra54219-assets-provenance-2026-11-16.json`, and
`rms-tundra54219-shorefish-side37-findings-2026-11-16.json`. Other sizes,
civilizations and subsequent gameplay are not established as1:1 here.

Validation:97 retained packaged startup cases and the general/authored suites
pass, including native import and invalid-metadata checks. Strict RMS,
production file/archive tests and desktop menu/render/audio-stream smoke pass.
The production audit accepts72 of138 configurations across24 map resources;
acceptance is not a whole-engine parity percentage.

### Yavin55003 temples, ruins and hill placement (2026-11-16)

Actual-derived Tiny/default two-Empire starts match the complete original
runner at seeds1/12345/16160:7881/7917/7891 objects with final RNG
2948084886/449702241/1053053069. Comparisons cover all ordered IDs, owners,
units, facets and exact positions; all14400 terrain/elevation/slope cells; and
captured owned/Gaia animation state. Both mountain1017/1018 alternatives occur.
The geometry uses existing land, elevation, terrain and object controllers.

New catalog entries are Main Temple1295, static Temple1296, Ruins1052,
Plant B1120, water rocks1172/1173 and mountains1017/1018. Their actual master,
graphic, sound and applicable task-header records were loaded through original
readers with exact consumption and relocation checks.1296 is type10 despite
sharing artwork with the type80 ruins; it has no building completion callback.

The full reference exposed two behavioral gaps. Main Temple1295 consumes three
constructor draws followed by a completion draw/reseed; ordinary Ruins1052
consume six plus the completion draw/reseed. An independent authored original
control confirmed both and the single non-reseeded draw for1296. The temple's
hillMode3 gate checks only the footprint's left column and last row against
their shared corner's elevation, allowing a difference of one. This is the
48e697–48e6b6 rule, not an all-flat requirement. Native grouped placement now
accepts an elevation raster for that check and rejects missing/malformed data.
Every captured original temple height-gate success/failure matches the rule.

Native import fixtures include222 startup animation/health records, building
heights and deferred foundation27 for1295. Gaia building costs are4550 in all
three references (4500 temple plus two25-cost ruins); unit costs vary. Both
players retain575 startup cost and population4/5. Negative checks reject
modified new-scenery prototypes and absent/malformed temple elevation while
preserving caller RNG and output state.

The dense forest's original zone calculations exceed the earlier500-million
instruction allowance. The harness retains all guards and executes bounded
500-million-instruction chunks (maximum three), saving progress at each limit;
these runs completed after the first checkpoint. No cache or constructor was
skipped to obtain a result.

Evidence: `rms-yavin55003-full-startup-findings-2026-11-16.json`,
`rms-yavin55003-assets-provenance-2026-11-16.json`,
`rms-yavin-constructor-control-findings-2026-11-16.json`, and
`rms-yavin1295-hillmode3-gate-checks-2026-11-16.json`. These startup cases do
not establish all sizes, civilizations, later terrain changes or gameplay as1:1.

Validation:100 retained packaged startup cases plus the general/authored
regressions pass. Strict integrated RMS, production file/archive checks and
desktop menu/render/audio-stream smoke also pass. The production audit accepts
75 of138 configurations across25 map resources; this is acceptance coverage,
not a percentage of complete engine parity.

### Eredenn55017 neutral lake and frozen scenery (2026-11-16)

Actual-derived Tiny/default two-Empire seeds1/12345/16160 match the full
original runner:2164/2200/2209 objects, final RNG2210266758/2436159394/3370259064.
All ordered IDs, owners, units, facets and exact positions match, alongside
terrain/elevation/slope grids and captured startup animations. Native import
fixtures retain263 original animation/health records and resource counters.

The bounded profile adds two snow player lands followed by one neutral water
land of288 target tiles. Existing position resolution produces the original
neutral centers(68,71)/(55,51)/(70,93); no new random-placement algorithm was
needed. Six terrain rows, four elevation levels and cliff settings5/8/4/10/10/2/3
are checked explicitly. Unlike Tundra, the ice35 row is not flat-only.

Frozen plant1122 reuses zero-height static decoration placement. Seafood458
reuses animated type30 placement with its actual half-tile footprint, resource17
amount225 and graphic5274 (12 frames, duration0.13). Original master/graphic/
sound captures and static sprite-list layout evidence precede comparison;
pose capture verifies that the selected sprite points at the standing graphic.
These zero-height objects do not block subsequent placement. Prototype mutation
checks reject invalid frozen-plant/seafood data atomically.

Evidence: `rms-eredenn55017-full-startup-findings-2026-11-16.json`,
`rms-eredenn55017-geometry-findings-2026-11-16.json`,
`rms-eredenn55017-assets-provenance-2026-11-16.json`, and
`rms-eredenn55017-sprite-layout-static-2026-11-16.txt`. Other sizes, civilizations
and later gameplay remain outside these startup comparisons.

Validation:103 retained packaged startup cases and the general/authored
regressions pass, plus strict RMS, production file/archive tests and desktop
menu/render/audio-stream smoke. The production audit accepts78 of138
configurations across26 resources; acceptance is not whole-engine parity.

### Geonosis55018 cliffs, wildlife and buildable scenery (2026-11-16)

Actual-derived Tiny/default two-Empire seeds1/12345/16160 match the original
runner:2377/2392/2382 objects and final RNG3421012888/1724592410/1712025059.
Ordered IDs, owners, units, facets and exact positions match, as do all three
terrain/elevation/slope grids and captured startup poses. Native import retains
194 original animation/health records plus startup resource/population checks.

The bounded geometry profile reuses existing land and cliff algorithms for a
central neutral desert land followed by two bordered player lands with randomized
zones. Cliff settings are5/10/8/25/1/2/2. The secondary carbon row deliberately
retains the shipped script's base44 even though the map starts on terrain26.
No elevation or connection stage is enabled for this profile.

Captured masters/graphics/sounds/task headers add Orray1471, Acklay1459,
Nexu1461, Reek1463, stalagmites573/582/583, vent616, mountain589 and ore1159.
Orray retains its original hunting class and one-tile clearance. Ore uses its
original twelve-angle graphic. Static scenery uses the original radius-based
position snap and consumes no animation draws for sequence0 graphics.

The third seed exposed an existing collision-rule gap: Nova66 overlaps
stalagmite583 at116.5,7.5 in the original. Original placement48e180 skips
blockers whose master canBeBuiltOn byte is1 at48e8b0, before dimension checks.
The actual master vtables confirm that deposits and these stalagmites share
that gate. The shared native controller now omits buildable-over scenery from
both later-row and within-row blockers. This does not broaden the separately
overridden building placement controller.

Evidence: `rms-geonosis55018-full-startup-findings-2026-11-16.json`,
`rms-geonosis55018-geometry-findings-2026-11-16.json`,
`rms-geonosis55018-assets-provenance-2026-11-16.json`, and
`rms-geonosis55018-buildable-collision-findings-2026-11-16.json`.
Other sizes, civilizations, arbitrary seeds and later gameplay remain outside
these three complete startup comparisons.

Validation:106 retained packaged startup cases plus the general/authored
regressions pass under ASan/UBSan. Strict integrated RMS, production file/archive
checks and desktop menu/render/audio-stream smoke pass. The production audit
accepts81 of138 configurations across27 resources; this measures acceptance,
not whole-engine parity.

### Space Mass54214 elevated asteroid startup (2026-11-16)

Actual-derived Tiny/default two-Empire seeds1/12345/16160 match the full original
runner:1291/1281/1266 objects, RNG3549801262/3681008734/3199497979. Ordered
object records, exact positions, terrain/elevation/slope grids and startup poses
match. The fixtures add82 animation/health/height records, along with transport
population, military counters and cost accounting (735 total per player).

This bounded profile reuses existing geometry for space16 surrounding three
rock42 lands, six terrain rows,27 derived-default elevation rows and kind63
connections replacing space16 with rock42. Complete connection settings and
all land/terrain/elevation parameters are checked before admission. The selected
maps contain heights0 through7; no cliff stage is requested.

Actual captures supply Mynock1203, food crate615, carbon1117 and asteroid
craters1332/1333/1334. Crates retain type20 construction and facet reset; carbon
uses type30 appearance. These crater IDs differ from desert craters1329–1331:
their radii decrease2/1.5/1, their restriction is28, and large crater1332 is not
buildable-over. All three have zero collision height and do not block later
objects. Mynocks use their actual hunting metadata and one-tile clearance.

Air transports retain relative flight height1. Original54fc2c/54fd73 computes
interpolated ground height plus1; placement5c92e0 uses XY overlap, with collision
height only deciding whether an obstacle participates. Nonzero terrain elevation
alone therefore does not change its overlap rule. All six captured transports
spawn on ground height0; nonzero-ground flight arithmetic is statically proven,
not observed in these three startup placements. Native imported object height
is now checked as ground interpolation plus flight offset.

Evidence: `rms-spacemass54214-full-startup-findings-2026-11-16.json`,
`rms-spacemass54214-geometry-findings-2026-11-16.json`,
`rms-spacemass54214-assets-provenance-2026-11-16.json`, and
`rms-spacemass54214-air-height-gate-review-2026-11-16.json`.
Other sizes, civilizations, arbitrary seeds and later gameplay remain unverified.

Validation:109 retained packaged startup cases and the general/authored suites
pass under ASan/UBSan, including native import ownership and absolute object
heights. Strict RMS, production file/archive checks and desktop menu/render/
audio-stream smoke pass. Production accepts84 of138 tested configurations
across28 resources; this is bounded acceptance coverage, not total parity.

### Geddes55007 coupled land-size variant (2026-11-16)

Actual-derived Tiny/default two-Empire seeds1/12345/16160 match1272/1273/1250
original objects and final RNG55711408/2109840983/3123251575. All ordered object
records, exact positions, three terrain grids and captured startup poses match.
Native fixtures add81 animation/health/height records and transport counters.

Geddes shares Space Mass's elevation, connections, assets and object controllers.
Its coupled geometry variant changes only the neutral target to1440, each player
target to3600 and the final terrain patch to720. These values are admitted
together, not as independently interchangeable choices. One or two trailing
mountain1019 rows reuse their previously captured master/graphic data and
existing constructor; full startup confirms both optional-row outcomes.

Evidence: `rms-geddes55007-full-startup-findings-2026-11-16.json`,
`rms-geddes55007-geometry-findings-2026-11-16.json`, and
`rms-geddes55007-assets-provenance-2026-11-16.json`. These three Tiny/two-Empire
startup comparisons do not establish other sizes, civilizations or later gameplay.

Validation:112 retained packaged cases plus general/authored regressions pass
under ASan/UBSan, as do strict RMS, production file/archive checks and desktop
menu/render/audio-stream smoke. Production accepts87 of138 configurations
across29 resources; acceptance is not a complete-parity percentage.

### Space Satellites54215 specific-land resource placement (2026-11-16)

Actual-derived Tiny/default two-Empire seeds1/12345/16160 match1037/1049/1035
original objects and final RNG2907172999/1556233438/3567316545. Ordered records,
exact coordinates, all three grids and captured poses match. Native fixtures
retain59 animation/health/height records and transport/resource counters.

The four-land profile places two2880-tile player lands followed by two144-tile
neutral lands with IDs30/33. Its four terrain rows reuse the same27 elevation
rows as Space Mass/Geddes, but omit both connections and cliffs. The shared
elevation validation is reused; all profile-specific land and terrain fields
remain explicit.

Existing general object dispatch places the selected Nova groups on land30 and
Ore groups on land33 without a new placement algorithm. The full comparison
covers target selection, same-zone filtering and grouped placement on the small
islands, followed by transport startup without connected causeways. This is
additional coverage of the general controller, not just terrain-image similarity.

Evidence: `rms-spacesatellites54215-full-startup-findings-2026-11-16.json`,
`rms-satellites54215-geometry-findings-2026-11-16.json`, and reused Space Mass
asset/air-placement provenance. Other sizes, civilizations, arbitrary seeds
and later gameplay remain unverified.

Validation:115 retained packaged startup cases plus general/authored suites
pass under ASan/UBSan. Strict RMS, production file/archive checks and desktop
menu/render/audio-stream smoke pass. Production accepts90 of138 configurations
across30 resources; this remains acceptance coverage rather than total parity.

### Planets and Moons54213 selected-land holocrons and wildlife (2026-11-16)

Actual-derived Tiny/default two-Empire seeds1/12345/16160 match1207/1214/1230
original objects and final RNG108857928/3607444516/1775171975. Ordered object
records, exact positions, terrain/elevation/slope grids and captured startup
poses match. Native import fixtures add56 animation/health/height records plus
resource and transport counters.

Two2160-tile player lands precede an8640-tile neutral rock42 land with ID31.
The bounded profile checks asymmetric neutral borders, six terrain rows and the
shared27 space elevation rows. Neither cliffs nor connections are present.

The original selected-holocron row has precisely the same parameters as the
previously compared Migration row:land31, five single holocrons, minimum25,
temporary spacing20. Only the profile admission changes; the existing selected
zone and distance controller remains intact. Full comparisons also cover
selected loose Mynock groups of1/2/4 and player-scaled Nova/Ore groups on land31.
No separate algorithm or fabricated object metadata was introduced.

Evidence: `rms-planets54213-full-startup-findings-2026-11-16.json`,
`rms-planets54213-geometry-summary-2026-11-16.json`, and reused Space Mass asset
and air-placement provenance. Other sizes, civilizations, arbitrary seeds and
later gameplay remain outside these startup comparisons.

Validation:118 retained packaged startup cases and the general/authored suites
pass under ASan/UBSan, plus strict RMS, production file/archive checks and
desktop menu/render/audio-stream smoke. Production accepts93 of138 tested
configurations across31 resources; this is acceptance coverage, not total parity.

### Geonosis expanded borders and maximum-RNG zone endpoint (2026-11-16)

Additional full original comparisons for seeds4000/8000/3717145935 match
2278/2353/2323 objects and RNG3481714273/472618545/557507208 respectively,
including ordered records, exact coordinates, all grids and captured poses.
Together with the first three seeds, these cover all four player-border
rectangles, equal player zones and additional food/hunt branches. Geonosis now
retains333 startup pose/health fixtures across six seeds.

The final seed was derived by inverting the original LCG, not found by changing
the script. Original4e30d1–4e3100 computes floor(rand15*playerCount/32767)+2;
with two players, the maximum draw32767 produces zone4. Actual parser execution
confirms zones[0,4,2] at seed3717145935, and the complete original/native startup
matches without an engine change. Other seeds and world configurations remain
outside this bounded coverage.

Evidence: `rms-geonosis55018-expanded-seed-inventory-2026-11-16.json`,
`rms-geonosis55018-zone4-findings-2026-11-16.json`, and
`rms-geonosis55018-expanded-seed-startup-findings-2026-11-16.json`.

Validation:121 retained packaged startup cases and general/authored regressions
pass under ASan/UBSan. This change adds fixtures only; production acceptance
remains93 of138 configurations across31 resources.

### Swamp54221 wet connections, forests and Faamba (2026-11-16)

Actual-derived Tiny/default two-Empire seeds1/12345/16160 match1873/2332/1757
original objects and final RNG2762582302/3056218634/225713344. Ordered IDs,
owners, units, facets and exact positions match, as do the three grids and
captured poses. Native fixtures retain467 animation/health/height records and
original startup cost/population counters.

Two4680-tile dirt11 player lands precede three144-tile neutral lands (IDs30/35/35).
The bounded profile includes randomized player zones, one excluded map border,
twelve terrain rows and exact kind63 wet connection settings. It has no elevation
or cliffs. The existing connection and automatic forest algorithms already match:
terrain17 creates tree414, while terrain19 creates350. The water base means this
case does not enable the still-unverified early-forest wet-connection lifecycle.

Actual prototype captures add explicit414 tree placement and Faamba48. Faamba
is hunting class4 with radius0.5, clearance1, speed0.8, food250 and cost200 food;
it reuses the validated hunting constructor, not the class60 large-hunt branch.
Invalid tree/Faamba metadata and unverified random-start settings reject atomically.

Evidence: `rms-swamp54221-full-startup-findings-2026-11-16.json`,
`rms-swamp54221-geometry-summary-2026-11-16.json`, and
`rms-swamp54221-assets-provenance-2026-11-16.json`. Other sizes, civilizations,
arbitrary seeds and later gameplay remain outside these comparisons.

Validation:124 packaged startup cases and general/authored regressions pass
under ASan/UBSan; strict map checks, production CLI build and desktop dummy-driver
smoke pass. The production acceptance audit accepts96 of138 configurations across
32 resources; this is acceptance coverage, not a whole-engine parity percentage.

### Naboo Swamp54222 plants and team connections (2026-11-16)

Actual-derived Tiny/default two-Empire seeds1/12345/16160 match5334/5355/5309
original objects and final RNG3553018566/4134424987/1844835132. Ordered object
IDs, owners, types, facets and exact positions match, as do terrain, elevation,
slope grids and captured poses.

Two6840-tile grass player lands precede nine terrain rows. The original includes
a self-replacement grass row and a dirt-forest replacement row even when that
source terrain is absent; neither is simplified away. Two authored connection
commands expand to three finalized records: the enemy-team command produces two
singleton records. Existing native team expansion matches without a new controller.
The new profile checks all99 terrain settings for both source commands.

Original plants1121/1125/1127 use graphics5247/5251/5253, with6/6/12 facets.
They share the existing zero-height, nonblocking plant placement path. Mutated
plant metadata and unverified random starts reject atomically.

Evidence: `rms-nabooswamp54222-full-startup-findings-2026-11-16.json`,
`rms-nabooswamp54222-geometry-summary-2026-11-16.json` and
`rms-nabooswamp54222-assets-provenance-2026-11-16.json`. Other seeds, map sizes,
civilizations and later gameplay remain outside this bounded comparison.

Validation:127 packaged startup cases and general/authored regressions pass
under ASan/UBSan, including274 new pose/health/height fixtures. Strict map checks,
production CLI checks and desktop dummy-driver smoke pass. Production acceptance
is99 of138 configurations across33 resources, not a parity percentage.

### Ice Lake54226 bare connections and alternate patches (2026-11-16)

Actual-derived Tiny/default two-Empire seeds1/12345/16160/8000 match
1764/1777/1810/1716 original objects and final RNG2333833765/1892348138/
3913502968/2653551361. Ordered IDs, owners, types, facets, exact positions,
terrain/elevation/slope grids and captured poses match. The first three seeds
use snow-dirt47; seed8000 exercises the alternate grass41 branch.

The original accepts a bare connection command: Ice Lake comments out its whole
settings block. Native parsing now retains the default99 settings without braces,
including at EOF and before another section. Malformed explicit blocks still fail.
A parser regression compares bare and empty-braced forms. Full original execution
confirms one kind63 record with width1, variance0, replacement-1 and cost1.

The bounded profile has a11520-tile ice35 neutral lake and two2160-tile snow32
player lands, seven elevation layers, original cliffs and five terrain rows.
It reuses existing cliff, snowy forest, connection and object controllers.
Missing cliff metadata and unverified random starts reject atomically.

Evidence: `rms-icelake54226-full-startup-findings-2026-11-16.json` and retained
`rms-icelake54226-settings-tiny-derived-inventory-*` files. Other map sizes,
civilizations, seeds and later gameplay remain outside these comparisons.

Validation:131 packaged startup cases (119 general and12 walled cases), including
276 new pose/health/height fixtures, pass under ASan/UBSan. Strict map checks,
production CLI checks and desktop dummy-driver smoke pass. The production audit
accepts102 of138 configurations across34 resources; this is not a parity score.

### Automated unseen-seed comparisons (2026-11-16)

`script/compare_rms_original.py` replaces the per-profile comparison scripts for
new differential runs. It takes a local JSON manifest, executes at most two
original probes concurrently, then compares the native snapshot against each
original capture. It reports `match`, `mismatch`, `native_rejected`,
`native_error`, `original_error` and harness `error` separately. A rejection is
not a match. Missing object/grid tails count as differences; errors do not
silently skip cases. Reports retain the first object/grid difference, counts,
RNG, pose differences, input hashes and native executable hash. Output directories
must be new; original captures may be replayed with `--existing` only when their
seed, civilizations, probe hash and RMS source hash agree.

The adapter tests Tiny120/default resources, two enemy Empire players, with
fixed or randomized placement selected explicitly per case. It compares ordered object ID/owner/type/facet/XY, complete terrain,
elevation and slope grids, final RNG and captured poses. It does not compare
health, absolute object height, runtime simulation or UI. Wider map sizes and
player/civilization combinations require independently verified original probe
contexts; successful seeds here must not be presented as coverage of those axes.

Build with `cmake --build <build> --target swgb-rms-snapshot`, or on this Mac use
`python3 script/build_rms_snapshot.py`. The latter uses the same core source list
and Apple Clang with ASan/UBSan. CMake is not installed on the reference Mac;
the Apple Clang build is the tested route. Run the asset-independent comparator
checks with `python3 script/test_compare_rms_original.py`.

A local manifest is a JSON array. Each entry contains `id` (unique safe name),
`resource` (DRS RMS ID), `seed` (uint32), optional `positions` (`fixed`, the
default, or `random`), and absolute paths `probe`, `oracle`, `source`. The probe is a retained controlled-original Python runner; `oracle` is
its expected full JSON capture, and `source` is the matching extracted RMS file.
No original executable, game assets or private capture files are committed.

```
python3 script/compare_rms_original.py \
  --manifest /absolute/path/cases.json --output /absolute/path/new-run \
  --native /absolute/path/swgb-rms-snapshot --data /absolute/path/Data \
  --python /absolute/path/unicorn-venv/bin/python --jobs 2
```

The first broad run exposed an export defect in the old diagnostic probe: empty
native elevation/slope vectors mean a flat map, but it wrote zero-byte files.
Old `zip`-based comparisons overlooked their missing tails. The new snapshot
writes every implicit zero tile; the comparator still rejects truncated files.
This changes diagnostic serialization, not terrain generation behavior.

Wave1: seeds20261116 and3141592653 were absent from retained full-map fixtures.
All8 cases across Ice Lake54226, Swamp54221, Space Mass54214 and Geonosis55018
match with the corrected snapshot, without engine or profile changes. Original
captures were newly executed, then replayed against the reproducible repository
build. Evidence: `rms-unseen-seeds-wave1-report-2026-11-16.json`. Eight
asset-independent comparator tests cover truncation, extra objects, RNG, poses,
malformed records, duplicate IDs, complete CLI reporting and stale source rejection.

Wave2: the same two unseen seeds also match all8 cases across Naboo Swamp54222,
Planets and Moons54213, Geddes55007 and Yavin55003. No engine changes or new
profile exceptions were needed. Evidence: `rms-unseen-seeds-wave2-report-2026-11-16.json`.
An initial run failed to import Unicorn because resolving the virtualenv Python
symlink selected the base interpreter; the runner now preserves executable
symlinks. Those failures remain classified as execution errors, not engine
mismatches. Final reports replay against one stable native binary and verified
probe/source hashes.

The subsequent shared-code investigation below tests original field selection
before replacing the bordered-start map-name allowlist.

Wave3: boundary seeds0 and2147483648 match8 cases across Tundra54219, Eredenn55017,
Swamp54221 and Space Mass54214. This brings the unseen matrix to24 comparisons
across10 map families. The two boundary seeds intentionally exercise unsigned
RNG state behavior; they do not represent independent initial random streams.
Evidence: `rms-unseen-seeds-wave3-report-2026-11-16.json`.

### Shared fixed-start bounds aggregation (2026-11-16)

The original4e7750..4e77a7 scans every player-owned land, takes the minimum usable
width/height after subtracting twice each radius, and takes maximum left/top
origins after adding each radius. Neutral lands do not constrain the starts.
This differs from using the first player land and from rectangle intersection.

84 controlled original cases varied first, second and both player lands' borders
and radii, with/without a preceding neutral land, both directly and through full
finalization. A further18 cases distinguish the aggregate formula from rectangle
intersection: shifting only the second rectangle by7 changes both starts by7
without reducing the usable span. These are controlled post-parser mutations,
not a claim that shipped RMS independently specifies each player's rectangle.

The shared fixed-start implementation now computes those aggregates. The existing
map pipeline uses it and no longer has a map-name allowlist for fixed bordered
starts. This fixed-mode checkpoint retained the random owned-border rejection; the next
section establishes that mode separately. Multiple authored player-land blocks
remain unsupported. Other world, prototype,
terrain and lifecycle checks are retained.54 direct original fixtures cover the
aggregate path, alongside existing single-region starts and invalid-input checks.

Two complete original/native runs of an authored120 map with asymmetric shared
borders (left10%,right20%,top15%,bottom5%) match all10 starting objects, terrain,
poses and RNG for seeds1/20261116. This map previously hit the name-based rejection;
no new map predicate was added. All24 unseen packaged comparisons still match
after the shared change.

Evidence: `rms-player-border-structural-differential-oracle-2026-11-16.json`,
`rms-player-border-aggregation-discriminator-oracle-2026-11-16.json`,
`rms-common-border-full-startup-report-2026-11-16.json`, and
`rms-unseen-seeds-region-report-2026-11-16.json`.

Validation: all131 retained packaged startup cases, general/authored regressions
and the two new complete bordered-start fixtures pass under ASan/UBSan. The54
aggregate fixtures, existing288 randomized/35 fixed start fixtures and invalid
inputs pass. Strict integrated map checks, production CLI checks and desktop
dummy-driver smoke pass. All24 new packaged comparisons match unchanged.

### Randomized starts through the same aggregate rule (2026-11-16)

108 original cases verify random4e0740 directly and through full finalization,
with equal/unequal player regions and neutral-first layouts. Original5ef140 reads
the byte at game+0x1438; nonzero dispatches4e76a0 to4e0740. Both complete authored
random-start runs explicitly record this call path and original preset registration
without FIXED_POSITIONS. This is a verified runtime selector, not an inferred label.

The shared map pipeline now uses aggregate regions for both positioning modes.
The separate blanket rejection of random owned bordered starts is removed; other
profile/context limits remain.54 additional random region fixtures cover the
minimum-span/maximum-origin behavior, including split-edge and translation
discriminators. Invalid inputs preserve RNG in both modes.

The same authored bordered map matches complete original startup for seeds1 and
20261116 with10 objects and final RNG2756937157/3500518525 in random mode.
The four full bordered-start fixtures now cover both modes. All24 unseen packaged
fixed-mode cases continue to match. This does not admit every packaged map in
random mode or establish other world-size/civilization/player-count contexts.

The snapshot adapter supports `tiny-random`; comparison manifests use
`positions: "random"`. The comparator checks placement mode against original
preset registrations and rejects mismatched contexts rather than comparing them.

Evidence: `rms-random-player-border-structural-oracle-2026-11-16.json`,
`rms-random-player-mode-selector-static-2026-11-16.txt`,
`rms-common-border-random-startup-report-2026-11-16.json`, and
`rms-unseen-seeds-random-region-report-2026-11-16.json`.

Validation:131 retained packaged startup cases and general/authored regressions,
including all four complete bordered-start fixtures, pass under ASan/UBSan.
The108 aggregate-region fixtures, existing288 randomized/35 fixed fixtures,
invalid-input checks, eight comparator tests (including placement-mode mismatch),
strict map checks, production CLI checks and desktop dummy-driver smoke pass.

### Broader dimensions, player counts and civilizations (2026-11-16)

The original player-placement matrix now covers raw square dimensions 120, 144,
168 and 200; 1, 3, 4 and 8 players; fixed/random positioning; seeds 1/20261116;
equal, split and translated owner regions; and neutral-first layouts. All 384
native cases match start coordinates and RNG. Each original case also matches
its separately executed full-finalizer counterpart (768 original executions).
The raw dimensions have not been mapped to the UI's named size presets.
The committed TSV extends the existing shared player-start tests; it does not
add size-specific production behavior.

A separate 16-case original LAND/TERRAIN matrix covers those four dimensions
and player counts at fixed seed 1. Every full grid and all five scheduler/stage
RNG checkpoints match native land growth, smoothing and terrain placement.
Each land requests 3600 tiles with radius 13 and 10% borders; one terrain patch
requests 10% of the map in seven clumps. The retained tests check grid lengths,
64-bit grid fingerprints and RNG. The local differential run checked every byte.
This is a stage comparison with finalized inputs, not a complete packaged-map
startup comparison: objects, forests, elevations and civilization effects are
excluded. Original scheduler logging consumes one draw before the first stage
and one after each successful stage, including the last.

Fourteen further full RMS comparisons cover civilization pairs 7/7, 1/7, 1/2,
2/1, 3/4, 5/6 and 7/8 in fixed and random modes at seed 20261116. The authored
border map matches ordered starting objects, all grids, captured poses and RNG.
These are healthy pre-bonus constructors. Original civilization/tree/team effects
run after RMS creation; the reference world lacks the full master table needed
to execute them safely. In particular, a zero master count would silently skip
unit effects. These matches do **not** establish civilization bonuses, damaged
building graphics, HP or full game initialization parity. Comparison manifests
now accept `civilizations: [1, 2]` (exactly two IDs from 1 through 8) and preserve
reference limitations in reports. The full-map adapter remains 120×120/two players.

Evidence retained locally: `rms-player-region-dimension-count-matrix-oracle-2026-11-16.json`,
`rms-land-terrain-dimension-expanded-prefix-oracle-2026-11-16.json`,
`rms-land-terrain-native-dimension-comparison-2026-11-16.json`, and build-folder
`rms-civilizations-wave1/report.json` / `rms-civilizations-wave2/report.json`.
The stage findings also retain scoped-hook equivalence against both original
baseline captures; only instrumentation dispatch changed, not hook bodies or guards.

A further 16 LAND/TERRAIN cases vary fixed/random placement and seeds
12345/20261116 at dimensions 144/200 with 3/8 players. All tiles and stage RNG
checkpoints match again; all 32 stage cases are retained in integrated map tests.
Evidence: `rms-land-terrain-mode-seed-prefix-oracle-2026-11-16.json` and
`rms-land-terrain-native-mode-seed-comparison-2026-11-16.json`.

Validation: strict integrated map tests and the retained packaged/general startup
suite pass under ASan/UBSan; the suite includes all 18 authored bordered-start
fixtures (four existing plus fourteen civilization cases). Nine comparator tests
pass, including invalid civilizations, native argument propagation and rejection
of a saved capture from a different civilization pair. No production algorithm
change or map-specific admission was needed for these new cases.

### Larger complete RMS starts and effect dispatch (2026-11-16)

The authored bordered startup now matches complete original RMS execution at
144×144 and 200×200 for seed 1, two Empire players: ten ordered starting objects,
all terrain/elevation/slope bytes, animation poses and final RNG. These worlds
still register TINY_MAP; raw dimensions are deliberately independent of named
UI size presets. The common owned-land admission no longer imposes 120×120;
other terrain, prototype, square-world and owner-count restrictions remain.
This proves RMS creation, not the subsequent ordinary civilization/team pass.

The original reference needed larger, nonoverlapping tile/controller/visibility
and queue arenas. The relocated reference reproduces the prior 120 baseline
exactly on objects, grids, RNG, poses, resources, tokens and preset registrations.
The snapshot keeps its old two-player CLI and adds an explicit form:
`DAT SEED TERRAIN CIVS_CSV DRS RESOURCE WIDTH HEIGHT tiny|tiny-random`.
Comparison manifests accept `width`/`height` (default 120), validate the reference
world context and full grid lengths, and pass raw dimensions to reference probes.
Accepting a context in this diagnostic is not a claim that every map supports it.

A separate full original civilization-6 master-table capture loaded all 1,446
nonnull prototypes, with the true table count 1,596. Actual post-RMS tree 9 then
own-team effect 15 dispatch changes unit 933 and 183 class-targeted units,
respectively. This executes original effect callbacks; it does not yet prove the
whole-world team-selection routine or all civilizations.

Three explicitly synthetic original dispatcher controls establish a shared
selector correction: an in-range unit index takes priority over class; a negative
or out-of-range unit index falls back to a nonnegative class; both negative
selectors affect nothing. The native predicate previously intersected selectors
and treated both negatives as a wildcard. The shared predicate now follows the
original; costs, training time, stats, attack and armour use it. Normal captured
civilization commands use exclusive selectors, so this correction is not presented
as a demonstrated mismatch in their ordinary startup effects.

Local evidence: `rms-commonborder-larger-startup-findings-2026-11-16.json`,
`rms-text-full-commonborder-dimension144-60000-settings-tiny-derived-1-1-1-oracle-2026-11-16.json`,
its dimension200 counterpart, and `rms-civ6-selector-controls-6-1-seed1-oracle-2026-11-16.json`.

The larger-start matrix now contains ten complete matches: fixed seeds
1/12345/20261116 and random seeds 12345/20261116 at both dimensions. Retained
regressions also import these maps into Game and verify every terrain tile plus
object identity, owner and coordinates. Larger worlds with three/eight owners
still require complete reference owner contexts; this work does not waive those
requirements.

Original full-table team15 execution also exposed missing native attribute23
application. Search radius is independent of LOS: the original team effect has
separate commands for each. Automatic healing, next-building/resource searches
and aggressive acquisition now evaluate search-radius effects through the shared
attribute machinery, using the builder/gatherer master where appropriate. Tests
cover the 183 captured team targets and independent LOS/radius commands.

Original live HP controls cover completed fortress933, worker293 and a genuinely
created unfinished fortress. Live HP is updated before the signed-short master:
set uses `s16(trunc(d*H/M))`, add uses `s16(trunc((M+d)*H/M))`, multiplication uses
`s16(trunc(H*d+0.5))`. Set/add with zero old maximum produce zero live HP; there is
no minimum-one clamp. The master separately uses truncated set/add and rounded
multiply, with 16-bit wrapping. The native refresh now applies newly appended
HP commands in order rather than adding an aggregate maximum delta. Attribute0
queries use the same per-command signed-short master arithmetic. The technology
cheat no longer applies a second HP adjustment after ordinary research.

Twenty-one retained original controls cover fractional values, reductions, zero,
negative results and command ordering. Repeated research and unrelated refreshes
must not replay old HP commands. This does not establish combined unit-type
replacement/HP-effect ordering; that remains outside these unchanged-master controls.

Additional evidence: `rms-civ6-postbonus-decoded-findings-2026-11-16.json`,
`rms-hp-command-semantics-findings-2026-11-16.json`, and the linked type70/type80
and unfinished-building captures. Whole-world allied-team selection still needs
an independently initialized reference world; the current normal runtime proof
executes tree9 followed by own-team15 directly after RMS.

Validation after these shared fixes: all ten larger full-RMS differential cases
match; the retained packaged/general/owned startup suite and larger Game imports
pass under ASan/UBSan. Focused cost/time, civilization, HP, combat, healing and
automatic-technology tests pass under the same sanitizers. Ten comparator tests
pass, as do eleven malformed snapshot-argument controls. The rebuilt desktop
passes dummy-driver menu/start/pause navigation and 60 render frames with effect
playback, streamed music and EOF looping. This is not a new live Windows UI test.

### Three through eight owners and whole allied-team selection (2026-11-16)

Sixteen complete authored RMS comparisons now match ordered objects, poses,
terrain/elevation/slope bytes and final RNG: fixed seed 1 at 144/200 for every
player count 3–8, plus random seed 20261116 at both dimensions for counts 3/8.
All players are Empire; each owns a Command Center, three workers and a scout.
Independent original owner contexts include captured masters, resource arrays,
research, visibility, queues, object lists, AI and diplomacy. A relocated
2-player control matches the previous reference exactly. The native shared
owned-land/scout path no longer imposes a two-owner limit; other asset, terrain,
square-map and placement-distance checks remain. The original still registers
TINY_MAP, so these raw dimensions do not establish named UI map-size presets.

The original whole selector at601f90 also executes successfully for civilizations
6/6 and6/1 with enemy, mutual-allied and directional diplomacy. Both recipients
have full original master tables (1596 slots,1446 nonnull records). The actual
getters, alliance predicate and effect callbacks run. The configuration gates
are an explicit zero-valued fixture, not a recovered normal-world option mapping;
CRT allocation boundaries remain modeled. Each case restores verified pre-bonus
state. This establishes selection for those raw inputs, not all session setup.

Observed effect orders:

| Civilizations | Relationship | Player1 | Player2 |
|---|---|---|---|
|6/6|enemy, mutual or directional|9,15|9,15|
|6/1|enemy|9,15|4,10|
|6/1|mutual allies|9,10,15|4,10,15|
|6/1|only1 treats2 as ally|9,10,15|4,10|

Thus own teams apply, duplicate civilizations do not stack, alliances are
recipient-directional, and teams are ordered by civilization rather than by
recipient or effect discovery. The existing native selection agrees; no special
civilization/team branch was added. Retained tests check dispatch order and
recipient-specific LOS/search-radius changes.

Local evidence ledgers: `rms-commonborder-count-startup-context-findings-2026-11-16.json`
and `rms-whole-selector-findings-2026-11-16.json`; native matrix report is
`rms-count-full-matrix/report.json` in the build directory. Full game-session
construction, mixed-civilization3–8-owner worlds and unrelated unit catalogs
remain outside this authored RMS evidence.

### Combined prototype upgrades and HP commands (2026-11-16)

Seven actual original109→71 sequences show in-place source-master replacement,
not an ID alias. The source slot/pointer and ID109 remain; target71 stays a
separate prototype. Existing and newly requested109 objects use the copied
source state. HP changes to109 before an upgrade are overwritten by target71's
current state; changes to71 before the upgrade are copied. Later commands to109
affect the source objects, while later commands to71 do not affect them.

For a damaged109 at1000/2500: adding500 to109 then upgrading restores1000/2500;
upgrading then adding500 to109 produces1200/3000; adding500 to71 before upgrading
also produces1200/3000. Repeated upgrades preserve those stats but consume
original animation-related RNG. Native upgrade sprite/RNG equivalence remains
unverified and is not included in the new stat/identity claim.

The implementation replaces transitive ID aliases with stable per-player
prototype records and copied attribute-command histories. This carries the
source/target distinction through HP, other attributes, costs, training times,
attack and armour. Shared DAT assets remain immutable. Gate variants must use
the same stable per-player prototypes so a research refresh cannot turn an open
gate into a pointer-identity mismatch.

Validation: the sixteen retained count/dimension cases and one fresh three-player
seed12345 original run match. The fresh driver passes the complete civilization
list and player count to a separate immutable Empire-only probe. Ten comparator
tests, the packaged/general/owned startup and import suite, and focused costs,
civilization/team, combined upgrade/HP, combat modifiers, healing and automatic
research checks pass; native suites use ASan/UBSan. The file/DRS CLI suite passes,
including a positive three-player scout render and invalid-civilization rejection.
The rebuilt desktop passes menu navigation and60 render/audio smoke frames.

The broader `swgbtool test-combat` still fails building destruction and attacker
spacing checks. A separately compiled pre-change538778b build produces identical
combat diagnostics and failure; no assertions were relaxed. Logs are retained
as `count-upgrade-combat-check.log` and `count-upgrade-baseline-combat.log` in the
build directory. This is an existing gameplay validation gap, not a passing
end-to-end gameplay claim. No new live Windows UI comparison was performed.

### Mixed-civilization multi-owner startup and combat test repair (2026-11-16)

Sixteen additional complete original/native comparisons match ordered objects,
initial poses, all terrain/elevation/slope cells and final RNG. Twelve use
civilizations1..N for every player count3–8 at144/200, fixed seed1. Four use
reversed civilizations8..1 or the nonconsecutive list8,6,4 at200, seed20261116,
with both fixed and randomized placement. Each original owner has independently
allocated, civilization-specific captured masters, resources and research state;
the previous two-owner3/4 reference is an unchanged relocation control. These
cases require no new native civilization or map-profile special cases.

The retained common-border tests import all sixteen into Game and check owners,
unit identities, coordinates, every terrain tile and final generation RNG. They
also check each owner's original startup cost counters:575 total,200 units and
375 buildings; native post-bonus population is4 used with5 capacity, or200 for
Trade Federation. The whole common-border suite passes ASan/UBSan. Local ledger:
`rms-commonborder-mixed-count-startup-findings-2026-11-16.json`; comparison reports
are `rms-mixed-count-full`, `rms-mixed-count-permutations` and
`rms-mixed-count-reverse-random` in the build directory. These are authored RMS
worlds with enemy diplomacy and actual TINY_MAP registration, not complete
session creation, named UI-size presets or mixed-owner allied bonus proof.

The earlier broad combat failure was traced to fixture assumptions. Projecting
an object's screen coordinates does not establish sight; the test clicked
unseen targets and counted subsequent automatic combat as a manual attack.
The fixture now positions its troops within sight and checks visibility before
issuing the same UI clicks. The target described as a Command Center was in fact
dwelling19; the comment is corrected. No visibility, damage or pathfinding code
was changed. This repairs the test rather than proving original right-click
behavior for remembered buildings, which remains separately unverified.

The spacing failure was also axis-specific: attackers were separated alongX
but the check demanded a2-tileY span. It now measures actual maximum pairwise
distance in2D, retaining the minimum separation and engaged-attacker checks.
The final ASan/UBSan broad combat run passes all three manual attack orders,
damage and destruction deadlines, rubble decay, upgrade menus, garrison,
repair, shields and attack-ground assertions. Dwelling damage reaches588/800
in20.07 simulation seconds, destruction takes another36.23, and eight attackers
remain engaged with0.45 minimum separation and3.05 maximum spread. Evidence:
`combat-checked-pairwise.log`. Initial long-distance approach is no longer an
incidental part of this click fixture; this is not a1:1 combat-pathing claim.

### Session player setup, restart state and mixed allied bonuses (2026-11-16)

The actual selector now has 48 controls: player counts 3–8, alternating
civilizations 6/1, four normal diplomacy configurations and four raw option-gate
configurations at every count. Each recipient uses its own complete captured
1,446-master table. Normal cases cover enemies, mutual allies, directional
alliances with duplicate civilizations, and reversed direction. All retain
unchanged RNG. Twenty-four normal dispatches are retained as native golden
tests, including team15 LOS/search 5→7 and team10 speed 1.5→1.650000095.
This extends player-count and alliance coverage, not full-master coverage for
the other six civilizations. Evidence: local
`rms-multiowner-selector-findings-2026-11-16.json` and its six original oracles.

The original selector traverses configured player records without consulting
starting-object counts. Static evidence supports the inference that empty
players still contribute bonuses; runtime controls here contain starting
objects. Native RMS import incorrectly created players only while importing
owned objects. Explicit player setup now precedes object creation, preserving
civilization, human slot and complete configured diplomacy even when placement
produces no objects. Invalid explicit civilization lists fail before replacing
the current game. Calls without civilization context retain terrain-only
diagnostic behavior. Empty-start native regressions cover 3–8 players.

Repeated-session checks exposed two independent shared reset defects. Trigger
runtime vectors retained elapsed time and fired flags when a new scenario had
the same trigger count. Shield-generator indices retained the previous session's
object ordering when the object count stayed equal. Initializers now reset both
states. Separate pre-change and post-change binaries prove all three regressions:
the previous build fails empty-player bonuses, timer restart and swapped shield
indices; the fixed build passes. Evidence: `session-before-after.log` in the
build directory. The expanded bonus/HP/healing/research suite, packaged RMS
startup/import suite and broad combat check pass ASan/UBSan. The rebuilt desktop
passes menu navigation and 60 render/audio smoke frames.

Full session initialization remains incomplete. The desktop still calls the
custom two-player `initSkirmish` path; `initRms` is a diagnostic world import.
At this checkpoint, starting resources, runtime RNG handoff, AI activation,
multi-player victory, camera and setup options still needed an integrated
session path; the following update adds a bounded normal-mode entry point. Original UI/static
evidence maps game+1439 to All Techs and world.config+5be8 to the scenario Full
Tech Tree setting. Early restrictions and automatic technology eligibility also
consult these settings, so suppressing late bonuses alone would be incorrect.
The runtime full-tech cheat is separate. Raw game+1437 suppresses teams; the
complete game+1664 mode enumeration is still unresolved. See local
`session-option-gates-findings-2026-11-16.json` and
`native-rms-session-initialization-audit-2026-11-16.json`. These investigations do
not establish whole-session parity or a new live Windows UI comparison.

The subsequent resource phase has 15 actual executable controls: five ending at
602484 and ten ending at 60260f, with two recipients and unchanged RNG. Normal
mode overwrites resources 0–3 with current modified resources 91–94 plus:

| Raw resource tier | Added constants, in resource-index order |
|---|---|
| 0 or 1 | 200, 200, 250, 100 |
| 2 | 500, 500, 450, 300 |
| 3 | 1000, 1000, 850, 700 |
| Above 3, unsigned | No tier grant |

Sentinel stocks distinguish overwrite from addition; resource92 offset −25
produces carbon175 in the first tier. Afterward raw map37 clamps carbon to at
least475 and adds100 ore. Raw mode2 then overwrites with offsets plus
[20000,20000,5000,10000], while mode1 uses [500,500,150,0]; these later overrides
erase earlier map adjustments. The first map control exposed an inherited getter
stub, retained as failed evidence; the corrected private runner uses the actual
getter. See `rms-post-selector-resource-findings-2026-11-16.json`. Special tier0
mode3/4 branches remain static-only. This phase is not yet integrated into the
native diagnostic importer and must not be applied to ordinary scenario loads.
The next bounded original segment is starting-age research at60260f..6026be;
its mapped calls are static evidence only so far.


### Normal-mode session funds, starting ages and AI activation (2026-11-16)

`Game::initRmsSession` now composes diagnostic RMS generation/import with normal
starting-resource grants, starting-age research and explicit computer scripts.
It validates player count, tiers, ages and script slots, and parses every AI
before replacing the world. Resource grants overwrite only banks 0–3, preserving
starting-object accounting. Normal tiers 0–3 and the subsequent map37 adjustment
use the original controls above. Scenario loading remains separate.

Ten additional actual-executable controls cover raw starting ages 2–7 in normal
mode and ages 3–6 in raw mode7. The normal advanced-age path temporarily disables
the next age, grants the previous age's dependents in ascending technology order,
follows all six prerequisite slots, then re-enables and completes the next age.
It excludes dependent technology62, reloads resource-selected technology IDs
after effects, and clears research-cost counter99. These are shared algorithms,
not per-civilization upgrade lists. Base age2 does nothing. The new API accepts
normal ages2–6; special modes and All Techs are not exposed.

Native golden checks for civilizations6/1 and ages3–6 match original completion
order, complete researched sets, counters21/99 and live Command Center, worker
and scout HP. They use the same common-border RMS setup as the reference.
Research does not spend starting bank resources. Evidence retained locally:
`rms-starting-age-runtime-findings-2026-11-16.json`,
`rms-starting-age-v6-oracle-2026-11-16.json` and the corresponding static assembly.
The original executes actual research, upgrade and registration callbacks with
captured masters and graphics; the harness still models CRT and configured world
state. This is executable comparison, not a new live Windows UI comparison.

AI is installed after funds and age effects, without evaluating during setup.
Repository checks prove the first native evaluation sees the selected age and
funds, buys a worker, and leaves human player1 uncontrolled. Invalid options or
a missing later AI file preserve the prior world, RNG and computer state. A
private shipped-script smoke covers three and eight players using all eight
civilizations: each computer loads714 rules from original `randomgame.per`,
then executes its initialization goal rule during the next30 native frames.
The original AI source remains outside the repository. Original static ordering
and its unresolved authority/timer gates are recorded in
`rms-ai-activation-order-findings-2026-11-16.json`; exact original evaluation
cadence and complete computer registration remain unproven.

The focused resource/research/bonus/healing suite passes ASan/UBSan, including
all four tiers, map37 and advanced-age goldens. Packaged map/import regressions
and broad combat checks also pass ASan/UBSan; the rebuilt desktop passes menu navigation and60
render/audio frames. Local logs are `rms-session-age-check-v3.log`,
`session-original-ai-active-check.log`, `session-start-packaged-check.log` and
`session-start-desktop-smoke.log` (plus `session-start-combat-check.log`) in the build directory. Full-session parity is not
established: original building upgrades draw and reseed the CRT RNG, while this
API currently returns generation RNG only. Desktop menus still launch the
existing custom skirmish; RMS session UI, multiplayer victory, special modes and
runtime RNG handoff remain separate work. Malformed cyclic technology data may
fail after world import; option/script preflight is not a whole-world rollback.


### Upgrade RNG handoff and whole-program PER evaluation (2026-11-16)

Original executable probes now distinguish the building upgrade wrapper from
its base graphic callbacks. A live building type-3 upgrade refreshes a selected
construction graphic first, saves a CRT draw, replaces its snow overlay, then
reseeds with that saved 15-bit result. Overlay draws are discarded by the reseed;
subsequent base graphic initialization can consume further draws. Mobile units
skip the building wrapper. Self-upgrading a building still reseeds; an unchanged
mobile graphic and a prototype without matching live objects consume no draws.
Ordinary HP/stat effects use separate callbacks and must not reseed.

Thirty-three controls cover seeds1,12345 and UINT32_MAX, normal/construction/snow
states, randomized target graphics, building/mobile self-upgrades, absent live
objects and changed mobile graphics. The actual player upgrade callback,
masters, object callbacks and sprite constructors execute. Altered graphic flags
and construction/snow states are explicit discriminating inputs, not claims of
naturally captured gameplay. Local evidence: `rms-upgrade-rng-findings-2026-11-16.json`,
`rms-upgrade-rng-controls-summary-2026-11-16.json` and both referenced full oracles.

Native upgrades now consume the shared legacy stream in the live-object effect
path, never while replaying prototype caches. Renderer and upgrade handling use
the same active-graphic selection. Changed graphics reset animation and implement
the original random-frame/phase draws; unchanged graphics preserve their state.
Construction precedes the building reseed, followed by attack, movement and base
graphic stages. Alternatives within each stage are mutually exclusive. The
stream enters scenario reconstruction immediately before post-RMS civilization
bonuses: placement/completion draws already accounted for by generation are not
replayed. Diagnostic `initRms` still returns generation RNG; `initRmsSession`
returns the stream after starting-age research, which the AI then continues.

The previous binary fails the new original age-RNG regression. Goldens retain
pre-age state3895143042 and post-age states19483,2618,28080,28080 for raw ages3–6.
Full visual callback parity remains incomplete: snow/delta visuals, foreign-civ
substitution and arbitrary object-list ordering need further comparison. Native
initial replay holds still follow the standing/idle update path; non-idle
randomized replay holds are not yet preserved through later updates. Other
world RNG consumers still use native behavior, so this is not whole-match
randomness parity.

AI investigation also found a separate shared mismatch: original PER evaluation
scans the entire ordered program. Actual original `40f910` controls visit every
record in programs of0,1,96,97,200 and1423 no-op rules. Native evaluation now
removes the arbitrary96-rule slice and persistent cursor; an authored201-rule
regression checks that the last rule sees earlier actions in the same pass.

Timing remains explicitly bounded. Sixty-eight original gate controls establish
first-update flag handling, the20-eligible-call PER counter, outer authority
branches and world-delta conversion. PER has no additional elapsed-time gate;
its constructor argument2000 is rule capacity, not milliseconds. Local host-step
admission accepts whole elapsed intervals of50–100ms, skips shorter intervals,
and caps longer ones without a50ms catch-up loop. Replacing the native0.25s
interval with20 render frames would therefore introduce another approximation.
The interval is retained and marked until world-step admission is integrated.
Original player updates also save/reseed around their AI branch; that outer
wrapper is not yet mapped into native world updates. The two-draw AI regression
proves direct PER-action stream continuity, not full original player-tick RNG.
See `rms-ai-timing-findings-2026-11-16.json`,
`rms-ai-timing-gates-oracle-2026-11-16.json` and
`rms-ai-localstep-per-scan-oracle-2026-11-16.json` for executed/static boundaries.


Validation: the ASan/UBSan suite passes21 native/original upgrade controls, the
mutually exclusive graphic-branch regression, all starting-age RNG goldens and
two consecutive AI draws from each returned post-age state. Existing research,
HP, allied bonuses, healing and controller checks also pass. Shipped714-rule
programs execute initialization rules with three and eight configured players.
Packaged map/import and broad combat regressions pass, and the rebuilt desktop passes menu
navigation plus60 render/audio frames. Local logs in the build directory:
`session-upgrade-rng-before.log`, `session-runtime-after.log`,
`session-runtime-original-ai.log`, `session-runtime-packaged.log` and
`session-runtime-desktop.log` (combat: `session-runtime-combat.log`). The21 native controls exclude the12 original
construction/snow controls pending equivalent native state fixtures.


### Local simulation admission and player/world RNG wrappers (2026-11-16)

`LocalSimulationClock` now implements the verified normal-local host-time branch.
It takes absolute unsigned32-bit host milliseconds, skips intervals below50ms,
accepts the actual50–100ms interval, caps larger gaps at100ms and discards excess
rather than running catch-up ticks. It preserves the original zero-timestamp
sentinel and unsigned wraparound. A fresh clock admits a zero-time first step.
Suspension preserves the last accepted timestamp and sets the original rebase
flag: the next eligible timestamp advances neither simulation nor AI. Short
rejected samples do not consume that flag. Replay-forced and synchronized/network
admission are deliberately outside this path.

Evidence includes32 additional original admission controls, pause/resume and
wrap sequences, and the original delta/body-gate instructions. The raw contexts
are explicit, with actual conversion instructions; this is not a captured full
Windows event loop. See `rms-normal-local-admission-findings-2026-11-16.json` and
its linked probes. The clock is neutral about speed. `Game::updateLocal` uses the
original new-game default1.5: independent writes at61e61f and4247da both store
0x3fc00000. Accepted66 host milliseconds therefore become99 simulation milliseconds.
No native speed-selection UI is added here.

Desktop live play now uses this entry point. Input/HUD handling and camera
movement run between admitted steps; production, triggers, AI, movement and
combat do not. The original order of the existing native phases is retained by
extracting the production/decay phase and gating both simulation blocks. Direct
`Game::update` remains an explicitly admitted simulation-step API for tools.
Pause, menu and focus transitions mark clock suspension immediately, including
transitions within one SDL event batch. Events received after Resume in the same
batch are no longer discarded by the old `wasPlaying` guard. The desktop smoke
loop uses deterministic33ms host samples through the same admission API.
At this milestone native commands still took effect immediately in the input
phase. The subsequent command-dispatch section records the bounded queue
integration; SDL multi-event coalescing remains unproven.

The original normal AI gate replaced the earlier 0.25 s timer. It evaluates
on the first full controller call and then whenever the periodic counter
reaches 20. The seed 2 recordings below establish owner-specific initial
counters and the first eligible controller visit in fresh local play.
Skipped host frames and resume rebases do not increment the counter.

Actual executable controls establish234 player-wrapper cases and45 world-tail
cases with controlled object/AI callbacks that invoke the real CRT generator.
Gaia has no normal-player reseed. Every instantiated normal player, including
humans and inactive status values, saves one15-bit draw before its AI branch and
restores it afterward. After players, the original world saves/restores another
draw around auxiliary passes and consumes a final draw without reseeding.
See `player-world-rng-wrapper-findings-2026-11-16.json` and its two v2 oracles.
These execute original wrappers with explicit callback bodies; they do not
establish full original AI or active-object gameplay execution.

Native AI updates now apply the normal-player wrapper to configured slots,
including slots without a loaded script, then apply the world-tail RNG steps.
Serialized SCX secondary-player record count is retained independently of
active-player flags; authored diagnostic scenarios infer slots when no table
exists, while RMS supplies the explicit configured count. Malformed counts fail
before replacing the world. Six native regressions match original empty-world
seed1 outcomes for1/2/8 slots with0/4 discarded AI draws, including inactive
normal records. Outcomes are observed through the next real PER draws; script
reload preserves each player's previous random result. Existing upgrade and
starting-age regressions now account for the player wrapper before observing
PER draws, rather than assuming PER is called directly from map generation.

Whole-world parity remains open. The subsequent owner-barrier integration
replaces the global production/object passes described at this milestone.
Original secondary-list/manager callbacks and victory-time RNG
consumers are not fully mapped. The verified empty-world wrapper state must not
be generalized to arbitrary moving/combat worlds or null holes in a player table.


The admission integration also exposed an observable integer-clock defect:
1,000 accepted66ms host intervals at1.5x should reach99,000 world milliseconds,
but accumulating float0.099 seconds made native PER `game-time` report98.
The before-build regression fails this exact boundary. Host-driven updates now
recover integer milliseconds, apply unsigned32-bit addition, and pass the exact
absolute time separately from float physics delta. The regression then reports99;
a near-UINT32_MAX control checks wraparound. Direct diagnostic steps retain their
existing elapsed-time API; switching to host admission rounds its sub-millisecond
remainder at the integer-clock boundary.

Validation logs are local in the build directory: `local-step-gameplay-v2.log`
(full resource/upgrade/research/AI suite), `local-step-focused-final.log`
(normal-speed integration), `local-step-integer-before.log` and
`local-step-integer-final.log` (clock regression), `local-step-packaged.log`,
`local-step-combat.log`, `local-step-original-ai.log`, and desktop smoke logs.
Sanitizer suites cover the normal clock, between-step camera/selection/orders,
frozen production/movement/AI on rejected samples, pause/rebase, calls1/20/40,
inactive configured slots and malformed-count preservation. Packaged maps and
combat pass; shipped714-rule scripts still initialize with three/eight players.
The desktop smoke exercises60 timestamp-driven render/audio frames. These are
bounded executable/static comparisons and native regressions, not a new live
Windows screen or full-world deterministic replay comparison.


### Local command dispatch and owner phase barriers (2026-11-16)

Original command manager `432900/446970/446b90` copies payloads into a
2,000-slot ring and drains by ascending physical slot before player updates
(`61f715`, player loop `61f85e`). Draining keeps the write cursor: after
1,999 consumed commands, the next three dispatch as 2001, 2002, 2000.
Pending commands survive pause and skipped host calls; they do not force
simulation admission. The previously labelled queue-count field at manager
`+1614`, object `+4`, actually enables replay-file handling.

Native context/right-click movement, resource work, healing, repair, attack,
garrison and building rally clicks now capture actor/target IDs and destination
at input time and dispatch only on admitted world steps. Camera/selection
changes cannot redirect the captured command. New sessions clear the ring.
Other HUD/special-mode, production and AI command emitters still use direct
native handlers; replay, network serialization and exact original opcode
validation are not implemented by this queue.

The native world now completes each owner's production, work, movement/combat
and garrison phases before that owner's AI, ascending Gaia then normal owners.
Global target scans remain intact, and occupancy is rebuilt after spawns.
This is an owner barrier correction, not exact within-owner traversal parity.
Original `4af380` walks live lists: appends may execute immediately and removal
swaps the last entry into the vacancy. Eight original-code mutation controls
cover those mechanics. Awake/sleep/auxiliary membership depends on constructor,
wake and deferred-sleep transitions; it cannot be inferred from unit type or
whether the object is alive. Native phases, global capture/group planning and
projectile/remains containers still differ from that lifecycle.

Local evidence: `rms-local-command-{dequeue,ring}-oracle-2026-11-16.json`,
`rms-local-command-ring-findings-2026-11-16.json`, and
`object-update-list-{findings,controls-v1-oracle}-2026-11-16.json` in the private
Windows reference research directory. These execute original queue/list code
with controlled payloads/callbacks, not an end-to-end Windows match.


Validation: ASan/UBSan checks pass for physical-ring wrap/overwrite/lifetime,
command admission, selection/camera snapshots, pause retention, session reset,
deleted actors and rally-point capture. Four owner-barrier controls compose
original upgrade RNG callbacks with real native queued research completion and
PER observations, covering neither/first/second/both owners researching. The
fixture uses a temporary technology because the original chosen technology is
civilization-disabled; the production disable gate is preserved.

The broad cost/bonus/research/healing/controller suite, combat/garrison suite,
and packaged Forest/startup/import regressions pass. Shipped 714-rule AI
initialization passes with three and eight players. The rebuilt desktop passes
menu navigation and 60 render/audio frames with effects and streamed music.
Local build logs: `local-command-check.log`, `owner-order-bonus.log`,
`owner-order-combat.log`, `owner-order-packaged.log`,
`owner-order-original-ai.log`, `owner-order-desktop.log`. This validation does
not establish a complete-match equivalence or a new live Windows UI comparison.

### HUD command dispatch and object sleep/wake evidence (2026-11-16)

Stop, stance, formation movement, alarm/return-to-work, gate locking, rally
removal, garrison ejection, training and production cancellation now enter the
same admitted-step queue as context commands. Payloads retain actor/building
IDs, unit IDs, formation and desired alarm/lock states. Cursor activation and
formation preference remain immediate UI state. Dispatch resolves live owned
objects and retains existing affordability, capacity, eligibility and refund
checks. Individual garrison portraits capture passenger IDs, not changing
portrait indices. Training resolves the captured unit ID again against current
production options rather than replaying a menu index.

Static original-code evidence identifies Stop1 (`44d2e0/44ac50`), stance18
(`44e680/44c310`), training119 (`5bdd30/5bc530`), alarm127 (`5be190`), and
return128 (`5be1e0`) as queued snapshots. This does not establish all native
handler semantics or exact packet serialization. In particular, original Stop
also has last-identical-command suppression within500 host milliseconds;
that submission layer is not yet ported. Formation/ejection/cancellation use
the shared native admission contract, without a claim of complete original
opcode equivalence. See local `rms-hud-command-queue-findings-2026-11-16.json`.

Research is not blindly deferred: original emitter `5bd0c0` immediately marks
the building and reserves pending costs through `5d4f60`; dispatcher `5ba460`
reverses these through `5d5010` before execution. Native research still follows
its previous direct path pending that accounting integration. Target-cursor
orders, construction placement, deletion, cheats and AI emitters also remain
outside this batch. Mixed direct/queued paths are not full command-order parity.

The original awake/sleep investigation now has21 executed flag/counter controls
and12 executed target-reference transitions. Animated/moving units do not sleep
merely because they are idle. `40ad40/40adc0` release the old task **target** and
acquire the new target; an unchanged target is a no-op. Static target acquisition
wakes it, and releasing its final reference requests deferred sleep for the
verified state/HP conditions. Animated release `422e50` decrements its counter
without requesting sleep; combat/building release extends it with notification.
Death wakes the object; destruction/removal occurs later through the update
return and virtual destructor. The native immediate-inactivation/separate
Remains model does not yet represent those original list transitions.

One bounded behavior is corrected now: native base/static types10/15 no longer
advance sprite animation timers. Original base update `54ef00` has no animated
sprite update; animated `422cd0` supplies elapsed time, and drawing reads the
stored frame rather than a wall-clock animation phase. Tests use actual Gaia
base10 decoration/tree411 plus animated20 and mobile70 prototypes. Gaia trees
348/349/411 are type10 in retained original master-loader controls. Type15 is a
separate specialized class, and the inspected original load path does not map
native compatibility type90 to15. No type90 behavior is changed.

Local evidence: `object-sleep-lifecycle-{findings,controls-v1-oracle}-2026-11-16.json`,
`object-task-reference-controls-v1-oracle-2026-11-16.json`,
`object-factory-animation-findings-2026-11-16.json`, and
`object-disk-runtime-type-findings-2026-11-16.json`. Flag/counter and action-setter
controls execute original instructions with explicit ID lookup/registration
boundaries; factory and drawing conclusions are static analysis, not a new live
Windows UI or pixel-rendering comparison. Exact persistent list membership,
deferred migration and dying-object destruction order remain unimplemented.

Validation for this batch: ASan/UBSan passes real HUD press/release controls for
Stop/stance actor capture, deferred formation movement, duplicate desired alarm
state, rally removal, paid training/cancellation/refund, and individual passenger
ejection after selection changes. Static/animated clocks and paused animation
also pass. The full cost/bonus/research/healing/AI suite, owner-barrier/RNG checks
and combat/garrison/formation regressions pass; desktop menu/navigation and
60 render/audio frames pass. Build logs: `hud-queue-local.log`,
`hud-queue-bonus.log`, `hud-queue-combat.log`, `hud-queue-desktop.log`.

A further13 original-code death-boundary controls establish the base-class
sequence needed before list removal can be ported safely. With no remaining
resource and undead mode disabled, state5 advances to7 and invokes dead-unit
creation; the next update advances7→8; only a later update returns nonzero for
iterator removal. Decaying a positive resource to zero adds another update
before that sequence. Animated overrides add dying-graphic states and inspect
sprite completion before advancing its animation. Pending sleep/containment,
descendant overrides, actual dead-unit creation and final destructor effects
remain separate boundaries. See `object-death-boundary-findings-2026-11-16.json`
and `object-death-boundary-controls-v1-oracle-2026-11-16.json`. These controls do
not make the native Remains lifecycle equivalent to those original objects.

Cancellation has two original paths: training119 calls `557440`, scanning
backward for the last matching unit-ID group and cancelling only within that
group; opcode117/submode4 calls `5575a0` with a flattened queue index. The exact
binding of each original UI cancellation control is still unresolved. Native
queue-cell cancellation keeps its existing indexed semantics, now deferred;
it is not silently changed to a type-based cancellation on incomplete evidence.

### Target cursors and final-removal boundaries (2026-11-16)

Target-cursor patrol, guard/follow, heal, unload, repair, garrison and attack-ground
now use the same admitted-step queue. Clicks retain selected actor IDs, the
chosen target ID and/or world destination, not screen coordinates or later
selection. Accepted emission closes targeting immediately; gameplay execution
and its success/failure feedback happen at dispatch. Read-only eligibility
checks preserve targeting for invalid repair/heal/friendly-target clicks;
unload pathfinding remains deferred to its gameplay execution. Dispatch resolves
live targets again, so death or ownership changes do not retarget the command.
This extends native admission consistently, without claiming every original
opcode, pending-state marker or UI failure path is mapped.

Four real-HUD regressions cover patrol, guard, deleted guard targets and repair
through selection/camera changes. ASan/UBSan local admission and complete
cost/bonus/research/healing/AI regressions pass. Desktop launcher/menu and
60 render/audio frames pass. Logs: `target-queue-local.log`,
`target-queue-bonus.log`, `target-queue-combat.log`, `target-queue-desktop.log`.
Research reservations, construction placement, deletion, cheats, AI command
emission and duplicate-command suppression remain separate outstanding paths.

Object lifetime investigation now includes four actual final-removal controls:
`4af380` invokes the state8 update and class-specific virtual destructor for
base10, mobile70 or building80, then `4c4050/4aeff0` removes owner membership and
world deregistration follows. Derived live updates and full descendant cleanup
are not established by these final-callback controls. Existing-selection cleanup
at `4c1960` removes state>=7 or contained objects; HP-driven dying states3..6
alone are different from explicit-kill deselection. Sight-grid changes are not
proof of physical collision removal.

Eight additional controls use retained real Gaia masters411/349, selected and
unselected, with resource amount0 and HP0 or50. HP0 proceeds through owner
updates: state3/dying graphic5242; state7/dead-unit415 request and deselection;
state8 with membership retained; then owner/world removal. HP50/resource0 stays
in state2 with membership unchanged. Graphics, actual dead-unit allocation,
fog and bookkeeping boundaries are explicitly modeled. This proves the
HP-driven entry, not the actual gather-depletion caller, which still needs
tracing. No native awake-list or death-registration change is shipped here:
`active=false` and `Remains.age` are not substituted for these original states.

Evidence is retained locally in `object-membership-removal-findings-2026-11-16.json`,
`object-final-removal-controls-v1-oracle-2026-11-16.json`,
`object-real-resource-depletion-findings-2026-11-16.json` and its v6 oracle.
The next integration prerequisite is the actual depletion/state-entry and
dead-unit creation path, followed by separating actionability from persistent
update-list membership. Rebuilding lists from `active`, or assigning a fixed
removal delay to every exhausted resource, would encode the wrong algorithm.

The subsequent nine actual gather-update controls close the decrement boundary:
`404ee0` through target/worker virtualFC `5519b0` changes resource amount but not
target HP, state or membership. Exact exhaustion requests the worker's
search/drop-off state; it does not invoke target kill. The acquisition
constructor `404160/40ad40` adds a target reference without initiating death.
Thus a target already in state3/5 can finalize on later owner updates, while
state2/HP50 remains alive after exhaustion. The unresolved earlier preparation
path is now narrowed to task selection `409a60 → master+104 task-table virtual+4`
and its felling/attack action. Local evidence:
`gather-depletion-entry-findings-2026-11-16.json`,
`gather-depletion-entry-v1-oracle-2026-11-16.json`, and the companion assembly.
This is an explicit remaining mismatch with native gather's immediate
`killObject` call, not evidence that native resource death is already equivalent.

Regular gathering now uses the original task work factor and owner resource
multiplier, separating source removal from carried credit. The shared arithmetic
retains the original float stores around capacity adjustment and the final
small-remainder flush (which can exceed carrying capacity). All 93 PC64 controls
from `gather-arithmetic-controls-v2-oracle-2026-11-16.json` are embedded as
bitwise checks for remaining amount, carried amount and credited increment.
Double intermediates match these controls; this is not proof of every x87
extended-precision input. Alternate PC53/PC24 controls are not native goldens.
Effective job-prototype research modifiers remain a separate integration gap.

Ten preparation/damage controls further narrow felling. Action110 selects an
ordinary attack9 child for a living tree, rather than treating task workValue1
as a duration. Actual base-resource damage (`5517f0/5518f0`) sums packet attack
amounts without armor-class matching: the supplied worker packet lowers real
Gaia348/349 HP50 to25 then0, leaving resource amount and object state unchanged.
Lethal damage wakes the target; its later owner update admits death. Reload
comes from master+150 through object+174 and is decremented before action update.
The exact selected worker prototype and complete timed attack-to-gather sequence
still need execution. Native fixed-time felling, immediate exhaustion removal,
and owner vector traversal remain explicitly unported. Evidence:
`tree-task-felling-findings-2026-11-16.json` and its preparation/damage controls.

Actual task selection (`409a60 → 5f7a50`) now confirms worker123 selects its
header task0/action110 for real living Gaia349 and retains prototype123. The
original-loaded civilization1 attack packet also matches the DAT packet (sum25).
This closes that bounded worker case, not base-worker83 job switching or timed
attack release. Local controls: `tree-worker-task-selection-v4-oracle-2026-11-16.json`
and `tree-worker123-header-oracle-2026-11-16.json`.

Validation of the gathering integration: the focused and broader gameplay suites
pass under ASan/UBSan, including the 93 arithmetic goldens. Combat checks pass
resource work, automatic gathering, drop-off, construction, repair and garrison.
Logs: `gather-local.log`, `gather-bonus.log`, `gather-combat.log` in the external
build directory. These do not establish full-match or awake-list equivalence.
The rebuilt desktop also passes preference/menu checks and 60 smoke frames with
rendering and effects/music decoding (`gather-desktop.log`). SDL dummy drivers
were used; this is not a new visual or audible comparison with Windows.
Four additional original reload/readiness controls confirm worker123 reload2.0,
with `444da0` decrementing/clamping its counter before `409870`, and `444ae0`
accepting counter<=0. The remaining timed-path prerequisite is actual graphic7245
and sprite/controller release followed by attack-to-parent-gather transition.
Evidence is frozen in `tree-worker-reload-controls-v1-oracle-2026-11-16.json`
and `tree-worker-task-reload-findings-2026-11-16.json`; worker83 fallback remains
untested. No native felling timing change is inferred from reload alone.

### Gathering HP independence and attack animation evidence (2026-11-16)

Native resource work no longer scales HP by the fraction of resources remaining.
The original `404ee0 → 5519b0` controls change amount only. A native regression
uses a temporary positive-HP Gaia102 prototype with its original gathering task:
it confirms partial gathering preserves HP50, and further gathering after
independent damage preserves HP37. The first assertion failed before removing
the proportional-HP block. The fixture restores its DAT prototype on exit and
avoids depletion, so it does not claim the remaining death path is corrected.

Actual graphic7245 loading, sprite construction/update and attack9 now confirm
an eight-frame,0.1-second animation releases the pending hit crossing frame4.
Real damage lowers treeHP50 to25; later frames do not repeat the hit. A further
30-phase restart control reaches hits at phases4 and24. Reload resets before
state7 starts, not on impact. Same-graphic restart does not reset animation:
phase20 consumes frame4 crossing while entering the new attack state, so that
pending hit releases at the phase24 cycle wrap. A reset-per-shot delay would be
incorrect even if its first hit matched. Source controls are retained locally as
`tree-attack-release-v2-oracle-2026-11-16.json` and
`tree-attack-restart-v2-oracle-2026-11-16.json`. These execute original attack
code with explicit lookup/visibility/notification boundaries; target owner
lifecycle and full parent action110 transition are not yet established by them.

The HP-independence change passes the focused ASan/UBSan checks, broad
cost/bonus/research/healing/AI suite and combat/gather/drop-off regressions.
The rebuilt desktop passes its menu and60-frame dummy-driver smoke test.
Logs: `resource-health-{before,local,bonus,combat,desktop}.log` in the external
build directory; `before` retains the intentional failing regression.

Native attack damage now follows the verified target-runtime dispatch boundary:
types10,15,20,25,30,40 inherit base calculator5518f0, which sums signed packet
amounts without armour matching or minimum-one damage. Types50,60,70,80 retain
the combat calculator path. Constructor vtable writes and +EC entries are
recorded with original bytes/hash in
`object-damage-vtable-dispatch-findings-2026-11-16.json`; type90 is not included.
Native checks use shipped Gaia prototypes of the available base runtime classes
and positive, zero and negative class999 attack packets. The old calculator
failed this regression by imposing minimum-one damage. The existing combat
regressions still cover armour matching and technology modifiers; this change
does not newly reproduce terrain/elevation multipliers or health mutation.

The bounded felling trace now executes actual target owner admission, completed
attack destruction/child clearing, parent action110, movement construction and
completion, and initial gathering. Parent progression is12→4→6→7; first transfer
is0.039000000804662704 with tree remaining99.96099853515625. No child-result or
child-clear bypass remains in v5. It still starts from an authored attackstate7,
concatenates phases rather than running the world loop, uses coincident movement
positions, and models movement/gather graphic changes and world side effects.
This closes the action transition, not full elapsed-world timing or native
felling parity. Exact branches, sprite arithmetic, failed probes and source
hashes are in `tree-felling-release-transition-findings-2026-11-16.json`, with
`tree-parent-to-gather-v5-oracle-2026-11-16.json` and the restart-v3 oracle.

Exhausting a base resource with HP>=1 now preserves the object and its inspection
selection. Original full-gather and later owner-update controls retain state2
for this case; reaching amount0 is not a kill request. The shared resource
mutation vtable inheritance is recorded in
`object-resource-mutation-inheritance-findings-2026-11-16.json`. The native
fixture exhausts a two-unit Gaia102 deposit with50HP, then runs four further
updates and checks identity/HP/selection. It failed before the change. The guard
uses HP>=1 because the original considers fractional HP below1 dead. Workers
already reject exhausted resources when selecting their next target. The
zero-HP path, farms and full owner-list death lifecycle remain unported; their
existing removal behavior is not presented as equivalent.

Base damage dispatch passes the focused and broad gameplay ASan/UBSan suites
(`base-damage-local.log`, `base-damage-bonus.log`). The living-exhaustion change
passes its reproduced regression and focused checks, plus combat/gathering,
drop-off, repair, garrison and attack-ground checks
(`living-depletion-local.log`, `living-depletion-combat.log`).

Next native integration boundary: original stationary workers decrement reload,
advance lifecycle/sprites, then update the action controller. Native gathering
currently runs in the production phase before `updatePlayerObjects`, while
combat owns a separate impact-based cooldown and resets animation per shot.
The felling transition must share persistent action/sprite state and this order;
changing only the fixed delay would contradict the new restart controls.
Awake/sleeping registration likewise needs authoritative action-target reference
slots and live swap-last traversal, not reconstruction from `active` flags.
The final desktop rebuild passes menu/preferences and60 dummy-driver frames
with effects/music decoding (`living-depletion-desktop.log`); no new live
Windows visual/audio comparison was performed in this pass.

### Native stationary felling and base-tree removal (2026-11-16)

Gathering now runs per worker after sprite advancement inside the owner's object
update, rather than the earlier production pass. A shared stationary-melee
controller retains frame/remainder, reload, pending-hit and action6/7 state.
For ordinary action110 tree work with an animated flags3 graphic, zero animation
speed/hold and no projectile, native felling uses that controller and the job
prototype's attack packet. It preserves animation phase across reloads and
shows the actual attack graphic/frame. It starts at the explicitly verified
state7 boundary after native in-range approach; original initial-command setup,
movement and turning are not claimed equivalent. Unsupported sprite/attack
modes retain the existing preparation path, as does animal hunting.

The helper has150 original executable PC64 phase goldens at dt.05/.1/.16/.25/1,
checking frame, previous frame, remainder/reload bits, pending/complete flags,
action state and cumulative hits. Its supported numeric bounds are explicit;
invalid inputs leave state unchanged. Evidence:
`tree-work-attack-dt-matrix-pc64-oracle-2026-11-16.json`. Prior default-Unicorn
precision was not silently treated as original PC64; the matrix explicitly
sets x87 control037f, consistent with the gathering controls.

Lethal preparation damage schedules the fall for the target owner's next update.
The worker then traverses the in-range preparation4→6→7 before transferring
resources. For non-contained, non-undead, non-decaying base trees (types10/15),
positive resources keep state3; exhaustion waits for the next owner update to
enter7. State7 ends actionability/selection but retains identity, then8 remains
registered, then final deregistration removes the ID mapping while backing
storage remains a tombstone. Death sound is emitted once at admission, not again
on resource exhaustion. Dead-unit415 still uses the native remains renderer;
this is not the original factory, full awake/sleeping-list traversal, arbitrary
resource decay or complete death/render parity.

The blanket `felled` obstruction exclusion is removed. Original tree349/411
controls retain blocking for overlapping positive-height placement in states3–6
and reject it at7/8;28 controls include disjoint cases. Registration itself is
retained until final removal. Evidence:
`tree-death-collision-findings-2026-11-16.json` and
`tree-death-collision-predicate-controls-oracle-2026-11-16.json`. These prove the
placement predicate, not exact original path-cache lifecycle.

Native regressions cover the two animation-driven hits, pause, delayed owner
admission, preparation before gathering, selection through exhaustion,7→8→final
ID deregistration, and cancel/reassign behavior. Command clearing also resets
the preparation frame so it cannot leak into a subsequent walking/idle graphic.
The focused and broad ASan/UBSan suites and combat checks pass. The older
`test-fixes` suite passes felling and resource continuation but reports five
failures: instruction-speaker-color, resource-select, upgrades,
upgraded-drop-site and tech-level-command-center. An isolated build of previous
commit5c69d99 reproduces exactly those five failures; they remain outstanding,
not new failures from this change. Logs: `felling-death-{local,bonus,combat,fixes}.log`
and `felling-baseline-fixes.log`. Desktop menu/preferences and60 dummy-driver
render/audio frames also pass; this does not constitute a live Windows or
complete-match comparison.

### Persistent owner traversal and original base dead-unit creation (2026-11-17)

Owner updates now traverse persistent lists of backing-storage indices, registered
by `addObject` and cleared on session reset. Ownership changes remove the old
entry and append to the new owner's list. Finalization swap-removes the entry,
repairs the moved object's slot and revisits that position; ordinary callbacks
advance even if they migrated themselves. The shared live-count list passes all
eight original mutation traces plus4096 callback appends/reallocations and zero
payload checks. Native tests also cover transfer, same-owner no-op and reset.
Objects are not erased from backing storage during this pass.

This is the primary traversal bridge: all current registrations still enter
the primary list. Constructor sleep/auxiliary routing remains disabled until
the corresponding target-reference and frozen-building events are ported. This
preserves legacy ticking rather than inferring membership from `active` or idle
state. Full awake/sleeping membership and auxiliary/world-manager routing remain
explicit gaps.

The supported Gaia base dead-master family now creates a separate native world
object instead of a `Remains` sprite. The factory uses the resolved dead
prototype, original mode0-storage overwrite order, parent position and a new
identity; it does not copy the parent's facing or remaining carbon. Creation is
staged only until the executing callback returns, then appended before traversal
advances, so reallocation cannot invalidate that callback and the child receives
its first update in the same owner pass.

Real dead master415 initializes HP0, resource12=180, decay1 and standing graphic5171.
It consumes one constructor RNG draw, then its first admitted update enters3,
retains the standing graphic and consumes another. At dt1, actual controls retain
amount0/state3 at update181, enter7 at182,8 at183 and remove at184. Native tests
exercise the same resource-based lifetime and deferred removal, including the
creation-pass admission and final swap-last visit. Tree death admission itself
also consumes a separate original facet draw, even for a single-angle graphic.
Native creation is guarded to the verified static, single-facet, non-undead,
zero-HP, resource12 family without owner-storage effects; other dead masters
retain the existing adapter. Original placement adjustment, world/count registry
side effects, arbitrary facing/sprite cases and non-Gaia master lookup remain
outside this proof.

Evidence: `tree-dead415-creation-lifecycle-findings-2026-11-16.json`,
`tree-dead415-factory-v4-oracle-2026-11-16.json`,
`tree-dead415-same-owner-pass-matrix-oracle-2026-11-16.json` and
`tree349-death-admission-rng-v1-oracle-2026-11-16.json`. The six seed/lookup controls
execute original constructors, owner lists and lifecycle/destruction, with the
explicit allocator, placement and external world-registry boundaries retained
in the findings ledger. They are not a complete live Windows match comparison.

Validation: focused ASan/UBSan checks pass for live lists, owner transfer/reset,
separate child identity/position, creation-pass admission, resource lifetime,
last-mode0 storage initialization, deferred finalization, felling and command
cancellation. Broad bonus/research/healing/AI and combat/gather/garrison suites
pass. The compatibility suite reproduces the same five baseline failures listed
above, with no new failures. The rebuilt desktop passes menu/preferences and60
dummy-driver render/audio frames. Logs: `owner-list-local.log`,
`dead-factory-{local,final-local,bonus,combat,fixes,desktop}.log`. Review also
caught and fixed an early-return regression that would have left highlighted
felled resources flashing indefinitely; their presentation timer remains ahead
of lifecycle dispatch.

### Resource task-reference boundary (2026-11-17)

Combined original controls now execute the parent110 constructor, state12
attack-child construction, child clearing and parent destruction. Parent primary,
parent secondary and child primary target slots each hold independent references;
assigning an unchanged pointer to one slot is a no-op. The healthy cancellation
control returns to zero references and requests deferred sleep.

The lethal-cancel control is especially important: actual5517f0 leaves HP0/state2;
clearing the child leaves one reference, destroying the parent leaves zero and
sets sleep59/pending5b while the object is still in the awake list. The next
actual Gaia update migrates it to sleep before considering death, leaving
state2/HP0. Native `fellingPending` must not override this migration when reference
events are integrated. Evidence: `tree-action-references-v2-oracle-2026-11-17.json`
and `tree-action-references-lethal-v2-oracle-2026-11-17.json`.

Native integration audit: `gatherTargetId` is the parent work target and persists
through drop-off; cached `pathGoalId` can survive arrival and is not proof of a
live child action. `issueGarrisonCommand` calls `issueMove` on a copied `Object`
for feasibility before adopting the accepted route, so inserting reference
side effects into every `issueMove` call would mutate the world during a trial.
Likewise, `gathererUnit`/`nextResourceLike` use target-bearing probe copies.
`resourcePreparationState`12/4/6/7 supplies explicit attack/movement completion
boundaries, while accepted cancellation, reassignment and garrison adoption must
release the corresponding live action references. These hooks, not a per-frame
count of cached target IDs, are the next prerequisite for enabling sleep lists.

### Routed owner lists and explicit gather references (2026-11-17)

The primary-only bridge above is superseded by persistent primary, sleeping and
auxiliary lists. Base10/15 constructors with positive HP start sleeping;
animated ancestry remains awake, with type25 routed to auxiliary. Pending sleep
migrates before local state/death processing, retaining the original false-return
swap-tail skip. Acquire cancels pending sleep or removes an already sleeping
object and appends it awake. Ownership transfer preserves routing and repairs
slots. The world tail visits all auxiliary owner lists under its saved RNG
interval; sleeping lists do not tick. Frozen-building manager callbacks and the
separate original manager90 pass remain unported.

Gather controllers now explicitly own primary, secondary and child target IDs.
Their setters resolve targets through world IDs, release/acquire per slot, and
leave same-slot reassignment unchanged. The counter saturates at250. Base
release requests sleep only at zero references in state2/HP>=0 or state6;
animated and combat release do not inherit this sleep behavior. Accepted order
replacement, Stop, garrison and death release live gather slots. Probe copies,
route planning, saved return-to-work IDs and cached navigation targets own no
references. Drop-off keeps the primary target and validates cargo acceptance
before changing the worker's action.

The original lethal-cancellation control is represented explicitly: HP0 with
pending felling can sleep after cancellation before Gaia admits death. A later
acquire wakes it and allows death admission. This deliberately does not force
felling ahead of pending migration. Dead but registered targets can still receive
release; lookup of an unregistered target skips it.

Evidence: `tree-action-reference-lifecycle-findings-2026-11-17.json`,
`object-sleep-lifecycle-findings-2026-11-16.json` and
`sleep-routing-followup-findings-2026-11-17.json` in the local reference ledger.
Parent/attack-child cancellation and list controls execute original code;
drop-off structure and auxiliary world order are static evidence. Complete
movement/deposit timing, arbitrary action families, combat release notification
callbacks, frozen buildings and whole-match equivalence remain unverified.

Focused ASan/UBSan checks pass for the original per-slot count sequence,
same-slot no-op, two-worker sharing, pending-sleep cancellation, pause,
HP0 cancellation before death, state3 release, saturation/underflow, owner
transfer and reset. Native integration checks also pass for rejected/accepted
drop-off, trigger move/kill/remove cleanup and exactly-once auxiliary ticking.
The auxiliary fixture deliberately changes an animated prototype to type25
before session initialization; it validates routing, not an original type25
factory or graphics comparison. Existing felling/dead-child, command queue,
animation and local-clock checks pass. Log: `sleep-reference-final-local.log`.

The post-felling transition also retains the original movement-child reference:
state12 destroys its attack child, entry4 creates a movement child targeting the
same tree even when already in range, and the following4→6 completion destroys
that child before entering6. The ordinary6→7 transition retains only the parent
reference and performs no gathering on entry. Evidence:
`tree-postattack-child-findings-2026-11-17.json`, original constructors/setters
56a99d/4082c0/40ad40 and controller406b60/406bb7. Retained v5 execution confirms
the state sequence; the precise reference lifetime is established statically.
Out-of-range child recreation and arbitrary movement completion remain outside
this bounded comparison.

Validation of the routing integration: broad bonus/research/healing/AI and
combat/gather/garrison checks pass (`sleep-reference-{bonus,combat}.log`).
Compatibility checks retain exactly the same five baseline failures already
listed above (`sleep-reference-fixes.log`); no new failures. The desktop build
passes menu/preferences and60 dummy-driver render/audio frames
(`sleep-reference-desktop.log`). After the post-felling child correction,
focused ASan/UBSan checks additionally assert parent+movement references in4,
child release before6, and parent-only/no-transfer entry7
(`postattack-reference-local.log`). No fresh live Windows match was run.

### Frozen buildings and support-action references (2026-11-17)

Original repair106 constructor56fb10, heal105 constructor569a00 and build101
constructor565bd0 each call primary target setter40ad40. Native accepted repair,
healing and builder assignments now acquire through the shared reference setter;
rejection leaves existing ownership unchanged. Completion, replacement, Stop,
worker death and trigger cleanup release these slots. Builder ownership begins
only after successful routing. Existing heal/repair/construction IDs represent
these owned primary slots; copying an Object still has no reference side effects.
Child actions and original auxiliary builder/healer counters1ac/1ad are not
included in this primary-slot port. Evidence:
`repair-heal-build-primary-findings-2026-11-17.json` and matching static assembly.

Eight bounded original runtime controls establish explicit freeze559d90,
repeated-toggle no-op, deferred migration through555130, acquire5586e0 from
pending/already sleeping states, explicit thaw, and unchanged/changed manager
masks. Native frozen state is separate from sleeping membership. Frozen callbacks
commit pending migration and skip ordinary work, including native construction
and production phases. Target acquisition clears frozen state; building damage
thaws before damage handling, even for nonlethal hits. Death/removal also thaws.
Owner transfer preserves the frozen selector and sleeping membership.

The natural completion callback is enabled for owned light walls (master72):
original state0→2 at554710 checks ownerID!=0 and game mode!=7. Owner+a0 is the
player index; the Scenario Editor constructor529590 sets mode7 at529711 through
virtual+c/424aa0. Native sessions are gameplay, so successful owned72 completion
calls the shared freeze setter. No idle test or refs==0 condition is added; the
original toggle has neither. Initial-setup freeze has additional option getters
that remain unmapped, so this does not claim identical initial wall membership.

The original manager94 is spatial-mask bookkeeping, not a scheduler that freezes
idle buildings. Native global visibility still visits frozen buildings; it does
not reproduce manager614840 notifications or its saved-mask cache. That
substitution remains an explicit parity gap. Evidence:
`building-freeze-controls-v1-oracle-2026-11-17.json`,
`building-freeze-findings-2026-11-17.json` and
`building-freeze-gate-mapping-findings-2026-11-17.json`. Runtime fixtures author
object/master/owner storage and model external boundaries; no complete live
Windows match or building factory is implied.

Focused ASan/UBSan checks pass for freeze/repeat/migration, pending and migrated
repair-acquire thaw, nonlethal damage thaw, owner transfer, natural light-wall
completion and frozen production pause/resume. Support-action tests cover
primary acquisition, rejected/repeated orders, Stop, worker death, healing/build
completion and destroyed-foundation cancellation. Invalid construction targets
are checked before building iteration so inactive foundations cannot strand their
builders' references. Existing gather/list/clock/command checks pass. Log:
`frozen-support-final-local.log`.

### Garrison action primary ownership (2026-11-17)

Original action3 constructor402f70 acquires via40ad40 at402fdb, and
403010→40a8e0 releases the primary. Native accepted garrison now acquires after
route validation and saved-work capture. Common cancellation, invalid/full
containers and successful boarding release it; containment and saved work do
not own action references. The test helper now calls the production order
handler rather than assigning IDs and bypassing validation. Evidence:
`garrison-primary-findings-2026-11-17.json` and its static assembly.

This is primary ownership only: original movement children may target an object
or coordinates, building-annex normalization is not newly ported, and successful
boarding requests original action state1 before eventual controller destruction.
Native boarding completion is the release adapter; exact destruction timing is
not claimed. No uniform extra movement reference is inferred.

Focused ASan/UBSan checks pass for accepted/rejected garrison ownership, thawing
its container, Stop, boarding completion and container destruction, alongside
all frozen-building/support-action/gather/list regressions. Log:
`garrison-reference-local.log`.

Broader validation: support-action/frozen integration passes the bonus, research,
healing and AI checks (`frozen-support-bonus.log`). The combined garrison build
passes combat/gather/build/repair/garrison and desktop menu/preferences plus60
headless render/audio frames (`frozen-garrison-{combat,desktop}.log`). Its
compatibility suite reports exactly the same five baseline failures, with no new
failures (`frozen-garrison-fixes.log`). These runs do not establish live Windows
match parity or prove the remaining attack/child-reference/visibility callbacks.

### Attack ownership and frozen target visibility (2026-11-17)

Object-target attack9 constructor401150 acquires primary via40ad40 at4011ce;
coordinate attack4012e0 does not. Native accepted/manual/automatic attack now
owns its target through the shared setter. All existing resets, common command
cancellation, replacement, garrison and death release it. Remembered positions,
volley caches and route copies are not inferred to own attack references.

Visible object pursuit has an explicit child slot. Original state4 constructs
4082c0 and acquires a separate target; coordinate states5/11 do not. Native
successful visible pursuit owns that child, releasing before in-range attack or
cancellation. Ground-point, remembered-position and backing-off movement remain
reference-neutral. Original406b60 destroys completed children before reporting
completion; state transitions clear previous children. Native range tolerances,
repath/initialization ticks and exact controller status timing remain adapters,
not a claim that the entire original attack state machine is ported. Evidence:
`attack-primary-findings-2026-11-17.json` and
`attack-movement-child-findings-2026-11-17.json`.

Seven original614840 controls establish per-viewer/class target-index insertion,
removal and swap-slot repair. This is not a remembered-graphics callback. The
native direct search avoids duplicating that index; shared combat target sight
now samples the original four frozen-building cells when radiusX>=1, retaining
center-only sampling below1. Evidence: `visibility-index-findings-2026-11-17.json`
and `visibility-index-controls-v1-oracle-2026-11-17.json`. Normal building stencils,
annex geometry and renderer visibility are separate from this bounded correction.

Focused sanitizer checks pass for attack primary ownership, rejected/repeated
orders, automatic acquisition, destruction, pursuit child acquisition/arrival/
cancellation, and attack-to-garrison replacement. Frozen visibility tests check
all four contributing cells, the small-radius discriminator and an adjacent
noncontributing cell. The fixtures use empty scenarios to isolate reference
counts from other autonomous attackers. Log: `attack-visibility-local.log`.

### Shared building visibility stencils (2026-11-17)

The normal-building gap above is now addressed through the shared4912f0
algorithm, not a square-building special case. Normalize bounds, emit corners,
then alternating edge samples at stride2, excluding duplicates and the center.
Do not fill the rectangle interior. Wholly outside and single-cell rectangles
return no extra offsets; partially outside rectangles retain their samples.
198 original controls compare exact ordered offsets, including widths/heights
1..8, multiple center positions, reversed/border cases and translation.

Native target visibility combines the center with this stencil for ordinary
buildings. Original557040 bounds use truncation of position−radius and
position+radius−float32(0.01). Frozen buildings keep their distinct four-cell or
center-only rule. Tests verify visibility across thaw, fractional centers, the
small-radius difference, and rejection of unsampled side/interior cells.
Malformed/nonfinite or beyond-map-size radii are rejected by the native sampling
adapter. The original stencil cache and its byte-packed alias behavior are not
reproduced; native searches use the offsets directly. Annex-parent and non-building
animated stencils, target-index tie order and renderer visibility remain gaps.

Evidence: `building-sight-stencil-controls-v1-oracle-2026-11-17.json`,
`building-stencil-general-findings-2026-11-17.json` and
`building-stencil-matrix-v1-oracle-2026-11-17.json`. Bounds/stencil instructions
execute original code; map/object allocation and spatial registration boundaries
remain explicitly modeled. No full live Windows match comparison is implied.

Focused ASan/UBSan checks pass for all198 stencil controls and native
freeze/thaw/geometry cases. Attack tests additionally cover same-target automatic
restart and approach retry: both explicitly release the discarded movement child
before the replacement is created. This fixes stale child ownership after a
route reset without changing same-slot primary reassignment semantics. Log:
`attack-stencil-final-local.log`.

Broader validation of the combined attack/stencil build passes bonus, research,
healing, AI, combat, gathering and garrison checks. Desktop menu/preferences and
60 dummy-driver render/audio frames pass. Compatibility retains exactly the
same five baseline failures with no new failures. Logs:
`attack-stencil-{bonus,combat,desktop,fixes}.log`. The app was rebuilt locally;
no live Windows match was run in this pass.

### Annex sampling and pursuit completion (2026-11-17)

Normal building annexes now sample their immediate parent's position and stencil,
while retaining their own target identity. Frozen annexes use their own geometry;
parent sampling is one hop and does not acquire a task reference. Seven original
sampling controls support this change. Fresh non-building constructors leave the
stencil index zero, so their existing center-only sampling is supported. Loaded
non-building objects can restore nonzero indexes and remain outside this coverage.
Evidence: `annex-nonbuilding-sight-findings-2026-11-17.json` and
`annex-sight-sampling-controls-v1-oracle-2026-11-17.json`.

Original attack state6 can enter state7 immediately when readiness succeeds;
state7 entry initializes the attack but cannot deliver its hit in that update.
Native pursuit completion now preserves that boundary without adding an extra
mandatory readiness tick. A zero-frame-delay, zero-reload fixture verifies no
arrival-update shot and a shot on the next update. Exact movement-controller
statuses, facing/readiness and reload integration remain adapters. Twelve original
controller controls establish that only status1 removes the head; status5 alone
does not. Evidence: `child-controller-status-controls-oracle-2026-11-17.json` and
`attack-arrival-ready-findings-2026-11-17.json`.

Six original visible-query controls verify insertion order, swap-last loss,
append-on-reappearance, requested-class order and repeated requested classes.
These use authored buckets and a zero-distance table to isolate enumeration;
they do not validate range lookup or final target selection. Different original
consumers rank damage, HP or other scores, so native nearest-target tie-breaking
has not been replaced by a universal bucket rule. Evidence:
`visible-query-order-controls-oracle-2026-11-17.json` and
`visible-query-consumer-ranking-findings-2026-11-17.json`.

Focused ASan/UBSan checks pass, including attack arrival/release and annex
parent/frozen/one-hop cases (`annex-arrival-final-local.log`). Original executable
controls and static analysis were used; no new live Windows match is claimed.

Broader validation passes bonus/research/healing/AI and combat/gathering/garrison
checks. The rebuilt desktop passes menu/preferences and60 dummy-driver
render/audio frames. Compatibility reports the same five baseline failures:
instruction speaker color, resource selection, upgrade menu/HP, upgraded drop
site and Command Center tech-level sounds. Logs:
`annex-arrival-{bonus,combat,desktop,fixes}.log`.

Further selector tracing rules out another false generalization:5b4e80 belongs
to classes50/51 and scores HP/distance with first-equal retention; it is not the
generic troop acquisition rule. Constructor5b6af0/vtable666594 is the next generic
controller entry point. Evidence:
`visible-specialized-selector-findings-2026-11-17.json`. Native bucket ordering
and complete child-controller timing remain open; these tests do not establish
full simulation or live-match parity.

The generic path is now mapped statically:5b7440→420930→41a150 selects a
candidate, then41c880 issues actor virtual1e8 and records attack task258.
Constructor5b6af0 supplies44 requested classes. Selection recategorizes the query,
includes the existing target and recent history, caps candidate records at128,
calculates metrics in41b050, normalizes scores in41b300, sorts preference tiers
in41b450 and applies reachability/exclusion handling. Strict score comparisons
retain equal candidates within those tiers; they do not prove a universal final
tie policy. The nearby nearest helper5b70d0 only sets an auxiliary target.

Evidence: `visible-generic-troop-selector-findings-2026-11-17.json`, with original
PE and assembly hashes. Exact score weights, history-category meanings and the
full retaliation path still need decoding and runtime controls. Native nearest
acquisition remains an approximation; replacing just its equal-distance rule
would not reproduce this original shared candidate pipeline.

### Resource approach completion and troop score controls (2026-11-17)

A worker approaching an already-felled tree previously released its movement
child and gathered in the arrival update. Supported action110 now uses the same
movement-completion branch as post-felling state4: enter6 and return, enter7 on
the next update and return, then gather. The completed approach is captured
before releasing its reference; initial in-range commands without a child keep
their separate native entry behavior. This changes a shared transition, not a
per-resource delay. Regression checks cover child reference release, unchanged
resource/carry on both transition updates, pause, later gathering and no-child
entry. Focused ASan/UBSan checks pass (`troop-child-final-local.log`). Evidence:
`gather-arrival-child-timing-audit-2026-11-17.json` and its retained original v5
trace. Physical path-arrival and initial action setup remain native adapters.

Eleven executable original controls now isolate41b300 scoring and41b450 sorting:
five scoring fixtures verify weights10/75, existing-target bonus15, history
weight10, separate flag1 statistics and the near-zero-spread branch. Six sorting
fixtures verify tier ordering, equal-score retention and the unusual last-loop
bound: with two flag0 and two flag1 candidates and prefer=false, only the two
flag0 output slots are written. The unwritten outputs must not be treated as
newly selected candidates. Evidence and reproducible harness:
`visible-score-stage-controls-oracle-2026-11-17.json` and
`visible-score-stage-controls-2026-11-17.py`. Owner/range getters and candidate
records are authored boundaries; these controls do not execute full acquisition.

Original41b050→41b300 producer controls now verify the inputs to those stages:
HP101/damage3/reload7 produces float32 bits1083828127 after a stored-float first
quotient, current-target bonus15 is retained, and positive-speed extrema are
separate. Supplied categories7/3 update histograms, but zero-initialized record
categories stay0; history[0] therefore contributes uniformly in this controlled
producer path. Do not invent per-target category weights. Evidence:
`visible-score-producer-controls-oracle-2026-11-17.json` and matching Python
harness. Damage/reload/speed callbacks are authored; insertion and scoring execute
original instructions. Both score harnesses retain their own source hashes.

Static getter tracing identifies flag1 as effective speed>0, not currently
moving. Speed includes the current graphic multiplier and runtime suppression;
damage estimation includes original eligibility and damage callbacks. The metric
is HP/damage/reload, not conventional time-to-kill. Evidence:
`visible-selector-metric-getters-findings-2026-11-17.json`. Native nearest-target
selection has not been replaced by a partial scoring adapter: query ordering,
filtering, current-target retention and reachability still need faithful inputs
and full-pipeline controls before these isolated stage results establish parity.

Seven original parent/controller drop-off controls confirm that status1 may
retire movement and deposit in the same parent update, clear carry/secondary and
request state4. No extra pre-deposit facing delay should be added. Distance and
deposit callbacks are modeled. State4 itself dispatches using target state,
class, owner and zone checks; it is not universally a movement return. Evidence:
`dropoff-parent-timing-controls-v1-oracle-2026-11-17.json` and
`dropoff-return-dispatch-findings-2026-11-17.json`. Native return-child creation
and original/native distance equivalence remain unresolved.

Final validation: focused ASan/UBSan, bonus/research/healing/AI, combat/gathering/
garrison and rebuilt desktop menu/preferences/60-frame smoke checks pass.
Compatibility retains exactly the same five recorded baseline failures; no new
failures. Logs: `troop-child-{final-local,bonus,combat,desktop,fixes}.log`.
No fresh live Windows session was used; the comparisons executed retained
original PE routines with the explicit fixture boundaries above.

### Initial troop acquisition and return dispatch (2026-11-17)

Original41a150 controls now exercise producer, scoring, sorting and final choice
with modeled query/getter/eligibility/path boundaries. Cases verify class/category
ordering, rejected candidates, current-target retention,128 admitted candidates,
and the top-three reachability limit with timed exclusions. Evidence:
`visible-full-selector-controls-oracle-2026-11-17.json` and matching harness.

Native initial acquisition for generic mobile-first controller classes44,47,48,
49,52,53,55,56,57 now uses shared `genie_target_selection.h` rather than nearest
candidate alone: HP/damage/reload metric, separately normalized mobile scores,
original10/75 weights, stable preference tiers,128 cap and top-three attempts.
The first phase prefers mobile candidates; fallback permits static targets.
Failures exclude mobile/static targets for5/10 simulation seconds respectively.
Explicit attack commands and already-owned target handling are unchanged.
Class43 retains its previous adapter because the original non-mobile-first sort
can expose unwritten persistent index slots. Other controller families retain
separate behavior.

This is not full selection parity. Candidate eligibility, query partition and
within-class order, effective-speed suppression, damage estimates, distance and
both path-attempt callbacks remain native adapters. The shared original class
request order is applied before the cap. Existing-target reselection/history and
persistent visible buckets still need integration. Tests compare stage outputs
to original controls and verify actual native mobile-over-nearer-static choice
and stable equal-score acquisition inside one native query cell.

Thirteen original state4 dispatcher controls establish target state/class/owner
and zone predicates. Native deposit now immediately acquires a return movement
child for valid uncontained action110 resources in admitted death state3. Shared
movement completion handles4→6→7 independently of the felling graphic. AI owners
with active class17/59 objects keep the previous fallback until F4 zone dispatch
is ported; humans bypass the original zone gate. Live-target attack dispatch and
owned-class1 movement remain outside this change. Evidence:
`return-child-dispatch-findings-2026-11-17.json` and
`return-child-dispatch-controls-v1-oracle-2026-11-17.json`.

Focused ASan/UBSan checks pass (`selection-return-local.log`), including immediate
post-deposit reference transfer, return completion without premature gathering,
manual drop-off without a primary, and the new scoring/acquisition checks.

The scorer's distance adapter is now replaced by551b80/551ba0 footprint-edge
Euclidean distance, with the original stored-float X stages. Nine original
float-bit controls cover asymmetric radii, overlap, touching, reversed deltas
and ignored height/annex metadata. Evidence:
`target-distance-controls-oracle-2026-11-17.json`. Extreme x87 intermediate
precision remains outside these finite-coordinate controls.

An integration regression also caught an incorrect assumption about native
pathfinding: a successful `findPath` call may return a partial route. Acquisition
now checks that its endpoint reaches firing range before accepting a candidate.
The water-barrier fixture verifies fallback to an in-range static target after
an unreachable mobile candidate. Focused checks including the new distance
controls and fallback regression pass (`selection-return-final-local.log`).

A broader numerical differential compares original41b300 with FPCW0x037f
(PC64) against the native helper compiled with clang++-O2:1,500 randomized
finite float32 candidate sets produce10,898 score values with zero bit
mismatches. Mixed mobile flags, existing bonuses and histories are included.
Evidence: `visible-score-decimal-differential-oracle-2026-11-17.json`, retaining
seed and source/helper/binary hashes. NaN, infinity, overflow, subnormal inputs
and whole-selector equivalence are outside that check.

Final focused ASan/UBSan, bonus/research/healing/AI, combat/gathering/garrison
and desktop menu/preferences/60-frame render/audio smoke checks pass.
Compatibility retains the same five baseline failures, with no new failures.
Logs: `selection-return-final-{local,bonus,combat,desktop,fixes}.log`.
The local app is rebuilt. No live Windows session was used in this pass;
original executable routines were exercised within the documented boundaries.

### Persistent visible-target ordering (2026-11-17)

Native scored acquisition now consumes persistent per-viewer/class membership.
The shared `GenieVisibleTargets` implements original614840 append, swap-last
removal, moved-slot repair and append-on-reappearance. IDs replace relocatable
record pointers; repeated masks do not reorder. Class changes remove the old
membership before reinsertion. Both game initialization paths clear the index.
This index is used by target ranking, not an unused parallel cache.

Target sight samples are shared between direct visibility checks and cached
mask sampling, preserving ordinary/frozen/annex geometry. A native refresh
computes viewer membership, including shared sight. Tests cover original ordering
controls, independent viewers, growth, class changes, reset, death removal and
an actual equal-score selection changed by loss/reappearance. Focused ASan/UBSan
checks pass (`visibility-reselection-local.log`), including previous stencil and
annex tests. Evidence remains `visibility-index-controls-v1-oracle-2026-11-17.json`
and `visible-query-order-controls-oracle-2026-11-17.json`.

Limits: callback timing still follows native global visibility refresh; the
original owner/object callback sequence is not reproduced. Query diplomacy
partitions, byte-coordinate/radius filtering and per-partition caps remain native
adapters. The cache tracks IDs/order, not original byte-packed records. These
changes establish the membership algorithm and its effect on native ranking,
not complete world-update or query equivalence.

### Registered-dead target reselection and dispatch boundaries (2026-11-17)

Original419396 handles an existing registered dead non-building target before
lost-sight handling, with a class31-target/class36-actor exception. Native attack
updates now release that target and attempt replacement immediately, preserving
the separate missing-ID and building-death stop paths. This applies to accepted
explicit attack orders too: the original branch does not test automatic-order
provenance. Tests cover reference release, same-update replacement, death outside
sight and the building discriminator. Existing native stance/eligibility and
simulation scheduling remain adapters; exact original actor-AI admission timing
is not claimed. Focused ASan/UBSan checks pass
(`visibility-reselection-final-local.log`).

Six additional original41a150 controls establish retention modes: retain a
reachable current target, switch when unreachable, force rescoring, keep first
equal scores and optionally omit retention reachability checks. Original419250
periodic acquisition requires an idle task; active attacks do not rescore every
frame. The event subset above is integrated, while other message-triggered
reselection and original per-player AI gates remain open. Evidence:
`visible-reselection-cadence-findings-2026-11-17.json` and its retained controls.

Remaining return branches now have31 bounded controls:10 owned-livestock state6,
7 state10 progress polls and14 transport-wait cases. Owned live class1 resources
can be driven toward an owned destination before slaughter. The guard reads
actual child-action primary/destination fields, and state10 polls progress every
second rather than waiting a fixed duration. Transport F4 waits for an externally
attached action3 child; it does not choose transport itself. Native live-resource
and AI-zone fallbacks remain unchanged until action-head identity, targeted move
installation, nearby-herd propagation and external transport planning are mapped.
Evidence: `return-live-owned-and-transport-findings-2026-11-17.json` and its
listed oracles. Authored callbacks/recording setters delimit those controls;
no full herding or transport trip is claimed.

Ten original post-selection retaliation controls add a necessary retention veto:
a human-mode generic troop retains its existing ordinary-class target after a
hit even outside weapon range. Current classes18,6,10,9 are exceptions. Source
classes49/52 and current classes49/52 are controlled explicitly. Native human
troop pursuit now applies that veto to a live visible current target; the prior
range-only retention test remains the fallback for other families/owners and
class exceptions. Tests verify preserved target ownership/reference counts and
the class6 discriminator. Explicit-order, stance, visibility and other positive
switch gates retain their native policies. This is not a full port of message
1f4/20f allocation, group policy, selection and reachability.

Evidence: `retaliation-selection-findings-2026-11-17.json` and its10 original
branch controls. Focused ASan/UBSan checks pass (`visibility-retaliation-local.log`).
Generic controller classification is shared with initial acquisition; class43
still retains its previously documented sorting adapter.

Final validation of the combined index, dead-target event and retaliation veto:
focused ASan/UBSan, bonus/research/healing/AI, combat/gathering/garrison and rebuilt
desktop menu/preferences/60-frame render/audio smoke checks pass. Compatibility
retains the same five baseline failures with no new failures. Logs:
`visibility-retaliation-{local,bonus,combat,desktop,fixes}.log`. Research comparisons
used retained original executable routines with modeled boundaries; no fresh
live Windows match was run. Exact callback timing, full message-driven selection,
livestock action-head semantics and external transport planning remain open.

### Original visible-query filtering (2026-11-17)

The scored troop acquisition path now uses original614a00 filtering before
candidate eligibility and the128-candidate limit. Visible records retain packed
unsigned coordinates, owner and footprint radius. Requested classes traverse
persistent buckets, with five independent256-record caps and original diplomacy
partitions (Gaia0, self1, ally2, neutral3, other4). Humans scan4..2; AI scans4..0.
Metadata updates preserve bucket slots. The query uses the actual1024-byte table
constructed by614720, including its non-Euclidean near-distance entries,
radius+7 broad bounds and building-radius subtraction/minimum-one rule.

Caller41a150 obtains virtual1d0 from409b70 (effective search radius), and takes
min(15,max(trunc(searchRadius),trunc(LOS)+1)). Coordinates truncate toward zero;
this is separate from sight-cell sampling. Non-annex buildings pack
trunc((collisionX+collisionY)/2+0.5); normal annexes use parent coordinates but
retain their own zero radius. Effective native attribute modifiers supply the
caller inputs. Original fixture provenance is retained in
`visible-query-{filter,radius-caller}-findings-2026-11-17.json` and
`visible-query-distance-controls-oracle-2026-11-17.json`.

This supersedes the query-filter adapter limit above. Visibility callback timing,
positive eligibility, damage and path callbacks remain native adapters. Saved
non-building records with a nonzero stored radius are not reproduced. Class43
still awaits process-persistent sort-slot integration: original unwritten slots
can refer to cleared ID0 records and must not be compacted. Separate original
movement-head controls confirm completed children remain observable until
controller retirement; existing native path fields cannot safely stand in for
that lifecycle. Neither finding is claimed as integrated gameplay behavior.

Additional dispatch evidence:11 original movement-head lifecycle checkpoints
execute409160,4082c0/408220,409800,406bf0 and the getter/cancel/destructor paths.
A zero-distance child can be complete while its target/destination remain
observable; unregistering its target clears the resolved ID without clearing the
stored destination. Retargeting installs a fresh movement head and acquires its
reference before clearing the old head. Explicit native head identity and
retirement events are therefore required before porting owned-livestock state6
and state10. Authored failure state13 and completion-notification boundaries do
not establish natural path-failure timing. Evidence:
`movement-head-lifecycle-findings-2026-11-17.json`.

Sequential original sort/consumer controls prime slots7,6,5, then run a class43
query writing only slot0. The consumer still tries retained slot6, resolving its
cleared candidate record to ID0. Actual reachability callbacks4a1e80/4a1dd0
reject that missing registry entry before pathfinding; fallback still excludes0.
Skipping that slot would incorrectly expose a different candidate. Static and
runtime evidence supports process-persistent output slots, but exhaustive
new-game indirect-reset coverage remains open. Evidence:
`visible-sort-slot-lifecycle-findings-2026-11-17.json` and
`visible-sort-slot-consumer-controls-oracle-2026-11-17.json`.

Validation: all10 retained original614a00 fixtures match every returned ID and
byte distance, including the five independent caps. Focused ASan/UBSan tests add
a native acquisition case7.5 tiles away, admitted by packed coordinates and
LOS+1 but rejected by the former six-tile circular filter. Bonus/research/healing/AI,
combat/gathering/garrison and rebuilt desktop menu/preferences/60-frame dummy
render/audio checks pass. Compatibility reports exactly the same five known
failures (instruction speaker color, resource selection, upgrades menu,
upgraded drop site, tech-level Command Center), with no new failures. Logs:
`target-query-{local,integration,bonus,combat,desktop,fixes}.log`. Original-code
controls use modeled boundaries; no fresh live Windows session was compared.

### Persistent sort slots and class43 acquisition (2026-11-17)

Scored generic acquisition now overlays freshly emitted indices onto a shared
128-slot bank. The consumer visits min(candidateCount,3) positions, preserving
unwritten slots and duplicates. A retained index outside the current candidate
count resolves to a cleared ID0/static record, consumes an attempt and records
the ten-second fallback exclusion. Native ID0 remains reserved, so that padded
record is unreachable; original reach callbacks may resolve ID0 if the original
world actually registers an object there. This is an explicit registry adapter
boundary, not an original universal invalid-ID rule.

Class43 now joins the scored generic path with preferMobile=false. Its phase0
therefore accepts static targets even when mobile candidates exist. Other
supported generic classes retain mobile-first behavior; all update the same
bank. Original41aafa/41ac7b establish both discriminators. The pure ranking helper
still returns only the written prefix; GenieTargetSlots owns its persistent
interpretation. Process lifetime follows the retained global guard/empty
cleanup evidence; a live new-game reset has not yet been verified. Nonported
controller families do not contribute their original slot-history writes.

Focused ASan/UBSan tests pass: initial zero-slot duplicates, sequential8→2
candidate queries with stale slot6, empty-query preservation, and native class43
selection of a farther static wall over a nearer mobile unit. Existing mobile
ranking, visibility-query, dead-target and retaliation tests also pass. Evidence:
`visible-sort-slot-integration-contract-2026-11-17.json` and the previously
retained sort/consumer oracles. Log: `target-slots-local.log`.

### Live Windows movement-head observation (2026-11-17)

QuickDesk input and SSH read-only process inspection were restored. The running
Clone Campaigns executable hash matches the retained reference. In the current
Confederacy match, a point command moves worker7557 from(19.5,30.5) to
(19.385416,32.46875). A1000-sample observer, sleeping20ms between reads, captures
its controller head installing movement vtable654d5c/type1/state4 with primary0
and saved targetID-1. At samples226..227 the same head/action remains attached in
completed state1 with the destination intact; sample228 has an empty head.
The other two sampled workers retain empty heads throughout.

This independently confirms the lifecycle seen in original-routine controls.
Sampling is not synchronized to simulation updates and is not atomic, so it
establishes an observable completed-but-attached state, not a fixed40ms retirement
delay. No native movement-head lifecycle, livestock herding or transport trip
is claimed as implemented by this observation. Evidence and source hashes:
`live-movement-head-findings-2026-11-17.json`, backed by the read-only sampler and
full `live-movement-heads-2026-11-17.json` capture. At the user's request, reference
music and sound were set to Off for these comparisons; no audible check was run.

A sequential differential then ran306 queries through actual41b300/41b450 and
the native ranker plus shared slot bank, with zero mismatches in consumed IDs and
mobile flags. Coverage includes both preference/owner modes,128→2 shrink,
empty→mixed queries, duplicate IDs, class7/43/49, range thresholds and300 seeded
random populations of0..128 candidates. Stale/padded slots remain in place.
The oracle retains all128 original slots and PE/header/executable hashes:
`visible-sort-slots-differential-oracle-2026-11-17.json`. This validates the bounded
selection stage, not live message admission or an original new-game reset.

Combined validation passes focused ASan/UBSan, bonus/research/healing/AI,
combat/gathering/garrison and rebuilt desktop menu/preferences/60-frame dummy
render/audio checks. Compatibility retains exactly the same five documented
baseline failures. Logs: `target-slots-{local,bonus,combat,desktop,fixes}.log`.
Windows was left at the game menu with reference music/sound Off; the Mac's
system audio settings were not changed.

Next-event audit: original hit handling41f63e invokes the selector with an
existing current target, explicit attacker, current-context query origin and
flags(0,0), then requires the selected ID to equal the attacker before its path
and replacement gates. The native acquisition entry currently rejects existing
targets and cannot be reused unchanged. Downstream special-current-class
retention controls alone do not justify removing the native in-range veto;
earlier original current-target retention must also run. No speculative polling
or retaliation change was added. Corrected static contract and limitations:
`visible-hit-reselection-next-contract-2026-11-17.json`.

### Hit-context selection and ordinary movement heads (2026-11-17)

Twenty original41a150 controls resolve hit-context flags(0,0). Native human
generic-troop hit response now reuses a selector independent of order issuance:
current target first, explicit attacker second, then current-centered visible
query excluding both IDs. Current candidates receive the original15-point bonus;
ordinary query visibility/exclusion filters do not discard the explicit rows.
An only-current candidate returns before scoring. Other queries score/sort before
retention, preserving shared slot writes. Retention uses the original below-five
mobile count, current speed and reverse-threat predicates without a path check.
A different winner prevents retaliation; it does not redirect the hit to that
third candidate. The human ordinary-current class veto remains after selection.

Positive replacement remains bounded by native order/stance/visibility/leash
policies and native damage, capability and path callbacks. Explicit attack orders
keep the existing native exemption; queued hit/threat messages, actor update
result caching, group orders and nonhuman hit context are not claimed as ported.
Evidence: `visible-hit-selector-contract-2026-11-17.json` and20 retained controls.

Accepted ordinary point commands now attach a separate movement record. Arrival
marks it completed; the next admitted owner update retires it. Zero-distance
commands preserve a completed head until that update, and pause does not retire
it. Failed movement stays attached until cancellation/replacement. Automatic
acquisition cannot treat an attached completed/failed point action as no action.
Stop, replacement task commands and accepted attacks cancel it explicitly. Route
probes/retries do not create heads; formation routes install them at command
acceptance. Native path/arrival criteria remain adapters. Gathering's nested
movement, patrol/unload/last-seen movement and livestock/transport dispatch are
separate scopes; this does not substitute a point head for their parent actions.

Focused ASan/UBSan passes original score/query/list checks, native static-current
hit switching, third-winner no-switch, four-versus-five mobile retention, explicit
order boundaries, and point movement attachment/pause/arrival/retirement/Stop.
Bonus/research/healing/AI checks pass. Logs: `hit-movement-{local,bonus}.log`.

The broader compatibility run exposed an explicit-attacker admission regression:
wild predators must bypass ordinary visible-query owner filters. Corrected the
shared admission path; `animal-targeting` passes again, including retaliation.
Focused and combat ASan/UBSan checks pass (`hit-explicit-{local,combat}.log`).
`hit-explicit-fixes.log` returns to the five existing compatibility failures:
instruction speaker color, resource selection, upgrade menu, upgraded drop site,
and Command Center technology sound. These are not claimed fixed.

An unattended native Conquest fixture completed after 1046.93 simulation seconds
with an AI victory, 5881 attacks and 17 kills, without sanitizer errors. This uses
an authored flat map and native AI, not a seed-matched original RMS/AI session;
it establishes a completed match, not whole-game parity. Retained evidence:
`native-one-conquest-run-2026-11-17.jsonl` and its manifest.

A five-unit scenario saved by the original Windows editor exposed three layout
differences in player-data version 1.30: six resource fields, no extra word after
allied-victory flags, and no sixteen player bytes before map data. The parser now
handles that layout while retaining the existing older SCX path. A focused
ASan/UBSan regression checks all five units/positions/resources, malformed and
truncated input rejection, the packaged version 1.22 SCX, and two original medic
scenarios. Proprietary fixtures remain outside the repository.

### Original editor scenario comparison (2026-11-17)

Imported original object ID zero is now assigned a free native ID at the public
scenario boundary, with garrison, supported trigger-object and selected-object
references updated together. RMS allocation stays unchanged. Duplicate zero IDs
and signed-reference overflow are rejected before initialization. The source
scenario remains unchanged. Regression coverage includes garrison, removal and
destroyed-object victory triggers, future allocation and malformed IDs.

A shared original-editor fixture contains three Empire advanced mounted troopers
against two computer-controlled troops, all initially at 145 HP and with zero
resources. Windows read-only sampling retained 1500 snapshots through 242.347
simulation seconds, with no read failures and one snapshot crossing a step. The
original moves enemy ID3 away by the 675ms sample; it survives at full HP. Enemy
ID4 is first observed dead at 6.357s. Human IDs0/1/2 retain 145/85/145 HP. These
are sampled event bounds, not exact callback timestamps.

Native loading now preserves all five units and their original positions under
the coordinate transform. Original ID0 maps to native ID5, which affects the
existing ID-based acquisition delay. The native battle instead kills both
enemies (8.1s and 10.5s of requested updates); human HP is 145/65/25 in original
ID order. Native scenario matchTime remains zero and matchResult remains -1;
frame/30 is the runner input-time basis, not a verified original clock.

This is a measured mismatch, not a complete matched game. Scenario initialization
clears aiPlayers_, while the parser skips AI payloads; native imported scenarios
therefore lack the original computer controller visible in this capture. Resolve
scenario AI activation and then compare acquisition/attack timing with identical
controller conditions. Do not tune damage or timing constants to fit this single
fight. Retained local evidence: `live-small-combat-summary-2026-11-17.json`,
`native-small-combat-manifest-2026-11-17.json` and their raw captures.

Final corrected-import validation: focused lifecycle and import regressions,
combat/gathering/garrison checks, and desktop menu plus 60-frame render/audio
smoke pass. The rebuilt compatibility suite retains the same five known failures
listed above (`scenario-import-fixes.log`); no new failures were observed.
Windows reference music and sound were rechecked at Off; no system-wide audio
settings were changed.

### Scenario personalities and live acquisition timing (2026-11-17)

The original scenario editor uses AI type0 custom,1 standard,2 none. Its third
name array identifies the PER personality and its third payload embeds that
source; these are now retained by the parser. Original serializer/editor evidence
and malformed/custom-payload regression provenance are retained in
`scenario-ai-contract-2026-11-17.json`. Unknown type bytes are retained, then
rejected for active computer players at startup rather than silently activated.

`initScenario` now stages computer programs before changing the world, skips
human/inactive/None players, and activates them after initialization without
running rules during loading. Difficulty is an explicit validated0..4 argument
(defaultModerate); defines and runtime difficulty facts agree. Missing later
scripts preserve the previous game and AI. Embedded source is supported with
packaged includes. External custom include files are not resolved: unsupported
names fail explicitly. Existing filesystem AI loading remains available through
its previous API.

Assets resolves the original56 named PER resources directly from expansion/base
gamedata DRS archives. A synchronous AiProgram source resolver handles includes
without a filesystem fallback. Case-insensitive include deduplication, cycles,
resolver lifetime, missing resources and path rejection are checked. Proprietary
script bodies remain in the user's installation, outside the repository.

The shared five-unit fixture now activates648 original rules for computerplayer2
at Easy difficulty; player1 has no AI program. The complete120-second native
capture still produces the earlier combat outcome: enemy3/4 die, with human
original0/1/2 HP145/65/25. Script activation alone does not supply the original
exploration/tactical controller. The runtime also reports unsupported original
facts/actions, including map-type, set-difficulty-parameter and resource-found;
full AI behavior is not claimed.

A fresh350-snapshot read-only Windows capture confirms identical initial unit
positions and HP, with no read failures. Human originalIDs0/1/2 first show attack
task600/action9 at1504/1661/1961ms and movement at1661/1811/2111ms. Native first
sampled target and movement are0.4/0.2/0.3 seconds respectively. Enemy3 receives
task610/action1 at150ms, then task605/action4, and moves by525ms; it survives and
travels across the map. This is not labeled fleeing from position alone. Capture
samples bound event times; they do not prove a150ms child-action delay.

Original generic constructor5b6dab overrides the base AI3000ms interval with
1500ms and41e410 draws a threshold1125..1874ms. The base constructor consumes
three prior CRT draws, so substituting just one random delay would change the RNG
stream. The live game thresholds for human0/1/2 were1407/1466/1788ms. Original
idle selection uses strict elapsed>threshold, task/control gates and admitted
owner delta; the ordinary no-target path resets elapsed without resampling its
threshold. Native ID-staggered0.1..0.45s initial and0.45..0.61s repeat delays remain
unmatched. Exact owner admission, event paths and RNG lifecycle must be integrated
together before claiming timing parity; no speculative timer constant was added.
Corrected static contract: `scenario-idle-acquisition-contract-2026-11-17.json`.

Reproducible local comparison with input/executable hashes, ID0->5 mapping and
clock limitations: `scenario-ai-timing-comparison-2026-11-17.json`. The original
RNG was not seed-matched and neither scenario run establishes completed Conquest
parity. Windows music/sound remainOff; the existing editor contents were saved as
`codex_editor_preserved_20261117_ai` before reloading the shared fixture.

Validation: parser and focused lifecycle/AI tests pass ASan/UBSan; broad combat
checks and desktop menu/render/audio smoke pass. The compatibility suite remains
at its five previously documented failures, with no new failure observed. Logs:
`scenario-ai-{local,combat,desktop,fixes}.log` in the native build directory.

### Generic troop RNG and owner-admitted idle scans (2026-11-17)

Native generic troop construction now consumes the four verified CRT draws in
original order: base offset, overwritten base threshold, secondary threshold,
then derived idle threshold1125+rand()%750. The caller owns the shared stream;
this does not reconstruct all other object-constructor draws or original scenario
startup seeds. RMS still restores its generator's post-startup random state;
per-object phases require the actual original caller state for exact matching.

The original owner scheduler was executed for144 world steps, with1/2/8 normal
players, Gaia, boundary selections, zero/overflow accumulators and varied step
lengths. Each instantiated non-null player accrues world step milliseconds before
callbacks. The selected owner is cleared at the tail and selection rotates through
all slots includingGaia. Constructor/reset initializes selection and accumulators
to zero. Getter/null-slot controls and12 threshold-reset controls also pass.
Original capacity isGaia+8; the native existing larger diagnostic player table is
not additional original coverage. Evidence: `owner-schedule-contract-2026-11-17.json`.

This scheduler now admits generic troop idle scans using accumulated integer
milliseconds. The scan comparison is strictelapsed>threshold, with elapsed reset
and the same threshold retained after an empty scan. Native movement/task guards
remain adapters. Ordinary action/movement execution and strategic PER evaluation
are not gated by this actor-only selector; the original action-controller update
precedes the owner gate. Queued actor messages and the rest of actor AI dispatch
remain separate work. Other unit-controller families retain their existing timers.

Focused regression checks cover the four-draw stream continuation, equality,
empty scans, active-task deferral, Gaia-inclusive rotation, unsigned wrap, native
integration and pause. The original upgrade/PER isolated controls now explicitly
seed at their probe entry after constructors, rather than assuming world setup
consumes no RNG. Their expected original values are unchanged. The broader
bonus/research/healing/AI suite passes ASan/UBSan with that corrected fixture.

At nominal75ms admitted steps, the shared native fixture's human originalIDs0/1/2
first acquire at1.500/1.500/2.175s, compared with Windows sampled attack-task times
1.504/1.661/1.961s. Targets still differ, and native movement begins in the same
sample as acquisition. The native final human HP is145/0/105; both enemies die,
whereas the original exploration unit survives. Thus this is an algorithm
correction, not whole-battle parity or a seed-matched timing claim. Nominal native
steps are not a replay of the Windows host's actual irregular admissions.
`owner-idle-timing-comparison-2026-11-17.json` retains sources/hashes and boundaries.
A fresh read-only paused Windows snapshot also shows selectedowner2 with elapsed
[75,0,150], consistent with the just-completed owner1 pass.

### Original exploration parent/action contract (2026-11-17)

Task610/order710 uses ordinary movement action1. Task605/order705 is exploration:
the original tactical group path explicitly dispatches exploring units and asks
5ad950 for destinations. Action4 owns a nested movement child, rather than being
an ordinary top-level point move. Ten isolated original-instruction controls
validate child outcomes and in-place forced/nonforced retargeting. Child statuses
1/3/5 request another destination without completing the parent; status4 clears
its primary reference and rebuilds the child. Only parentstate1 completes.

The separate exploration helper and sanitizer checks preserve these transitions.
The initial helper-only boundary is superseded by the gameplay integration below.
State13 failure notification, original group admission, command705 scheduling and
the first task610 producer remain unresolved.
Evidence: `ai-movement-task-contract-2026-11-17.json` and its executed controls.

Final validation: focused lifecycle/owner/exploration checks, bonus/research/AI,
combat and desktop menu/render/audio smoke pass. The spacing fixture previously
issued attacks while the target fortress was invisible: all ten orders dropped
on the first update, and rapid native reacquisition masked the fixture boundary.
A passive spotter plus an explicit visibility check now isolates perimeter
spacing; all ten remain engaged with the original separation requirements.
Diagnostic capture: `building-slots-idle-timing-2026-11-17.log`. No gameplay
threshold was relaxed to make that check pass. The compatibility suite retains
its five existing failures (`actor-ai-timing-fixes.log`). Windows music and sound
were rechecked Off. QuickDesk subsequently disconnected; no further remote
keyboard/mouse actions or claims of a fresh complete game were made.


### Exploration gameplay and resolved startup seeds (2026-11-17)

Native fallback scouting now owns an action4 parent and a separate movement
child. Arrival requests a destination without retiring the parent. Forced
retargeting rebuilds its child; nonforced object-level reuse preserves the parent.
Stop, ordinary point movement and accepted attacks replace both slots. Pause
preserves both. A failed native path stays attached: its status is not guessed to
be an original child-controller result. Focused gameplay checks cover these
transitions, actual arrival, unreachable all-water terrain and fallback scouting.
The original tactical admission, notification cadence and destination planner
are still missing; this integration does not make scenario AI exploration 1:1.

Original notification514/task605 dispatch resolves to local picker41c1d0, not
only the Command Center rings in5ad950. Six original-instruction local controls
confirm Y-major scanning, a single rand()%3 draw even with no candidate, jittered
score replacement, and one final path callback. Twelve ring and eight remembered
object controls also pass. Visibility/zone/path callbacks were modeled. Follow-up executed controls resolve
the apparent history quirk as normal float XY equality: temporary stack pushes
caused the initial static reading to compare the wrong offsets. Seventeen further
controls cover history filtering, raw-bit inputs, signed zero, NaNs and the
eight-entry history writer. Evidence:
`exploration-local-picker-contract-2026-11-17.json` and
`exploration-waypoint-contract-2026-11-17.json`. Native goal selection remains an
explicit adapter until these environmental contracts are established.

Scenario initialization accepts an already resolved CRT seed before construction;
existing callers retain deterministic seed1. Resolved zero is accepted without
host-time selection. Four seed regressions (0,1,24305,FFFFFFFF) check two generic
constructors and repeat initialization. The original explicit-seed editor/test-style path61e570 treats input zero
as a request to resolve the host seed:43ae00 may seed from WINMM timeGetTime and
choose a15-bit draw, or use a retained controller seed. Six original-prefix
controls establish this boundary; world reset is modeled and map/player startup
is outside those controls. Evidence: `scenario-startup-rng-findings-2026-11-17.json`
and `scenario-startup-seed-controls-2026-11-17.json`.

Full startup RNG matching remains open. Original player construction reseeds,
and sprite/facet/heading construction can consume graphic-dependent draws before
the known generic-AI four-draw slice. No compensating fixed skip was added.
A fresh read-only Windows restart capture contains260 snapshots, including
simulation time0: CRT2110559061, worldRandom32204, retained controller seed24305,
and troop thresholds1705/1306/1157/1406/1324. The retained seed field can be stale
on explicit-seed startup, so this is not proof of the entry seed. First sampled
enemy task610 is at150ms and exploration605 at300ms; human attacks first appear
at1353/1504/1954ms. Sampling is non-atomic and does not give exact dispatch times.
`live-startup-rng-restart-analysis-2026-11-17.json` retains the capture hash,
observations and limits. Original game sound/music remained Off.


A further caller trace distinguishes normal startup from that editor/test path.
Normal5ed2ae dispatches world+ec to600310, then6004f1 calls61df00. Its application
mode byte+9ae selects43ae00 or application seed+44; FFFFFFFF in the latter branch
requests a rand() draw. It saves the resolved seed in application+4c at61e054.
Checkpoint draws at61e057,61e0a2,61e0e5 and61e10e advance the stream and overwrite
world+90 before later construction. These stages are not yet ported. The upstream
Restart menu handler remains unproven; no normal-startup claim is inferred from
the explicit editor/test prefix controls. Evidence:
`scenario-restart-seed-dispatch-findings-2026-11-17.json` and companion disassembly.
A later live read was in the editor (application+44=FFFFFFFF,+4c=11839); those
values cannot retrospectively identify the earlier battle's entry seed.

Validation after integration: focused lifecycle/startup checks, bonus/research/AI,
combat, and desktop menu/render/audio smoke pass. The compatibility suite retains
exactly its five prior failures: instruction speaker color, resource selection,
upgrade menu, upgraded drop site and Tech Level Command Center sound. Logs:
`exploration-startup-{local,bonus,combat,desktop,fixes}.log` in the external build
directory. No full-game or startup RNG parity claim is made.

### Destination callbacks and graphic constructor RNG (2026-11-17)

`genie_explore_search.h` ports the original local picker and eight-entry history.
Sanitizer checks compare recovered jitter/tie outcomes, fractional/clipped bounds,
command730, one-coordinate destination sentinels, empty rectangles, history,
and final path rejection. It is a recovered core component, not yet a replacement
for the native tactical planner. Candidate and final path callbacks stay explicit.
Evidence: `exploration-picker-boundary-controls-2026-11-17.json` and the preceding
local/history controls. The integration must distinguish actor-AI command/XY from
movement-action XY; arrival alone does not reset the former.

Executed original callback controls establish candidate4a1b30 terrain-mask and
footprint-collision admission, final4a1d50 bridge to4bcf90, and shared visibility
mask construction624330/getter615430. Local picking excludes explored tiles;
sharing uses mutual allies when enabled, or all nonGaia players with the reveal
attribute. The final path starts from the actor's separate path-position fields,
not automatically its displayed position. Actual collision-query and path-search
internals remain outside these controls. See `exploration-callback-contract-2026-11-17.json`.

A fresh350-sample read-only live capture retains actor command, task, actor-AI XY
and action XY separately. Scout3 first appears as705/605 with unknown destination,
then(75,77); later command/task resets to-1 retain those coordinates before the
next705 destination(71,81). Two executed notification-route controls explain this:
failed local picker → reset → player notification →586a70 spiral → tactical ring
retry → enqueue fresh705. Player notification saves a rand() result and reseeds
with it after callbacks. The spiral accepts explored-but-hidden tiles, uses a
separate information grid, and has a random fallback on failed path validation;
eleven full-function controls cover these branches. Do not repeatedly call the
local picker on known705 as a substitute. See `exploration-reissue-contract-2026-11-17.json`,
`exploration-spiral-controls-2026-11-17.json` and `live-explore-command-analysis-2026-11-17.json`.
Queue application, information-grid lifecycle and complete path parity remain open.

Scenario import now consumes the verified standing-graphic constructor stages
before generic troop AI initialization. This is driven by sequence flags and
angle count: base facet, sprite base frame, optional animated phase, then heading.
It applies to supported generic troop controllers with leaf graphics and no
sprite audio; imported frame/facing override the discarded constructor values.
RMS import retains its existing externally-accounted constructor RNG boundary.
Delta/audio sprites, other controller families, and fresh gameplay spawns remain
outside this change. No hardcoded unit ID or compensating RNG skip was added.

Evidence includes64 actual graphic-stage controls, three bounded actual559e00
constructor-prefix controls for mounted trooper329, and seven normal-startup
seed/checkpoint controls. The constructor prefix executes original sprite,
rotation and action factories, while modeling allocation, spatial placement,
owner registration and list classification. Its nonlocal owner skips creation
audio. These are not complete world-startup controls. Files:
`constructor-graphic-stages-controls-2026-11-17.json`,
`unit329-pre-ai-construction-controls-2026-11-17.json`, and
`normal-startup-checkpoint-controls-2026-11-17.json`.

The live capture spans editor and gameplay startup: the completed gameplay
snapshot records initial seed13575 in application+4c. Supplying13575 to the native
shared scenario still yields five different initial troop thresholds (0/5 exact).
`startup-graphic-phase-comparison-2026-11-17.json` records all values and ID0→5
mapping. Earlier player construction, normal-startup checkpoint callbacks and
other constructor boundaries remain missing; matching the input seed alone is
not matching the full startup sequence. No seed fitting was performed.

A subsequent static trace confirms modern scenario units use the fresh constructor:
605cc0→623540→owner factory5ce480→master factory5c91f0→559e00 for329. Saved facing
is applied at5ce51b and saved frame at6239b5 after construction. This supports
consuming constructor RNG while retaining imported visual fields. Player-order
analysis also finds Gaia first, then active owners in ascending order. The base
player constructor draws/reseeds, later draws for owner+1d98, and Gaia adds its
own subsequent draw. Research, AI construction and other callbacks remain part
of the unresolved complete player RNG sequence; no flat per-player skip was added.

`genie_explore_spiral.h` now ports the separate outward spiral, current-visibility
and information-grid gates, reservations and randomized quarter fallback. Tests
cover four rotations, exhaustion, class58, failed-path marking, weighted quarters,
corner order and production CRT advancement. Fifteen original-function controls
support these branches. This remains a core component with explicit callbacks;
it does not bypass the still-missing tactical queue/information-grid lifecycle.

Precision controls caught a one-tile local-search bound difference near an integer.
The initial isolated emulator inherited single precision, which is not evidence of
the game's runtime mode. Original world61ee32 explicitly installs extended/nearest
precision before owner/object/action callbacks, restoring it at61f9cf. Under that
scope, nextafter(1,0)+5 truncates to5 rather than a float-rounded6. The native
simulation picker now uses double intermediates for its bounds. Evidence:
`exploration-simulation-fpcw-contract-2026-11-17.json` and explicit control-word
controls. This scope is not generalized to unrelated UI execution.

Final gameplay validation for the constructor change: focused lifecycle/startup,
bonus/research/AI, combat and desktop smoke checks pass. Compatibility retains the
same five failures, with no new failures (`startup-graphics-fixes.log`). The two
new destination components also pass standalone ASan/UBSan checks. Reference
music/sound settings were left muted throughout; QuickDesk later disconnected,
so no further remote input or final paused-state claim was made. The SSH master
was closed and the user's untracked screenshot was preserved byte-for-byte.


### Tactical exploration staging and scenario startup checkpoints (2026-11-17)

Native exploration orders now pass through the original-shaped tactical staging
queue: at most 200 records, adjacent matching destinations grouped in actor order,
one local-ring payload per group, and a flush after each owner. Application occurs
at the next local-ring drain. Stale/dead/transferred actors are revalidated then.
The forced exploration command activates during that application; no extra deferred
phase was introduced. Other tactical opcodes, information-grid admission and the
full original destination planner are still not integrated.

Evidence: `exploration-command-queue-contract-2026-11-17.json`, the queue controls,
and `exploration-command-immediate-activation-controls-2026-11-17.json`. Eighteen
new original-instruction controls cover grouping, capacity and immediate activation.
Native checks cover physical ring wrap, group ordering, signed-zero destinations,
pause, death, ownership changes and session reset. Existing fog fixtures were
corrected to use instantiated owners and the previously established registered
non-building death-reference behavior (419396); no engine visibility rule changed.

Scenario startup now consumes the map/player checkpoints, Gaia scheduling draw,
per-player constructor save/reseed wrappers, post-load owner activation wrappers,
and final world checkpoint at their recovered boundaries. It uses the existing
per-graphic and per-troop constructor routines, without seed fitting or unit-specific
skip counts. Original base-player, research-tail and owner-load controls establish
zero RNG consumption for the tested Empire scene branches. Optional AI construction
is wrapped, but its complete internal state is not reproduced by this result.

The same authored five-mounted-trooper scene was loaded by the original Windows
executable and the native parser. Seeds 13575 and 18062 independently match every
unit's offset, secondary threshold and acquisition threshold (30 field comparisons)
and both final startup CRT states: 2662558189 and 398728675. The latter comes from
the first fully populated time-zero snapshot, sample59; subsequent samples are
retained, not discarded. Evidence: `startup-rng-closure-ledger-2026-11-17.json`,
`shared-scenario-startup-rng-sequence-2026-11-17.json`, and
`tactical-startup-live-comparison-2026-11-17.json` in local research storage.

Later time-zero CRT states differ while original world+90 remains6084. Twenty
executed controls show accepted local world entry unconditionally reseeds from
world+90 at61ee03, independently of ambient CRT. Even an unforced zero-delta
original entry resets and stores the final draw; earlier rejected timing gates
are separate. Native forced test updates intentionally execute simulation bodies
at zero delta. They are not a model of that unforced original zero-delta branch.

Native simulation now retains the final draw as a separate world checkpoint and
restores it at accepted simulation-core entry. The regression deliberately alters
ambient CRT between two steps and observes unchanged per-player draws. Scenario
startup supplies its proven checkpoint; native sandbox/RMS first-step finalization
remains unresolved, and their exposed construction-state outputs are preserved.
Direct HUD/skirmish work before the simulation-core boundary remains an ordering
limit. These results do not establish complete-game, all-civilization, all-graphic
or RMS session-startup parity.


The existing upgrade oracle ends inside a simulation step. Its regression now
asserts the full post-upgrade CRT directly, then explicitly seeds the separate PER
observation boundary. Previously it implicitly crossed a world-entry reset that
was missing from the native engine. Original upgrade goldens are unchanged.
The inner-world and owner-order fixtures likewise explicitly seed their documented
entry boundary instead of relying on constructors leaving seed1 untouched.


Four further original world-loop controls validate consecutive checkpoints for two
players: seed1→1997→14968→8195→20970. The third-step player-two PER draw is11638;
the fourth-step player-one draw is10525. The AI fact regression now uses those
values across world reseeds (negative divisor and zero-limit checks retained),
replacing expectations derived from incorrectly carrying full CRT between steps.
Evidence: `world-checkpoint-multistep-oracle-2026-11-17.json`, executing the original
world/owner loops with explicit empty object bodies and controlled PER draws.


Final validation: focused local/lifecycle/startup/queue checks, bonus/research/AI,
combat, fog/conquest and desktop smoke all pass. Core checks use ASan/UBSan.
Compatibility still reports exactly the five previously tracked failures:
instruction-speaker-color, resource-select, upgrades menu, upgraded-drop-site,
and tech-level-command-center sound. No failure was disabled. Final logs use the
`world-checkpoint-` prefix in the external build directory. Desktop smoke verifies
60 update/render/present frames plus streamed audio/EOF handling, not an audible
manual playthrough. Windows reference audio remained Off; the SSH master was
closed. The untracked player-conquest-result.png hash remains unchanged.


### Tactical payloads and RMS session-finalization controller (2026-11-18)

The shared tactical queue now compares the full recovered header: issuing owner,
opcode, target ID, target owner, XYZ, range and three flags. The original emitter
identifies the byte previously described as a class as the TARGET OWNER. Commands
700 and729 normalize range to zero before staging. A further correction to the
previous interpretation: grouping compares adjacent records and the packet uses
the LAST record's header. Signed-zero and NaN-chain controls establish this;
actor IDs remain in submission order. Native tests retain the physical ring-wrap,
capacity200, pause and session-reset coverage and add all header discriminators.

Native military attack decisions now stage command700 instead of immediately
installing an attack. At local application they revalidate actor ownership,
clear the old task for forced activation, and attempt the captured target ID.
A missing target leaves the old task cleared. Only the tactical planner emitter
changed; action-child movement and automatic combat acquisition remain direct.
The current native emitter uses flags1/0/1. Native attack construction, capability
checks and pathing remain adapters, not original actor+1e8 parity.

Evidence: `tactical-command-expansion-findings-2026-11-17.json` and its grouping,
activation and issuer controls: 64 new original-instruction cases. Native checks
cover delayed attack application, pause, missing targets, transferred actors and
session replacement. These controls also recover710 point movement and706 stop,
but source audit finds no native military planner emitter to connect yet.
`selectAiMilitaryGroups` and `rankAiTargets` still have test-only callers.
Readiness stop uses a separate local opcode1 path; group-state7 movement uses724,
so indiscriminately routing action movement through710 would be incorrect.

RMS finalization order is now established by the original call graph and chained
execution: map completion, two checkpoints, three owner-update passes including
Gaia, another checkpoint, common owner finalizers, final saved-world checkpoint,
owner activation wrappers, then derived starting resources/age research. The
starting-age loop601f90..6026be follows the return from base-world61df00 at6004f6.
The conditional601636 draw belongs to special unit826/terrain40 setup, and was
not added as an unconditional normal-mode draw.

`genieRmsPrepasses` reproduces that controller's three ascending passes. The native
session uses existing primary-object and owner-AI callbacks at zero elapsed time;
AI programs are installed after initialization. For nonempty owner primary lists,
the common tail saves its world checkpoint before activation and age research.
`initRms` remains the generation-only boundary; `initRmsSession` now includes these
later phases. Tests distinguish its post-research ambient CRT from its saved world
seed, which the next simulation entry restores.

Original controls: 54 prepass cases (including initial owner selector-1), nine
nonempty-owner common-tail cases, nine chained cases, one retained age-input chain,
and five actual age-research cases. The 27 prepass goldens and nine chain goldens
are checked directly by the native controller regression. For the existing6/1
fixture, generation ends at3895143042; controlled no-object-draw finalization
reaches checkpointCRT705322253, savedworld10762 and post-activationCRT9653.
Actual age3/4/5/6 controls entered at9653 finish at4799/18572/25671/25671. Those are
composed phase results, not an uninterrupted populated-world original execution.
Evidence ledger: `rms-session-finalization-findings-2026-11-18.json`.

Limits: native object/manager callbacks throughout the startup passes are not yet
verified against full populated original execution; original selector/global-pass
state and nonlocal owner camera bookkeeping remain incomplete. Empty primary-owner lists
enter original5d1110 randomized starting-building/worker creation; the native
adapter leaves the final checkpoint unresolved for that branch. Camera selection
prefers a queried Command Center, not simply the first109. No universal RMS
startup, complete tactical controller or whole-game parity claim follows.


The native nonempty RMS start now focuses the local camera using the recovered
109 query: nearest to original(0,0), stable ties, otherwise the first primary
object. Three original camera fixtures pass through the native axis conversion.
This adds no RNG calls. The desktop launcher still invokes `initSkirmish`; RMS
session startup is currently exercised through its engine API and tests rather
than presented as a newly completed launcher game mode.

Further research retained for the next integration: fourteen original group-gather
controls recover724 movement versus local opcode1 Stop, strict adjusted-distance
comparison, task admission, retry saturation and command priority. The missing
ordered group records, phase7/8/9 lifecycle and resumable budget scheduler prevent
an honest direct bridge from the standalone grouping/target helpers. See
`tactical-military-bridge-findings-2026-11-18.json`.

Empty-owner5d1110 placement now has76 reduced original controls and38 independent
extended-precision comparisons, with collision/factory/completion callbacks
explicitly modeled. CC exhaustion uses4999 placement checks and10000 draws;
workers retry positions without rerolling sex and read resource84 after CC
completion. Actual startup FPU mode remains unresolved: four cases change float
positions between tested precision modes. Actual collision and factory effects
also remain open, so this branch is still not installed in the native engine.
See `rms-empty-owner-placement-findings-2026-11-18.json`; callback draw variants
verify interleaving, not the actual constructors. No emulators remain running.


Final verification for this change: focused local/queue/lifecycle checks, the
RMS session/age runner, the complete bonus/research/AI suite including camera
fixtures, combat, fog/conquest and desktop smoke pass. Native core checks use
ASan/UBSan. Compatibility retains the same five failures without disabling or
relaxing them; see `rms-finalization-fixes.log`. Final external-build logs use
`rms-finalization-`, `rms-camera-` and `rms-session-finalization-native` prefixes.
The smoke run covers menu flows and60 update/render/present frames with dummy
sound/music verification; no new audible/live-Windows-playthrough claim is made.
QuickDesk audio settings were not changed. The user's untracked screenshot is
unchanged and no compiler or emulator is left running by this work.


### Empty-owner startup: recovered controller (18 November 2026)

The precision question above is now narrowed by the original CRT chain:
636601 → 63b80c → 632b4d → 637118 selects 53-bit precision before WinMain.
Four executed control-word cases confirm it. A read-only live Windows context
capture found 0x027f in all twelve threads, but those waiting contexts do not
identify startup or simulation execution. The simulation temporarily selects
extended precision, so this is not a universal floating-point setting.

`genieEmptyOwnerStart` now preserves original Y/X sampling, collision-radius
half offsets, 4999 Command Center checks and the final unused sample, worker
sex across retries, and factory/completion callback boundaries. Five captured
vectors and exhaustion run in the permanent player-start test. Factories and
placement predicates remain explicit callbacks; this helper is not yet called
by `Game::initRmsSession`.

Eighteen original fallback controls used actual placement, factories and building
completion for civilizations6/1, three seeds and0/1/3workers. Each tested109
constructor consumes four draws, completion draws and reseeds once, and each
83/293 constructor consumes seven draws. The captured registry adds only the
Command Center and workers: a table-capacity change was not extra annex creation.
These controls retain an occupied RMS world and explicitly empty one owner's
primary list; they are not pristine full-session captures.

Shared placement primitives now check inclusive terrain bounds, the strict
0.05 multiplier threshold and rectangle overlap, with eighteen original reduced
controls. Half offsets use collisionSize; the placement gate uses clearanceSize.
Twelve original occupied-worker queries reject in the empty-owner branch,
where the ordinary RMS query flag skips those workers. Forty-four captured
worker candidates agree with CC footprint rejection; water, slopes, diplomacy
and dead-scenery policy are not established by that result. Native UI/pathfinding
placement cannot be substituted unchanged. Worker retries in the recovered
controller are unbounded; a production adapter needs safe cancellation and a
verified viable placement policy before connecting it to the launcher.

Local evidence: `rms-empty-owner-closure-findings-2026-11-18.json`,
`rms-empty-factory-v5-result-2026-11-18.json`,
`rms-empty-owner-geometry-oracle-2026-11-18.json`, and
`rms-empty-owner-occupied-worker-gate-oracle-2026-11-18.json`.


### Military readiness and movement boundary (18 November 2026)

The standalone military module now has the recovered full-count type100 phase8
readiness pass and phase7 destination refresh. Eight original phase8 controls
cover continuation IDs, missing cursors, completed groups, retry10/11, missing
members and exact host-budget exhaustion. The native tests additionally retain
unsigned clock wrap and explicit unsupported count-deficit handling. Destination
refresh follows the first nonnegative member ID rather than a centroid; a missing
lookup preserves the existing destination.

This is not the full24-phase scheduler. Admission, count-deficit home/region
callbacks, membership reconciliation and phase9 target planning remain outside
the helper. The current skirmish policy is unchanged. Six actual command724
controls accept priorities0,1,50,99,100,255 with forced flags1/0; priority is
stored, not an immediate sorting/admission gate in that path.

Movement needs separate integration: initial408648 arrival uses direct footprint
edge distance <= spacing. State4 delegates to4a47b0 instead of repeating that
check. Path completion/failure requests are reported on the next action update.
A later point-arrival branch uses distance-spacing <1e-7 only with spacing>0.1
and qualified path conditions. No universal per-tick distance shortcut follows.
The existing ordinary point path would overrun military spacing;724 is not
silently translated into it. No direct RNG calls were found in the inspected
controllers, but transitive path callbacks remain unverified.

Local evidence: `tactical-readiness-pass-controls-2026-11-18.json`,
`tactical-command724-priority-controls-2026-11-18.json`, and
`tactical724-movement-lifecycle-findings-2026-11-18.txt`.


Gather dispatch now produces the original724 payload or invokes the local Stop
callback in member order. It preserves state7/state12 thresholds, force/task
admission, retry saturation, strict distance comparison and priority conversion.
Readiness uses the rounded adjusted distance and accepts equality; dispatch
uses the unstored adjusted distance and moves at equality. Geometry is supplied
by the caller as footprint-edge distance, not recalculated as centre distance.
Sixteen original cases agree at explicitly selected53-bit and64-bit precision;
an additional conversion case verifies signed low32-bit truncation before the
upper priority cap. Native sanitizer tests include these values and ordered
mixed Stop/move emission. This still does not connect the original scheduler to
`Game`: qualified path arrival and group admission remain integration gates.
Evidence: `tactical-group-gather-fpcw-027f-2026-11-18.json`,
`tactical-group-gather-fpcw-037f-2026-11-18.json` and the corresponding priority-edge
capture. Double intermediates cover these finite controls, not all extended
precision boundaries.


Verification: all20 permanent asset-independent algorithm executables pass with
ASan/UBSan and warnings-as-errors (`script/test_algorithms.py`), including the new
startup and military checks. Log: external build directory,
`empty-owner-military-algorithms.log`. No live gameplay or whole-session parity
claim is added by this run. QuickDesk settings/audio were left untouched.

### Gameplay integration: empty owners and military orders (18 November 2026)

`initRmsSession` now invokes the recovered empty-owner controller before saving
its world checkpoint. The owner-aware gate uses original-coordinate footprint
bounds, terrain multipliers, CC slope rejection, the eight-tile search window,
clearance-versus-collision extents and directed alliance policy. New original
controls cover33 CC and16 worker obstacle cases. Important correction to early
notes: object+28 points to its tile, so the dead-tree predicate reads terrain,
not a sprite subtype. Unstarted construction ghosts differ from merely pending
foundation graphics.

Starting109/83/293 creation now interleaves constructor RNG, native registration,
resource accounting, completion research and the post-completion worker-count
read. Local foundations paint before worker placement; remote foundations retain
the deferred renderer path. Clearable overlapping scenery enters deferred death.
Negative worker counts produce no workers. A native100000-candidate safety limit
aborts otherwise unbounded worker retries; this is deliberately not original
failure behavior. These are stock-master startup callbacks, not arbitrary mod
factory support. The desktop launcher still uses its native skirmish map path;
RMS startup is connected to the session API, not a new launcher map mode.

Production PER `attack-now` now admits ordered land groups, uses recovered
terrain regions/grouping, and dispatches gathering through queued724 or local
Stop. The original default profile supplies SN34=50,41=4,227=75,230=20;
script overrides remain per player. Constructor596d10 and49 actual597300
profile dispatches establish those defaults (`tactical-default-profile-oracle-
2026-11-18.json`), not raw tactical-constructor initialization. Native fallback
skirmishes also admit new waves without stranding reinforcements. Group removal
preserves desired count; empty groups disappear, and scenario owners are not
limited to the two-entry skirmish center registry.

The724 controller now owns its range, priority and original action state.
Initial arrival uses footprint distance; movement completion and failure remain
attached until their following action update. Stop clears both native and
military action state. The pathfinder remains native: terminal-point paths
substitute for original qualified path flags, and original505/506 notification
side effects are still incomplete. Class36 requests transformation before movement and remains unsupported by
this point-movement bridge; mobile class34 uses normal movement. Original
transformation actions124/125 are not yet represented.

Military phase7/8 runs at the existing native PER evaluation cadence with a
native2ms budget, not the complete original24-phase driver. Count-deficit groups,
phase9 target/scouting selection, zone-cache lifecycle and actor task metadata
still use explicit native adapters. These integrations are playable steps toward
parity, not a complete original AI or pathfinding implementation.

Verification for this integration: the full local simulation/action regression,
RMS session/starting-age checks, bonus/research/healing/AI checks, fog/scouting
and conquest-state checks pass under ASan/UBSan. The previous immediate-wave
fixtures now explicitly account for readiness; the fog fixture supplies100%
admission and generous spacing to isolate its unchanged knowledge assertions.
Class34 ordinary724 movement has a dedicated production regression.

The unchanged scripted-player conquest driver also wins against the running
native AI at2103.0 simulated seconds (35:03), using normal gathering, construction,
training costs and combat, without resource/unit/damage cheats. This is one
complete native match, not a seed-matched Windows playthrough or general AI parity
proof. Its log and victory image are in the external build directory under
`startup-military-match.log` and `startup-military-match/`.

The rebuilt desktop app passes60 update/render/present smoke frames, effects,
streamed music and EOF looping with dummy drivers. No new audible comparison is
claimed. Other validation logs use `startup-military-` prefixes. QuickDesk audio
and settings were not changed, and research artifacts remain local.

### Retained military phase ordering (18 November 2026)

The bounded military cycle now retains Refresh/Readiness/Planning state across
callbacks. Original59f194→59f231 keeps phase8 while its group cursor remains set;
59f789 advances the phase before59f799 checks the elapsed budget. Accordingly,
continuation no longer refreshes group destinations or invokes target policy.
Readiness completing at the deadline retains pending planning for the next
callback. The fallback army path cannot bypass that gate for grouped actors.
Unsupported deficit handling remains a native skip, but it must finish traversing
later groups before native planning runs. Cadence, the2ms default budget, and
phase9 policy remain adapters rather than the complete24-phase scheduler.

Original724 reissue research confirms existing forced replacement behavior:
24 object-level controls distinguish unforced sameXYZ reuse from forced head
replacement in states1/3/4/13;20 AI controls confirm incoming forced priority wins.
The production regression now queues changed ranges after completion, during
movement, and after an unreachable path failure. Completed-head retirement can
occur during staging in the native test; retained-head semantics are independently
established by the original controls. Evidence:
`tactical724-reissue-findings-2026-11-18.json` and the existing
`ai-controller-facts/attack-scheduler-findings.txt`.

### Depleted military groups and home regions (18 November 2026)

Original attack-now assembly at5ae70a sets group flag8. Phase7 therefore shrinks
requested strength to surviving membership before checking initialization. The
native issuer now preserves this flag instead of leaving depleted armies waiting
for replacements. Phase8 also implements the separate deficit branch: after
readiness, the first member and first admitted Command Center109 are compared
using the member's terrain restriction. Different regions release the smaller
group even when not ready; same-region or missing-home groups wait when ready
and gather when not ready. A casualty between retained phases exercises this
branch before the next phase7 shrink.

The original unflagged refill helper requests desired count, not deficit, from
the first selected group. It can overshoot requested final membership, caps total
membership at40, and timestamps appends without issuing commands. Its recovered
behavior is tested, but native group creation currently only emits attack-now
flag8 groups. Other original group origins and initialization remain unported.

Evidence:14 readiness-deficit controls, home lookup controls,14 refill controls,
and9 actual attack-now flag controls, retained locally in the
`tactical-readiness-deficit-controls`, `tactical-deficit-home-controls`,
`tactical-phase7-refill-controls`, and `tactical-attack-group-flag-controls`
2026-11-18 artifacts. Command Center identity is master+18 (DAT unit ID), not
copy/base ID. Original lookup uses controller admission order rather than nearest
home; native active-object admission/removal and region-cache lifetime remain
adapters. Invalid native region queries do not release a group.

This supersedes the earlier unsupported-deficit/native-policy fallback notes.
ASan/UBSan local simulation checks pass, including home admission order, same and
different regions, absent homes, ownership loss between phases, and flag8 shrink.
The pure scheduler checks also pass with warnings treated as errors. The unchanged
complete conquest driver wins at2092.2 simulated seconds (34:52), without cheats;
this is a native regression, not a Windows full-match equivalence claim. Logs:
`military-deficit-local.log` and `military-deficit-match.log` in the external build.

### Tactical path request acceptance (18 November 2026)

Five actual4a30f0 controls accept free, occupied and coincident point requests,
retain exact spacing bits, install target-1/path flags4, and consume no RNG.
Three bounded4084b0 first-update controls additionally execute the real request,
registered restriction cache and first4a47b0 step with zero elapsed time: free
and Command-Center-occupied destinations return0/state4. Entering state4 invokes
virtual28 synchronously through408430; entry into state3 does not recurse.

The shared movement action now invokes its first path-status callback on state4
entry. The native adapter separates acceptance from synchronous route solving:
an unavailable native route remains accepted on that first update. The subsequent
failure remains the native provider policy, **not** recovered original retry
latency. Full original path-service scheduling is still unclosed; stationary
fixture failures without that complete context are excluded from golden evidence.
Local artifacts: `tactical724-realpath-request-oracle-2026-11-18.json` and
`tactical724-first-action-update-oracle-2026-11-18.json`.

The ASan/UBSan local regression passes (`military-path-request-local.log`), including
an unreachable-route assertion on the first admitted action update, immediate
path callback results, deferred notifications, forced reissue, pause and Stop.
The previous casualty-handling desktop build separately passed its menu/render/
audio dummy-driver smoke (`military-deficit-desktop.log`).

### Packaged RMS computer personalities (18 November 2026)

`initRmsSession` and public `loadAiScript` now resolve missing bare personality
names from the installed game archives, including RandomGame and its include
tree. Existing local entry files and explicit paths retain filesystem loading.
Source mode is selected once: malformed or unreadable local files never fall
back to a packaged personality, and packaged includes cannot be shadowed by
unrelated files in the working directory. Failed loading remains atomic for the
running world and AI state.

Session checks cover mixed packaged/file personalities, relative custom includes,
local-name precedence, malformed local files and explicit missing paths. The
session/starting-age and fog/conquest checks pass under ASan/UBSan in
`rms-packaged-ai-*.log`. This makes the normal RMS API capable of loading the
original personality; it does not expose RMS in desktop setup or establish full
original PER/controller behavior. The path-acceptance build also completed the
unchanged conquest match at2092.2 seconds (`military-path-request-match.log`).

### Group target selection in gameplay (18 November 2026)

Ready standard land groups now build one target plan instead of independently
issuing tactical700 attacks for each soldier. The shared stages use recovered
5941a0 member aggregation,5934a9 candidate gates,591580 nearby-threat gates,
592430 metrics, existing592980/592c30 ranking,593938 direct-path continuation,
and5a31c0 retention. A selected target produces one local command containing the
ordered member list. Human and AI group attacks share the existing native
formation placement provider; the original44adb0 grouping executor is not ported.

Valid targets are retained without repeated dispatch. Hidden mobile targets reset
the group without Stop; hidden buildings remain retained. Missing/dead/allied
targets reset and queue Stop. Ranked continuation preserves its candidate order
and cursor; the first attempted record remains exempt from the host-time budget.
Unimplemented blocker/transport fallback stays unsupported instead of pretending
that failed native direct pathfinding proves original rejection. Native scouting
still supplies the no-supported-target behavior; full phase9 state18/11 planning,
area metadata callbacks and the complete24-phase driver remain unfinished.

Original controls include group aggregation,27 candidate filters,10 threat queries,
16 metric cases plus fractional and five zero-reload cases,14 target-retention
cases and12 ranked-path cases. Zero divided by zero produces the original
unordered-sum FLT_MAX sentinel; positive damage divided by zero produces infinite
DPS and zero kill-time. Fractional divisions stay unrounded until the float
accumulation store. This does not emulate arbitrary extended-x87 boundary cases.
Artifacts use `tactical-target-*` and `tactical-phase9-retention-controls-*`
2026-11-18 names in the local reference directory.

The native bridge supplies observed ID/owner records in native append order,
current active-object lookup, native damage/range providers and terrain regions.
Original AI knowledge admission/retirement, frozen-record lifetime, owner-state
callbacks, special-motion virtual300, conversion eligibility, specialized victory
priorities and path-service behavior remain adapters or explicit unsupported
branches. Observed record ownership drives threat diplomacy; live master metadata
drives metric preferences. This is a connected standard-land subset, not full AI
parity or a claim that hidden destruction timing matches the original registry.

Verification: the new pure helpers pass ASan/UBSan with warnings as errors; the
local production regression covers shared attack targets, paused queue dispatch,
closer-enemy retention, hidden mobile/building distinction and deferred Stop.
Fog/scouting and conquest-state checks pass. Unchanged complete-game drivers win
for the player at2231.4 seconds (37:11) and for the AI against an idle player at
510.7 seconds (8:31), on both standard and explored maps. No units/resources/damage
are injected by those match drivers. Logs use `military-group-target-` prefixes.
These are native regression matches, not seed-matched Windows full games.

### Specialized target priorities (18 November 2026)

Seventeen actual original controls establish priority precedence for Terminate
class46, victory-event owner flags, prototype104/SN106, gate class8/SN107, and
prototype276/SN108. Only SN value1 enables each override. Original constructor
and all49 profile events confirm fresh SN106/107/108 values are-1, now retained
in native player state. The shared resolver keeps unknown relevant inputs
unsupported rather than assigning a normal priority implicitly.

The native Conquest/Command-Center match bridge supplies its non-Terminate mode
and explicit no-victory-event adapter, plus current per-player strategic numbers.
It no longer excludes every specialized target category. The original victory
manager/event109..115 lifecycle and conversion eligibility remain unported.
Evidence: `tactical-target-priority-controls-2026-11-18.json` and
`tactical-priority-profile-oracle-2026-11-18.json`. Pure helper checks pass with
sanitizers and warnings as errors; the updated local simulation checks pass in
`arid-match-local.log`.

## Packaged Arid desktop launch and terrain blending (2026-11-18)

The desktop setup can now launch packaged RMS resource54201 (Arid, installed French label Désert) at Tiny120, two Empire players and normal starting resources. The custom small match remains available. Setup failures preserve choices and restart regenerates the same seed. Original installed strings supply the map/setup labels. This is one bounded map profile, not all-map UI or civilization parity; the computer uses the native fallback economy.

The shared software renderer now multiplies masked terrain texture RGB by its lighting tint instead of replacing the texture with that tint. Alpha-only occlusion silhouettes retain their existing colour behavior. Pixel checks cover full/partial masks and silhouettes; desktop smoke rendered the actual Arid assets without white terrain patches. RMS match checks passed for starting objects/resources, pause, reveal, population validation and deterministic restart. A full normal-resource Arid game is still under test; completed custom-map games do not certify this profile.

### Movement wrapper and visibility refresh (18 November 2026)

Authentic path contexts now initialize passability through4b03f0 and execute4a1a00 before409870. They show installation and the first prepared tick remain stationary, free motion starts next tick, and both successful506 and failed505 notifications remove the action on their deferred update. The earlier isolated408857 result3 retention observation omitted outer409870 removal and is superseded. Blocked original paths approach the building edge and retry; native route solving still does not reproduce that latency.

Native tactical movement now advances existing motion and its sprite before the action, suppresses same-tick movement after preparation, and removes failed actions after notification. Standing graphics initialize only on a resolved graphic identity change, sharing the existing upgrade sprite initializer: actual worker transitions consume two CRT draws, identical standing graphics consume none and preserve their frame. Original controls: tactical724-natural-controller-{free1,free0,blocked0,inrange,standing13}-2026-11-18.json and accompanying findings. Native tests cover first-tick position, range arrival, deferred failure removal, exact sprite RNG and unchanged-graphic frame retention.

A sampled Arid match exposed repeated all-object scans during visibility refresh. The final memory/selection pass now reuses a refresh-local list of eligible sight sources and their calculated radii. It preserves source order, exact coordinate conversion, stencil checks and refresh timing; ordinary live queries remain uncached. Differential checks cover allied sight, death, garrison, construction, annexes and fractional/border coordinates. All local simulation regressions passed under ASan/UBSan in search-movement-visibility-local.log. Full-match AI search validation remains separate.

### Connected exploration and no-target search (18 November 2026)

Original type101 explorer groups now enter native production phase6/7 admission independently of attack groups. Registry refresh precedes their first count; desired size1 uses the original preferred classes, while general refill preserves ineligible holes in the first40 candidates. First orders use the recovered home-ring destination search and remembered-object fallback. Original remembered positions are byte coordinates; distance truncation and first-tie behavior are covered by saved executable controls.

Completed movement now forwards the exploration parent request through the original514 notification RNG wrapper, spiral search, information-grid reservation and forced705 queue. First-observed cells update the exploration information and quarter counters; failed search opens known hidden cells for revisiting. Initialized explorer groups retain their identity and retry after the verified SN76 interval. The original periodic revisit timer depends on nested constructor RNG context not yet carried by the native startup API; that timer is not guessed or claimed implemented.

No-target type100 groups use the original idle/busy timers, retained origin, two-draw offset and state18 Stop transition. Native route solving, action readiness, knowledge-record lifetime and military update cadence remain adapters. The old grouped-unit fallback waypoint policy no longer substitutes for these controller states.

Attack notifications also feed the recovered quarter counters: original513 victim dedup and group gates precede58f260, which surprisingly uses X endpoints for both quarter axes. The owner wrapper preserves its15-bit reseed even for humans without loaded AI. Native direct damage notification timing and specialized retaliation remain incomplete; the full original event queue is not reproduced.

Local sanitizer regression checks pass for production scout admission, continued movement over multiple destinations, pause/queue behavior, exact callback RNG, information reservations, attack-memory gates and reset. Complete unchanged custom-map AI-versus-idle matches now win at778.6 simulated seconds on both standard and explored maps, within the existing900-second bound. These are native regression matches, not Windows seed-matched game certification. The normal-resource packaged Arid match is still being evaluated separately.

### Original PER resource and player facts (18 November 2026)

The rule evaluator now supplies player-human, player-in-game, players-stance, stance-toward, resource-found and known RMS map-type values.186 original fact/selector controls establish asymmetric diplomacy,16 any/every selectors, first-match caching and vacuous every results. Native active-player state remains an adapter for original per-player defeat state; direct Gaia queries stay unknown until its controller identity is verified.

Resource discovery uses sticky food/carbon/ore/nova flags.21 reduced original admission controls establish berries-only food, strict footprint-distance gates, no-center bypass and defaults SN86=25/SN87=100. Carbon requires a first-observed forest tile containing a tree. Changing SN86/87 reconsiders remembered deposits; merely evaluating the fact does not. Native visibility admission, first-owned Command Center order and economic record invalidation remain adapters. Production tests verify real Gaia resource visibility, hidden-resource rejection, animal exclusion, persistence and threshold changes after losing sight.

Original setup dispatch5c9f25 maps mapID9 to packaged resource54201, so Arid now reports desert rather than an invented identity. Non-RMS diagnostic worlds retain unknown map type. Pure fact/resource checks and the complete local simulation regression pass under ASan/UBSan (original-ai-resource-local-recheck.log). The original personality additionally needs its real setup defines: a diagnostic supplying difficulty alone omitted population-derived constants, so that incomplete-context run cannot establish original AI gameplay readiness.

A paired release microbenchmark of the earlier visibility-refresh optimization measured200 paused updates with2002 objects: median2.752016 seconds before versus0.027774 seconds after, across three paired runs. This measures only paused visibility processing, not whole-game FPS or simulation throughput. Logs: visibility-benchmark-paired.log.

### Power field and unpowered-building fact (18 November 2026)

The shared power query now reads the original integer tile field instead of adding collision footprints to a radius9 circle.120 original61f140 controls cover all20 radii, center/corner clipping and core/droid sources. The original static table matches existing sight-stencil family0. Completed awake-list cores12 and uncontained class61 droids use owner resources18/30; each admitted world step rebuilds owner bits before object updates. Queries and paused inspection retain that snapshot. Annexes delegate to parents; special prototype/class exemptions and own-only field queries follow54bda0.

Recovered master gates supply requires-power and the12 information-AI candidate prototypes. The rule too-many-unpowered-buildings uses strict count>SN162, default2, so allied power and excluded buildings do not incorrectly satisfy it. Native building-registry lifecycle remains an adapter.

ASan/UBSan local regression passes, including existing healing checks and new power tests: stencil edge versus old footprint extension, allied ownership, source death and construction across snapshot boundaries, loaded DAT radius, power droid boarding, and PER counts2/3. Clone Campaigns has no power-radius research in its DAT; the variable-radius test is explicitly an authored DAT fixture, not an invented technology. Log: original-power-local-final.log.

### Original AI session compilation context (18 November 2026)

Original57eb00 setup supplies population, difficulty, starting-age/resource and map/victory compilation context before loading PER. Its prefix normalizes resource0 to low and age0 to base age; the earlier six-define control began after that prefix and did not establish the complete default. Global civilization names from DAT name2 are numeric constants; only the player's own civilization is a type5 preprocessor definition. Player-local my-civ/my-player-number constants also precede parsing. These distinctions matter: missing population context suppressed worker training, and missing civilization constants suppressed the non-Federation prefab rule.

AiProgram now accepts initial constants before root/include processing. Native scenario, RMS and explicit script loaders supply known session/player data and preserve unknown metadata. RMS session options carry population, difficulty and optional map-size/victory identity; desktop Arid supplies its actual Tiny/desert/population settings. Explicit compiler defines replace their generated setup category without altering runtime settings. File/archive source selection and failed-replacement atomicity remain unchanged.

Pure context checks and the complete local sanitizer regression pass. Production checks cover original civilization enums versus own-civ defines, root/include aliases, Arid settings, explicit difficulty override, failed replacement and clearing stale map identity. This fixes compilation prerequisites, not the complete original economy controller. Log: original-ai-context-local.log.

### Original worker economy, civilian exploration and build admission (18 November 2026)

The scripted-player economy now uses recovered civilian quotas, gatherer allocation and persistent remembered-resource selection. Eighteen original quota controls,26 allocation controls, eight unmet-resource ranking controls,18 depot-distance controls and35 resource-selection controls establish rounding, insertion order, zone preference, distance scoring, cooldowns and first-tie behavior. Fourteen hunter controls establish the nearby eligible-worker count. Native visibility/ownership admission, geometry, route acceptance, task fields and the two-second economy cadence remain explicit adapters; the fallback desktop economy is unchanged.

Civilian explorers now send the original negative705 request through local information-grid search. Successful local selection writes concrete actor coordinates, as verified by41cfd0; completion then forwards the AI notification rather than silently repeating the same local search. Failed all-water searches preserve the original waiting parent. Native production checks cover queued requests, pause, movement, registry deduplication and concrete completion.

Build admission now consumes the original per-evaluation attempt latch before availability/cost failures; excluded prototypes and subsequent facts follow nine actual controls. Fourteen additional controls distinguish can-build from can-build-with-escrow. Shared unit lookup resolves numeric IDs and PER aliases before name matching. The original deferred BuildAI request, placement grid and construction acknowledgement are still unported: native foundation creation remains an explicit limitation.

The full local ASan/UBSan regression passed in original-economy-admission-local.log, including escrow boundaries, independent owner latches, allocation, real resource gathering and civilian exploration. The correctly contextualized Empire personality compiles to690 rules. Complete original-personality Arid matches are being evaluated separately; these bounded controls do not certify full-game equivalence.

### Constructor-driven information revisit (18 November 2026)

The scenario startup path retains the nested InfoAI constructor timestamp while preserving the existing ambient CRT stream. Player/script replacement carries that metadata forward. Nine executed585ba8 controls establish unsigned elapsed time, strict greater-than120000ms, the float0.05 threshold (exact5% qualifies), and timestamp updates even when coverage rejects the sweep. A future constructor timestamp can therefore normalize on the first time-zero callback.

Loaded player callbacks now admit first-observation information and the periodic hidden-cell revisit before tactical scheduling, after PER evaluation. Native shared visibility remains the documented provider adapter. RMS enters after player construction, so absent constructor context stays explicitly unknown rather than deriving a false timestamp from the map seed; the bounded explicit session-seed replay below now supplies this context for2–8 original-civilization players. Constructor RNG, pause and real scenario callback checks accompany the pure goldens.

### Economic lifecycle, delivery and prefab access (18 November 2026)

Twenty-one executed5a8670 controls now drive gatherer preservation, incomplete-batch retries, loaded idle workers, ranked reassignment and the final any-resource attempt. The explicit resource branch retries five candidates; the any-resource branch visits allocation order once per bucket with its different cooldown. Native task/priority and path providers remain adapters. Resource admission follows588340 (class3 included, class5 excluded); selector eligibility is a separate broader table.

Thirty-one original controls establish depot-event bucket order, refresh semantics and duplicate observations. Owned registry mutation precedes refresh; removal deliberately differs from admission for some depot IDs. Unsupported native region mappings retain dirty buckets for retry. Re-observation keeps stored coordinates, use counters and invalid flags. Food-only periodic refresh uses the retained third nested constructor draw (three full-prefix and eight scalar controls); RMS constructor metadata remains unknown unless the bounded explicit session-seed context described below is supplied. Native polling cadence still substitutes for original event timing.

Ordinary gather delivery40585d credits raw fractional cargo to the player, then405869 truncates the separate AI batch notification before clearing cargo. Seven executed delivery controls distinguish this from action149, which rounds before credit. Native depositAt now sends that ordinary-gather notification; it does not universally round deliveries. Seven original worker-record controls cover IDs, resource matching, final slots and integer wrapping. Legacy native stashed cargo remains outside this original batch callback.

Prefab placement uses the original category10 scoring grid and X-major scan:36 complete original-grid fingerprints cover resources, terrain, owned structures, known structures and combined stages; candidate tests cover ties/RNG, footprints and rejection. The Command Center's protected access rectangle is restored, and existing housing contributes the original clustering score. Known-building hostility uses recorded ownership. SN74/SN168 defaults and the initial placement draw are verified. Native occupancy/range/placement validation and exhaustive scheduling remain adapters; attack rectangles, planned walls, failed-site reservations and other building categories remain incomplete. Unsupported contexts retain the documented native placement fallback; a supported no-site result does not.

Category11/13 resource-depot scoring is now covered by standalone original controls, including the expanded scan footprint and status1 planned-position proximity penalty. Status1 is populated by owned-building registration and consumed preset plans; it is not a synonym for a failed location. These pure helpers are not yet connected to Game placement because the native hard-rejection list does not represent that persistent status registry. The existing resource-aware radial policy remains an explicit native adapter.


Two independent native movement bugs were also fixed: every route now initializes its progress baseline, and avoidance cooldown expires during walking/sliding as well as blocking. The old stall counter could accumulate during ordinary motion, so its former520-second value is not evidence of a stationary unit. Crowd/path fidelity still needs complete-match comparison.

All36 algorithm suites passed in economy-lifecycle-algorithms.log; expanded prefab-grid tests were rerun after the known-building stage. The full local ASan/UBSan regression passed in economy-prefab-local.log, covering real loaded-worker retries, depot addition/removal, actual delivery credit, movement/pause, and PER-created prefab clearance. Complete original-personality match validation remains separate.

### Preserve mobile obstacles through native detours (18 November 2026)

A minimal native reproduction showed local avoidance constructing a route around a worker, then its static-only smoothing replacing that route with a segment directly through the blocker. The same swept mobile-clearance predicate now protects search edges, smoothing and route rejoining. Three directional production fixtures verify clearance and actual arrival; the full local sanitizer regression passed in dynamic-detour-local.log. This fixes the native path adapter, not original pathfinder parity. A matched600-second pre-fix diagnostic separately confirmed the earlier progress/cooldown fixes (2257 route samples, no zero baselines, four observed cooldown expirations while moving); actual crowd dwell remains a different measurement.

### 2026-11-18: PER unit families and local detours

Original DAT line names now enter PER as signed line indices. Executed original
registration, first/last-enabled selection and count controls establish the
line identity: affordability uses the last enabled member, training queues the
first, and family counts include all members. Total counts also include pending
training, matching the original training-action counter lifecycle. Fourteen
algorithm controls and real PER training/count assertions pass with ASan/UBSan.
Native physical-ID counters still approximate original copy-ID normalization;
this does not establish every cross-line alias or production timing as exact.

The local detour smoother preserves mobile clearance within its search window.
A second mobile obstacle beyond that window no longer rejects an otherwise valid
local bypass. Regression coverage requires actual arrival past both obstacles.
The combined action, economy, military, visibility and simulation checks pass.
These are bounded checks, not a claim of complete original-AI match parity.

### 2026-11-18: queued construction and food availability

Ordinary AI build requests now remain pending through construction, preventing a
second request for the same prototype. The recovered request selector rotates
candidates and retains its original attempt/cooldown rules. Native scheduler
admission queues a world command; only execution validates, charges stock and
creates the foundation. Completion acknowledges the request. Explicit UI
cancellation refunds the unfinished fraction and makes the request retryable.
Script reloads preserve request identity; tactical-pass reservations now expire
so workers can build again. Production tests cover these paths with sanitizers.
Generic enemy destruction does not receive an invented cancellation/refund:
its complete original pending-request recovery remains unresolved. Non-prefab
placement and path-service callbacks still use documented native adapters.

Garrisoning no longer removes units from AI family/type counts. Five bounded
original garrison controls preserve the current and total counters; the native
production test checks both family and individual-unit counts through entry
and exit. Other hidden-object counter admission is still separate.

The original `sheep-and-forage-too-far` predicate now examines remembered food
records, retained depot distance, cooldown/invalid flags and containment. It
never discovers unseen food. Nineteen original controls and a production
processor-add/remove test pass. This alone does not certify the complete farming
policy or a full original-script victory.

### 2026-11-18: farming gates and complete native matches

`idle-farm-count` now preserves the original signed current-farm minus total-
farmer counter arithmetic, including negative values. Ordinary farm50 and worker
roles259/214 are identified directly in DAT; native persistent job roles supply
the normal gameplay adapter. Hypothetical queued farmer variants and the entire
original counter lifecycle are not covered. Forty-eight original comparisons
and real PER farm/worker/Stop checks pass.

`dropsite-min-distance` reads the existing cached metric without an extra world
scan or geometry refresh. Original controls establish all four resource IDs,
empty-cache -1, invalid numeric resource0 and six signed comparisons (504 cases).
Production tests cover exact distinct distances and retained cache after sight
loss. The combined sanitizer regression passes with both new facts.

At commit7ebab82 the fallback opponent wins the custom match in861.6s (Explored)
and862.0s (Standard). A normal-cost scripted player wins Conquest in2209.0s after
the test driver searches the whole64-tile map rather than only the enemy base
perimeter; it does not read hidden survivor positions. RMS session-finalization,
starting resource/age and fog/Conquest checks also pass. These completed matches
use the fallback opponent, not a certified full original RandomGame personality.

### 2026-11-18: ordinary military-group admission

The original ordinary group reconciliation now replaces exploration-only
admission: ordered empty-group cleanup, exploration quotas/trimming, normal
attack quotas, randomized capped group size, and protected attack-now groups.
Sixteen original-executable goldens and production PER checks pass with the
combined sanitizer regression. Removing a group does not issue a Stop command.
Fresh original defaults keep the normal attack-group quota at zero; this change
does not force RandomGame to attack earlier than its script allows. The native
admission cadence and separate type112 pool remain explicit gaps.

### 2026-11-18: military population and defenders

Player predicates now share the original ordered any/every selector callback.
`players-military-population` preserves that selector/cache behavior and has no
fog gate, as in the original. The original value is truncated resource40;
native resource40 currently has startup-only credits, so the running gameplay
adapter deliberately uses the existing military-population classification.
Full original resource admission/removal remains separate. Direct Gaia is valid;
invalid numeric slots compare false and remain false under any comparison.

`defend-soldier-count` subtracts current type100 group membership from the soldier
registry, without clamping and without subtracting exploration groups. The186
existing player controls,144 population controls and42 defender controls pass.
Production tests cover hidden enemy population, any/every caches, garrison,
death, actual group membership, Gaia and invalid-slot negation. The combined
sanitizer suite passes.

### 2026-11-18: remembered building counts

`players-building-type-count` now distinguishes live self/mutual-allied counts
from hostile remembered category counts; `cc-players-building-type-count` uses
live counts. Both retain original any/every selectors and building-line expansion.
Original controls cover 480 direct comparisons, 144 selector comparisons, 24 line
cases and 96 Gaia/unsafe-operand cases. Unsupported negative prototype memory
reads remain Unknown rather than becoming true under `not`.

The remembered cache credits first observation and preserves the original
type-change/owner-change arithmetic. It rebuilds only after unsigned elapsed time
exceeds five minutes, considering observations from the last twenty minutes.
That original rebuild reads current objects through retained IDs, even outside
sight; it does not discover unknown objects. Missing IDs disappear at rebuild,
not through an invented immediate death decrement. Original update, removal,
refresh and timer controls support these boundaries, including signed overflow
in the first constructor timer draw. Retaining that draw adds no RNG consumption.

Production sanitizer tests pass for discovery without a military group, hidden
destruction, ordinary/CC differences, Gaia and script reload. Native observation
order/cadence and physical per-prototype counts remain adapters. The verified
owned-removal bookkeeping helper is not a general death callback. RMS startup
without explicit constructor context leaves its periodic cache timer absent,
although observed admissions work. The bounded two-Empire session-seed replay
described below now supplies that context. Scenario startup retains the known epoch;
script reload preserves both memory and timer. These tests do not establish full
RandomGame or whole-match parity.

### 2026-11-18: CC unit-count predicates

`cc-players-unit-type-count` now shares the original ordered player selectors.
Operand83 uses the worker aggregate; other prototypes use signed completed
counts, and only unit lines10–42 expand. It has no fog gate and does not include
pending training. The original fact performs no extra master/copy-ID lookup.
Controls cover216 direct cases,144 selector cases and24 line cases, including
the distinction between direct83 and83 inside a line. Unsafe negative operands
remain Unknown under negation.

The focused production sanitizer test passes with hidden male/female/farmer
workers, mixed line upgrades, Gaia, a real queued worker, actual garrison and
death. It supplies normal prefab capacity so training is genuinely admitted.
Physical actors and persistent job roles remain the native counter adapter;
these checks do not establish the complete original counter lifecycle.

### 2026-11-18: farm placement and military exploration fallback

The shared placement grid now supports farm50 as well as prefab70. Nine original
full-grid controls cover farm influence around Command Centers, food depots and
existing farms, including the original float32-third rectangle boundary. Resource,
terrain, known-building and candidate-scan stages reuse the recovered algorithms;
native occupancy, pathability and unsupported attack/wall contexts remain adapters.
The production PER test creates a farm, completes it and gathers its food.

That test exposed a native path bug beside a neighboring building: the nearest
interaction edge was blocked while another edge point was reachable. The shared
final-segment fallback now checks alternative existing perimeter points without
widening work range. Idle crowd yielding also rejects occupied side-step endpoints;
two production fixtures verify blocked sides, the free alternative and arrival.
These repairs improve the native path adapter; they do not establish original
pathfinder equivalence.

Military exploration now uses the same original initial dispatcher as civilian
exploration, with the civilian flag disabled. Exhausted tactical searches still
queue negative705, allowing actor-local unexplored-tile search. A production
anchorless scout test verifies a concrete destination, actual movement and no
civilian bookkeeping. Original class50 attack-pool admission also now respects
Easy/Easiest exclusion, with Moderate/Easy/Easiest production checks. The combined
ASan/UBSan gameplay regression and asset-independent algorithm suite pass.

### 2026-11-18: normalized prototype counters after upgrades

Four bounded original binary controls execute `4c2a70`, `4c4240` and `4c4350`: upgrading physical prototype10 from copy10 to copy11 transfers total3/current2 to counter11, and subsequent removal of physical10 decrements counter11. Interface kinds2,10 and11 retain counter10 instead. The fixture supplies empty actor lists and models only the master-copy callback's copyId transfer, independently established by the original `48d390` implementation; it is not an end-to-end object lifecycle test. Controls and limitations are retained locally in `prototype-counter-migration-controls-2026-11-18.{py,json}` and the accompanying findings file.

The native shared counter projection now resolves the effective master, applies the original interface-kind/copyId and building stack identity rules, and retains signed16 counter interpretation. Current/total PER counts, unit-line sums, live CC count facts and idle-farm counts use this common identity without changing physical actor IDs. Garrisoned actors remain counted; queued training contributes only to total counters. Direct CC operand83 retains the worker-class aggregate, while83 occurring within a unit line remains an individual prototype counter.

This closes the ordinary upgraded-tier mismatch where an actor remained counted under its old physical ID. It does not establish complete incremental counter parity: native actor/job-role and queued-production state still supplies admission/removal history, and original migration moves only positive stored counters. Overflow history, unusual aliasing and unported lifecycle callbacks can therefore differ from a reconstructed count. Added tests cover the four mode identities, missing masters, signedword boundaries and a native research/production-PER upgrade fixture; test execution results are recorded separately from this original-binary evidence.

### 2026-11-18: separate session seed and original constructor epochs

A bounded original execution now runs `61e007` through `61e119`: fresh map
allocation, Gaia's 1590 master clones and research initialization, human owner 1,
shared PER registration and every computer constructor through its return and
outer RNG restore. All game functions execute; the harness supplies CRT
allocation and debug-clock boundaries. Each civilization uses all 1446 actual
masters, its resources and research effects; graphic frame-count reads use
original DAT values with access guards. Fresh-process controls cover 3–8 Empire
players, all eight civilizations in ascending and reversed owner order, and
session seeds 1, 2 and 12345. The nested InfoAI constructor consumes four draws,
then `5cde79` restores the saved outer draw before the owner timer advances it.
Each computer therefore repeats the same shared constructor transition.

Local evidence: `rms-session-two-empire-prefix-2026-11-18`,
`rms-session-multi-empire-constructor-2026-11-18.json` and
`rms-session-mixed-constructor-controls-2026-11-18.json`.

`RmsSessionOptions::sessionSeed` is an explicit **separate game/session seed**.
The map seed alone cannot recover these earlier constructor values: original
startup creates players before independently reseeding RMS generation. Supported
context is a fresh 2–8-player session with original CC civilizations 1–8, human
slot 1, computer slots 2..N and the normal controller/shared-PER path. Unsupported
contexts and the original random-selection sentinel `UINT32_MAX` are rejected
before mutation; omitted seeds leave epochs unknown for every computer.
Native Arid deliberately chooses the same numeric value for its two independent
seed inputs. This choice does not infer a Windows session seed from its map seed.

| Session seed (owner2) | Known-category timer | Revisit timer | Food timer |
| --- | ---: | ---: | ---: |
|1|4294943043|5612|4995|
|2|9398|18739|5752|
|12345|3199|35981|4685|

The large first value is original signed multiplication overflow followed by
signed division, retained as an unsigned timestamp. Replay uses a local RNG
stream, installs metadata before native RMS prepasses, and preserves it through
AI-state installation, match activation and script reload. Production checks
cover all seven computer-owner goldens for three seeds, mixed-civilization
3–8-player installation, unchanged map RNG/checkpoint, absence without context,
no invented human InfoAI epoch and atomic rejection of unsupported contexts.
Native AI/prepass callback cadence remains an adapter; this closes the stated
constructor prefix, not arbitrary startup configurations or whole-engine parity.

The normalized-counter pure checks and asset-backed native research/CC fact fixture passed the combined AddressSanitizer run. Six additional original building-counter controls then verified stack substitution, missing stack masters and head/annex suppression. They exposed an ordering distinction: suppression uses the pre-stack master's head/annex fields, while the counted prototype and class use the stack target. The added regression captures this distinction explicitly; its helper correction requires the subsequent test run.

### 2026-11-18: completed original-personality matches and delivery traffic

At33f4fc7, packaged RandomGame.per completes native Arid/Tiny Conquest against an
idle player for seeds1 and2 in3135.793s and5382.718s respectively. Both use ordinary
RMS starting resources, normal training/combat and no grants, teleports or direct
damage. The earlier pre-scout-fix seed2 run took10245.482s; seed1 did not finish
within12000s. These are native original-personality results, not seed-matched
Windows whole games or proof of balanced pacing. The new `--original-ai` test
mode retains four selected Arid seeds as a repeatable acceptance check.

The slow seed2 exposed full nova cargo trapped between two processing centers.
A deterministic five-carrier fixture initially delivered10/50 units in90s.
After local avoidance fails, the shared interaction adapter can now route to a
specific free perimeter point instead of reselecting the same crowded entrance.
Point paths also complete a partial tile route only when a swept, statically clear
segment reaches the exact fractional destination. No work range is enlarged.

The combined ASan/UBSan suite now passes the90-second50/50 delivery fixture,
its paused-credit and surviving-worker assertions, a separate ordinary fractional
point destination, farm-corner gathering, crowd yielding, normalized prototype
counts and explicit RMS constructor metadata. Loaded cargo is an explicit local
fixture; the full original-personality matches above use normal gameplay only.

Sixteen additional original `57e520`/`57e690` predicate controls distinguish own current/total worker counters: only direct operand83 reads the worker aggregate (`+1d2c`/`+fe4`); female293 and farmer259/214 read their individual prototype counters. The native PER operand adapter now uses this exact83 exception, while internal fallback policy counting remains unchanged. Production PER fixtures check both current and total role counts, including a pending male worker that changes only the aggregate total. Evidence: local `own-worker-count-fact-controls-2026-11-18.{py,json}`; authored counters test fact dispatch, not new lifecycle behavior.


### 2026-11-18: correct counter interface-field mapping after real age-up

The full original-personality match exposed a native field-mapping error: real
Tech Level2 research copies upgraded building copyIds while retaining physical
IDs. The counter exception reads original master byte`+9f`, which the executed
master loader maps from serialized record offset85 (call`48c46e`). The preceding
reads map offsets81–84 to`+9b`–`+9e`. Native DAT fields in that order are blast
defense, combat level, interaction mode, minimap mode and interface kind; therefore
`+9f` is `interfaceKind`, not `interactionMode`. The original counter controls
remain valid; the earlier native mapping and terminology were incorrect.

For real upgraded Empire buildings109/68/562, interface kind2 preserves their
counter identity despite copyIds71/129/563; trooper center87 uses interface
kind10 and copyId10. Interaction mode3 had incorrectly
redirected those counters, hiding existing buildings from PER and provoking
repeated food-processor construction and blocked age advancement. The shared
helper now uses interface kind. Pure tests deliberately distinguish the two
fields; a regression applies the installed Tech Level2 effect and checks current,
total and production PER building facts. This is a counter correction, not an AI
policy change. The pure helper, real-age-up production fixture and complete
original-personality matches pass with the corrected mapping.

### 2026-11-18: dropsite identity and remembered-resource placement adapter

The seed3 original-personality run exposed another native placement defect: at
4000 simulated seconds it had22 completed carbon processors and one foundation,
yet no completed prerequisite for Tech Level3's hidden two-building gate. Counts
were correct. The original carbon script legitimately requests another processor
while its cached dropsite distance exceeds5; native placement classified depots
through English name substrings, which did not recognize the real upgraded
`BLDG-DROPTIMBER2` master. It repeatedly placed processors around the Command
Center instead of the resources.

The bounded native fallback now recognizes original stable depot identities
68/562/323/584 and uses the existing recovered class/depot compatibility. It
considers only admitted resource records, using their retained byte coordinates
and invalidation status. Resolving a known record supplies prototype class only;
hidden live position, amount, activity and HP do not choose the anchor. The
nearest-anchor and radial placement policy remains explicitly native, pending
integration of the full original category-specific scoring controller.

Eight focused AddressSanitizer cases pass: all four depots before/after the
installed age-up, production PER through the construction queue, hidden remembered
resources moved and depleted independently, and a closer never-observed decoy.
The foundation remains near the remembered compatible resource. These are native
regression checks, not full original placement equivalence.

### 2026-11-18: refresh authored terrain fixtures against full original RMS

The Water/Forest21 and Forest21/forage12 fixtures originally executed object
placement on native-authored geometry. Their terrain references predated the
recovered shallow-water flat-terrain default. A private reversal of that default
reproduced the old references exactly; production retains the original rule.
Six fresh full-original RMS controls now independently establish the replacement
references: two seeds for Water/Forest21, and the same seeds with/without Nerfs
for forage12. Current native terrain, elevation, slopes, RNG and ordered object
poses agree. The refreshed fixtures also retain resource helper-row endpoints,
eligibility checks and explicit conversion of ordinary sprite time to excess
initial hold. Focused ASan/UBSan checks pass. Old references and original replay
outputs remain in local research; these are new original oracles, not expected
values copied from native output.

The general resource controller also supports omitted ore grouping radius3.
The integration test now compares omitted and explicit3 and distinguishes them
from retained radius2 references. This is a parser/controller consistency check;
it does not claim another original-executable golden. Restricted low-level
radius2 checks remain intact.


### 2026-11-18: persistent planned positions and carbon/ore placement

Normal carbon562/category11 and ore584/category13 requests now use the recovered
scoring grid and exhaustive candidate scan, alongside farm50 and prefab70.
Resource influence, owned-building penalties, distance adjustment and same-type
planned-position penalties follow the executed original controls. SN86 supplies
the depot search radius (default25); the first owned Command Center supplies the
normal search origin, with the original civilian fallback. Food68 and nova323
still use the documented native radial adapter.

The original InfoAI planned-position registry is now persistent gameplay state,
not a list reconstructed from current buildings. It starts with200 ordered slots,
reuses empty slots and doubles capacity. Shared object admission and ownership
changes insert status1 for original classes6–10/18. Completion and ordinary death
retain history. PER reload and RMS/scenario computer-state installation preserve
it; a new world resets it. Execution feedback updates existing entries only;
selected-worker reachability failure can separately insert status2. The first
status0 preset is consumed before fresh placement RNG.

Focused ASan/UBSan production checks pass for admission, actual completion,
destruction, ownership transfer, reload, session reset, presets, unreachable
selected builders and UI cancellation. Normal PER-to-foundation tests cover
carbon and ore before/after real age-up, previously observed hidden stationary
resources and a closer never-observed decoy. The existing fallback tests retain
moved/depleted remembered-resource cases by explicitly selecting an unsupported
wall context. Original grid resource geometry resolves admitted IDs as the
original does; it does not discover unseen actors.

Boundaries remain explicit: native occupancy and final-center validation supply
original path-map/master callbacks; ordinary builder reachability is conservative
native path completion, not the original zone/transport path service. Timed scan
continuation, event rectangles and wall planning remain unsupported. These
connected stages do not establish full original placement or whole-match parity.
Local evidence includes `build-placement-position-registry-controls-2026-11-18`,
`build-placement-registration-removal-controls-2026-11-18` and
`build-placement-reachability-outcome-controls-2026-11-18`. Validation logs are
`planned-registry-check.log`, `planned-grid-local.log` and
`planned-grid-algorithms.log` in the external build directory.

### Food and nova placement stage controls

Original category1 (nova depot323) and category2 (food depots68/319) now have
independently checked pure scoring stages. The added340 golden checks cover
resource classes0–64, clipped/disabled resources, terrain masks, owned buildings,
scan order and planned-position/distance penalties. Prior farm8, prefab10,
carbon11 and ore13 checks still pass under ASan/UBSan.

The categories are not interchangeable. Nova attracts class29 with cumulative
16/8/4 preference rings. Food uses different forage, fish and animal weights;
animal classes4/5/60 receive their preference only when the signed original
prototype68 counter is positive (`58bd58`, owner+`1038+68*2`). The pure helper's
new final `hasCompletedFoodDepot` argument defaults to false, preserving prior
callers; its Game provider must use the normalized completed-prototype counter,
not mere presence of any food-dropoff building. Food ignores the water-terrain
penalty used by other supported categories while retaining obstruction masks.
Food search bounds use SN87/default100 and inner4; nova uses SN86/default25 and
inner7. Bounds clip to the map even when the configured radius exceeds its size.

Nova's SN165/SN166 and remembered depot distances write search-continuation
metadata, but do not affect the complete resource-stage scoring grid:24 original
input permutations verified that distinction. Fresh stateless integration does
not therefore need an invented distance provider; timed search resumption still
requires preserving the original continuation state. Existing native occupancy,
master validation, counter projection and ordinary reachability limitations
remain unchanged. Pure-stage coverage alone is not a full-session parity claim.

Local evidence: `build-placement-food-nova-controls-2026-11-18`,
`build-placement-food-nova-class-audit-2026-11-18`,
`build-placement-food-nova-terrain-controls-2026-11-18`, and
`build-placement-food-nova-penalty-controls-2026-11-18` in the Windows-reference
research directory. Executable checks are in `ai_resource_build_placement_test`.


The Game integration now uses these stages for all four normal depot types,
including the SN87 radius exceeding a64-tile map and the actual completed68
counter. Eight production cases pass before/after real age-up with known hidden
resources and unseen decoys. A real class4 animal fixture verifies that a68
foundation leaves attraction disabled, then actual completion enables it.
The full supported sanitizer test command and 41 algorithm suites pass. Four
normal-startup original-personality Arid Conquest games also finish: seeds1–4 at
3349.388,2529.528,4567.449 and2682.683 simulated seconds. These are native victories
against an idle human, not seed-matched Windows matches. Logs and hashes remain
in `native-original-ai-all-depot-grids-2026-11-18.json` locally.

Long-match logs now expose encountered unsupported PER operations: difficulty
parameters, taunts/chat, commodity buying/selling, wall/gate affordability,
town-under-attack and enemy-captured-holocrons. A completed game therefore must
not be presented as complete original personality support. Additional original
controls show the town fact needs persistent attacker/victim lifetime; the
holocron fact remembers all-holocrons-control events114/115, not arbitrary carried
objects. These remain unsupported rather than being replaced by guessed values.

### Fresh Arid seeds and worker animation rounding (2026-11-18)

Three additional full original `4df9b0` controls cover packaged Arid 54201,
Tiny 120, two Empire players, fixed positions and default resources. Seeds 2/3/4
produce respectively 2038/1969/2064 live objects and final CRT states
4135318061/1588487930/2581643513. Every ordered object ID, owner, prototype,
facet and XY coordinate matches native, as does every terrain, elevation and
slope byte. The existing real Tatooine asset captures supply predator 1251,
which seed 2 selects; no new synthetic factory provider was needed.

This batch exposed an independent worker animation rounding defect: seed 2
worker 293 stored an excess idle delay 0.3925905227661133 instead of the
original 0.392590045928955078125. Original `423c73..423cab` retains elapsed
precision until subtracting the last-frame time, then stores the hold float.
The shared RMS worker path now preserves that order; RNG, placement and frame
selection are unchanged. `rmsAridFreshChecks` verifies the independent map
hashes and the exact timer after native Game import. Build/test outcomes are
reported separately; this section records evidence and implementation scope.

The original controls retain explicit x87 CW037f and modeled allocation/IO/time
boundaries. They establish the stated generation outputs, not complete Windows
session equivalence or every object property. Private evidence is retained in
`rms-arid-fresh-comparison-2026-11-18.json` and
`rms-arid-fresh-findings-2026-11-18.md` in the local research directory.

### Siege overlap route geometry (2026-11-18)

A production-asset regression reproduced a heavy siege unit sliding indefinitely
inside a Command Center footprint: route smoothing ignored footprints containing
the route start, while movement rejected steps into their deeper interior. The
shared swept-footprint test now rejects increased penetration while allowing
outward and tangential escape. This corrects the native path adapter; it does not
claim to reproduce the original pathfinder. Three orientations reach the far side
of the building, and direct geometry checks reject routes through opposite shallow
edges/corners. Focused military, movement, crowd and delivery regressions pass
under ASan/UBSan in `siege-retention-check.log`. The long-match actor2477 remains
a separate replay comparison. Local original evidence and reproducer details:
`siege-overlap-movement-findings-2026-11-18.md`.

### Retained military target after casualties (2026-11-18)

Ten executed original controls distinguish member removal from idle-group path
revalidation. `59ad00`/`5ad360` compact membership and remove empty groups; surviving
groups preserve their target even when only anti-air units remain. `5a31c0` checks
a route when flag bit0 is set: result zero resets without Stop, and any nonzero
result reissues the group order. The native controller now performs that omitted
branch, preserving ordinary target-validation order. It uses the existing native
region/path and formation providers; unresolved same-region path failures remain
unsupported. Pure tests and actual-asset idle-member redispatch/disconnected-target
regressions pass with ASan/UBSan. This does not invent capability-based target
resetting or claim full original path/formation parity. Evidence:
`tactical-retained-target-casualty-findings-2026-11-18.md`; native test log:
`siege-retention-check.log`.

### Coupled siege waypoint recovery (2026-11-18)

The bounded replay captured actor2477 at5193 seconds oscillating against ground
unit2461 (prototype993), not a building. Both retained a nearby waypoint; repeated
yielding kept blockedTime at zero, bypassing the existing detour branch. The
captured two-unit state reproduces this without a full match. After sustained
stall, a blocked sidestep that also fails to approach its next waypoint now uses
the existing local detour planner. Useful waypoint progress is left alone, and
the final command/destination is retained. The restored-route regression now
makes progress within30 seconds and arrives within120; focused ASan/UBSan
military/movement/crowd/delivery tests pass. This is a shared native movement
adapter repair, not exact original pathfinder parity or a completed replay of the
whole duel. Exact captures: `siege-dynamic-coupled-movement-findings-2026-11-18.md`;
validation: `siege-retention-check.log`.

### Jedi group admission and ground combat (2026-11-18)

The original all-class50 branch calls the first actor's conversion predicate with
ignoreCharge1, then still applies the world-mode worker exclusion. Executed
predicate controls cover311 eligibility combinations and6,408 source-form
comparisons; seven complete group-filter controls confirm the call ordering.
Padawan180 fails sourcevirtual30, whereas a Master can admit ordinary ground
troops. Native groups now run those gates instead of skipping every Jedi group: a
rejected Padawan target enters existing targetless search, and Master115 reaches
the queued attack and damages a troop in the production gameplay regression.
Pause still retains both orders. Actual task-selector controls establish generic
opcode2 uses melee7 for ordinary ground targets, with104 fallback for excluded
air targets; this is not permission to substitute melee for all conversions.

The shared metric helper also implements the executed592430 HP-times0.1 fallback,
including threat-side HP and mixed damage. The runtime explicitly defers cases
that need live charge/conversion-action state rather than assuming eligibility.
Focused ASan/UBSan gameplay and strict-warning pure tests pass in
`siege-jedi-check.log` and `jedi-group-controls-test`. Full conversion pulse/roll
and private-master ownership research is retained locally as prepared code and
controls, not enabled or added as unused state to every live object. Boundaries
and addresses: `jedi-dispatch-action-findings-2026-11-18.md`,
`mobile-conversion-owner-findings-2026-11-18.md`, and
`jedi-target-metric-expanded-controls-2026-11-18.json`.

### Failed yielding and the unresolved crowded depot (2026-11-18)

The latest four-seed original-personality sweep exposed a seed3 food stall.
Two farmers retain cargo behind opposing traffic in a narrow Command Center
approach. With no active farms, the original signed idle-farm-count is −2;
its exact-zero farm rule therefore remains unsatisfied. The native economy
must recover delivery rather than clamp this fact or grant resources.

A reduced captured crowd reproduces a separate shared movement error: failed
higher-ID yielding unconditionally clamps blockedTime below the detour threshold.
The clamp now applies only when yielding actually moves the unit. The regression
checks that recovery is attempted; it deliberately does not claim delivery or
queue clearance. The full captured queue still stalls with this correction.

Original4a47b0 inspection confirms path timestamp versus actor virtual30c,
path-record exclusions, and a half-second delay of higher-ID colliders before
parent-path replanning. Troop vtable663110 resolves30c to408bf0 (actor+124),
310 to4a3f10 (wrapper+28 delay), and314 to4b76a0 (actor+10 ID). The remaining
registration, timestamp-write and path-record lifecycle must be closed together;
copying only a stationary-unit exception into native static-only planning would
not reproduce the original service. Evidence is retained locally in
crowd-path-4a47b0-ghidra-2026-11-18.json and
crowd-blocker-lifecycle-findings-2026-11-18.md. No new live Windows parity claim.

The corrected build passes the complete ASan/UBSan gameplay suite and four fresh
original-personality Arid games: seeds1–4 win at5032.333/2355.933/5229.500/2530.467
seconds, with1673/2107/1026/1272 landed attacks. This prevents the previously
observed seed3 failure in a fresh game; it does not resolve the captured jam.
Desktop smoke passes menu/setup/pause/restart/resign/render/effects/music/EOF.
Logs use failed-yield-final prefixes in the external build directory.

Fifteen executed original movement-tail controls also verify actor+124 timestamp
updates and retained xyz copies only when a coordinate changes by strictly more
than the original tolerance1.0000000116860974e-7. The bounded tail uses synthetic
actor/owner/world storage, not the full path world; results are retained in
crowd-timestamp-tail-controls-2026-11-18.json.

The final two-sided native stress replay also completes: owner1 wins at7791.333
seconds with13753 landed attacks (failed-yield-final-duel.log). This attaches
the original personality to the normally human owner and is not a retail
two-computer lobby or a Windows whole-match parity claim. The earlier b80d770
replay won at6394.934; the final result supersedes it for the shipped build.


### Dense depot delivery and Jedi conversion (2026-11-18)

The captured native depot regression now deposits all ten loads through ordinary
worker movement/drop-off: 8.724384 food and 80 carbon within 240 simulated seconds.
Every movement segment passes static-clearance checks. The exact private capture
finishes within120 seconds; the tracked Scenario fixture has float round-trip
coordinate differences. Sixteen executed original planner controls establish that
moving actors are excluded unless explicitly admitted as collision blockers.
Native local detours now approximate that admission, retry finer grids when the
coarse route fails or the existing stall threshold is reached, and find alternative
free destinations for already-eligible idle blockers. This is not a port of the
complete original timestamp, parent-path and exclusion-list lifecycle. No cargo,
resources, idle-farm facts or map-specific rules are changed to force progress.

Jedi conversion is now connected to gameplay: original Convert icon14 at slot13,
original cursor and Force icon50731/frame10, target selection, approach, orientation,
work animation/sound, pulse rolls, resistance, charge consumption/recovery, pause,
Stop and target cancellation. Sixteen original start controls and fifteen original
orientation controls supplement the existing conversion-roll/charge checks.
Original task104 and source/target resource attributes drive the action. Generic
orders retain melee where the original task selector chooses it; conversion-only
military targets now use the live action rather than an eligibility-only placeholder.

Successful conversion retains private source-master upgrades and HP, resets actions,
handles original resource192 destruction/resource193 friendly-target charge policy,
and records original conversion/loss/value counters. Converted worker role changes
adopt recipient role statistics with the recovered HP rule; primary-list captured
ram upgrades use the separately recovered ratio. Paid building queues refund their
old owner. Building/class53 occupants use original reverse admission and failure
policy; other mobile containers retain occupants and ownership. Native radial exits,
annex/service projections and derived projectile totals remain adapters.

Conversion500 notifications queue without HP damage or hit statistics and deliver
owner513 through shared AI attack memory on the target update. Pausing defers that
delivery. Nine original generic response controls now drive conversion retaliation: idle
human/computer targets and computer movement may respond, while human movement
orders are preserved. Specialized controller branches, exact original notification-list
scheduling and unreachable fallback remain unported. These controls execute the original Windows code in a
local bounded harness; no new live Windows comparison or whole-match1:1 claim.

Focused ASan/UBSan gameplay, ownership, threat and military checks pass in
conversion-runtime-check.log and conversion-ownership-check.log; the crowded depot
and existing dynamic-detour checks pass in dense-crowd-check.log. Research remains
local in crowd-blocker-lifecycle-findings-2026-11-18.md and the jedi/conversion
controls dated2026-11-18. The complete final ASan/UBSan suite passes at2756919, including a scripted player
victory at729.9 seconds. Final desktop smoke covers menus, rendering, effects,
streamed music and EOF. Actual conversion sound556 resolves to DRS8762
JCONA-S.wav and decodes to70818 stereo frames at44100Hz.

The movement integration's four original-personality Arid seeds at6540386 all win:
2982.867/4419.167/5134.200/2770.833 seconds with1753/1665/1094/1571 landed attacks.
That sweep predates the subsequent conversion-only presentation/retaliation fix;
its behavior is covered by the final focused and complete sanitizer tests. Logs
use conversion-crowd-final-original-ai-matrix and conversion-retaliation-final
prefixes in the external build directory. The superseded earlier full suite was
stopped deliberately when the final suite started, not counted as a passing run.

A presentation check corrected an earlier callback interpretation: state7 selects
`proceedingGraphic`, not `workingGraphic`. Actual Empire Master115 uses graphic6018
with DAT sound556; its task gathering sound is absent. The native pulse now uses
that sprite and its sound; the callback test verifies repeated audible cue requests.
Three executed null-graphic controls establish that Orient's absent moving graphic
resolves to standing. The owner+b4 callback creates invisible unit112
(`ENGINE-SHOWATTAC`), not a sound or visible effect. That separate marker registry
and exact frame-specific audio scheduling remain unported; no sound112 is fabricated.
The original controls' callback labels and local correction ledger were updated.


The additional two-sided native stress run at6540386 does **not** pass its victory
criterion: it reaches12000.001 seconds with6549 landed attacks and no winner.
Both Command Centers remain intact. At9000 and the final capture, owner1's surviving
anti-air702 group retains enemy Troop Center87 while native command dispatch skips
its ineligible members; owner2 also has congested artillery/ram routes. The original
ineligible-member fallback and group maintenance require further closure. This
supersedes the older successful duel as acceptance evidence for this movement build;
the four ordinary original-personality games and final scripted player match still
pass. The stress setup attaches PER to the normally human side and is not a retail
Windows lobby comparison. Complete diagnostic: conversion-crowd-final-duel.log.

### Anti-air group orders and siege movement (2026-11-18)

The original task loader and selector reject Troop Center class 18 for the
Empire anti-air vehicle 702 and admit aircraft using task 7. In executable
controls for group dispatch (481560), a group with no matching task calls
481860 with the target and its position. A matching attack calls 481ed0.
Galactic Genie now sends the whole group toward the target when no member has
an attack or conversion task. Mixed groups retain their eligible attack orders.
The original path descriptor and formation placement are still native adapters.

In the seed-1 two-AI replay the fallback alone increased landed hits from 6,549
to 9,878 at 12,000 simulated seconds. Neither run had a winner at that point.
The replay identified a second failure near tile (46, 30). An attack route was
statically passable, but animals beside the forest occupied the two neighboring
samples of a diagonal step. In the reduced case the soldier moved only 0.018
tiles in 90 seconds. The ram at its own observed position reproduced the pinch.

The local planner now exhausts the existing route search before admitting
additional diagonals whose entire swept segment clears static and mobile
obstacles. Allowing those diagonals unconditionally caused three carbon carriers
to remain stuck at a crowded depot. The final policy passes that ten-carrier
regression and the eight approach/convoy cases, including reversed direction
and rejection of solid building crossings. This change repairs native route
geometry. Exact original path choices around these animals remain unverified.

Filtering obstacles once per local search preserved the ordered results of all
910 measured detours. Median runtime for the dense movement fixtures fell from
4.668 to 2.558 seconds. The two-AI replay still has both Command Centers at
2,500 HP at 15,600 simulated seconds. At 9,000 seconds the Moderate script
required 30 defending soldiers. The players had 25 and 27 respectively.

### Mixed anti-air groups, base exits and the late-game economy

The attack branch after 481560 also uses group movement. In six executable
controls, 481ed0 and 551b80 separated members by weapon range and footprint
distance. A member exactly in range received the individual task callback.
Both distant members stayed in the group passed to 481860. A mixed native
group now brings distant anti-air along while its ground-capable members
attack. The anti-air has no ground attack target.

The seed-1 market-enabled replay exposed a separate artillery jam in a
one-tile exit. Unit 2369 stayed at (31.49, 20.11) between a Mech Factory and
Troop Center from 6,000 through 9,000 seconds. Its next waypoint was clear
of buildings, and an approaching worker blocked the passage. In the reduced
case, the four-tile detour could not find a way around either building.
After three seconds without progress, exhausting those searches now allows
one eight-tile search. A regression with the captured surrounding units
checks that the artillery leaves the base and clears the buildings on each
update. The exact original path around that worker remains unverified.

In the earlier replay, neither AI could afford its heavy mech despite owning
idle factories and more than 1,200 nova. At 9,001 seconds the unit cost 350
nova, while only 158 and 67 were available outside escrow. The packaged PER
also buys and sells at Spaceports. The native script evaluator now handles
these orders, shared prices, player transaction fees and escrow. The recovered
price functions agreed on all three commodities across 600 trades each with
x87 control word 0x037f. Transactions execute synchronously in Galactic Genie.

One AI built 35 prefabs under a population limit of 75. Original 57c950 reads
unused housing directly, including supply above the limit. Original 57dd40
subtracts used population and unused housing from the limit. Forty-eight
original executable comparisons cover ordinary, excess, negative and fractional
values. Native scripts now see those two facts separately while the playable
population remains capped. Run the optional full match with
`swgb-skirmish-test <Data> --ai-duel`. Both sides run the packaged
RandomGame personality. Player one still has the local human actor policy.

### Replacement builders after a casualty

In the two-script Arid replay, worker 2218 began shelter 2302 at 2,348 seconds
and died at 2,360. Its foundation still had 442.7 HP at both 3,000 and 6,000
seconds. The owner had 50 population and a completed unit waiting for housing.

Clone Campaigns revisits existing foundations during tactical phase 15
(59f2a6). Nine local executable controls cover a missing or present builder,
the civilian builder cap, completed sites, the class-6 worker limit, prototype
276, worker lookup and command rejection. The native pass reuses the economy
registry, builder selection and shared construction action on the surviving
foundation. A gameplay check kills the assigned builder and verifies completion
of the same object and acknowledgement of its original construction request.
The native tactical cadence, path provider and registry ordering remain
approximations. Destruction of a foundation is a separate event.

### Attack-now air groups

The original 5ae520 applies the soldier and aircraft attack percentages
independently. Its aircraft selector 5abf80 excludes transports and actors
already in a group. Type 108 uses separate readiness and planning passes
(5a1ed0 and 5a20a0) with the shared group target ranking and attack order.
Ten retail readiness controls cover full and short wings, retry, stop,
cursor resumption, budget exhaustion and skipping land groups.

Native attack-now can now send bombers and fighters as a wing. A gameplay
fixture sets soldier participation to zero, acquires an enemy Command Center,
drains the attack order, checks damage and removes a dead wing member.
The native scheduler admits air readiness after land planning. Its exact
host-time budget, ordinary air patrols and sea groups remain open.

### Seed-one two-AI Conquest outcome

On tiny Arid, seed 1, Moderate difficulty and 75 population, player 2 won at
6,653.333 simulated seconds with 10,809 landed attacks. Both sides ran the
packaged RandomGame.per. The game processed normal 30 Hz updates and detected
the result itself. The instrumentation sampled the existing match without
issuing orders. The repository’s `--ai-duel` test independently reproduced the
same winner, time and attack count. Before air-wing participation, the same seed still had both
Command Centers at 15,600 seconds.

| Simulated seconds | Player 1 population | Player 2 population | Player 1 Command Center HP |
| ---: | ---: | ---: | ---: |
| 4,200 | 59 | 67 | 2,500 |
| 4,800 | 8 | 64 | 2,357 |
| 5,400 | 4 | 59 | 0 |
| 6,600 | 0 | 63 | 0 |

The ordinary Conquest test, where the human slot stays idle, also passed its
four seeds. This comparison measures native outcomes. No complete Windows
replay with identical inputs has been verified.

### Two-computer timing controls on Windows and macOS

The standalone Windows scenario lobby retains a human in slot 1. For the
paired comparison that slot has an idle Command Center and worker, neutral
to both Empire computers in slots 2 and 3. Each engine loads the same SC1.
Difficulty is Moderate. The measured Windows scenario session seed is 30795.
Replay an imported fixture with
`swgb-skirmish-test <Data> --scenario-duel <scenario.sc1> 30795`. The result
code refers to the observer. Population and army ownership identify the
surviving computer in the combat fixtures. Times below use the simulation clock. The Windows Achievements screen rounds
to whole seconds.

| Scenario | Galactic Genie | Windows Clone Campaigns |
| --- | --- | --- |
| Five mounted troopers on a 6 × 6 land island, three against two | Player 2 won at 11.867 s with three surviving | Player 2 won at 14.161 s with two surviving |
| Same starting forces on open ground | Player 2 won at 17.467 s | Both computers still had survivors at 257 s when the run was saved and ended manually |

In the island match, Windows first showed the losing army empty at 13.368 s.
Achievements showed a 14-second victory for the red computer. On open ground
one of the green army's survivors traveled across the map. A constant
adjustment to the native attack rate cannot explain both observations. Combat
acquisition, exploration orders and victory dispatch can be compared separately
using these fixtures. The island scenario SHA-256 is
`e0740b50ca5f7c8f72972b19f2cfb40c4d391fb8971dc91f06f8d561e97045f6`.

Independent native Tiny Arid Conquest runs use the original two slots with
`swgb-skirmish-test <Data> --ai-duel <seed>`. Seed 2 ended in a player 2 win
at 6,883.434 s (11,070 landed attacks). Seed 4 ended in a player 1 win at
4,215.134 s (8,833 landed attacks).

### Seed-four Desert economic scenario

Windows generated the Tiny Desert layout with editor map seed 4. The exported
terrain, Gaia objects and two starting armies are shared by both engines.
The custom scenario puts the armies in computer slots 2 and 3, preserves
the idle observer, and declares a winner when the opponent owns zero objects.
Both armies start with one Command Center, three workers and a scout.
The SC1 SHA-256 on both hosts is
`befb0eb6b04176f5efcf0bb2681c263d5b4cbce5dcacf2a21bcb5de62aa765f1`.

| Simulated seconds | Native owned objects, P2 / P3 | Windows sample, P2 / P3 |
| ---: | ---: | ---: |
| 0 | 5 / 5 | 5 / 5 at 0.000 s |
| 5 | 6 / 14 | 6 / 14 at 5.317 s |
| 15 | 6 / 15 | 13 / 14 at 14.490 s |
| 300 | 32 / 30 | 28 / 25 at 299.884 s |
| 1,500 | 36 / 41 | 136 / 117 at 1,512.507 s |

The counts include buildings. In the last Windows sample, 55 and 44 objects
were wall segments (prototype 117). Native had zero for either player at
1,500 seconds. The independent native Arid duel also logged the unimplemented
AI fact `can-afford-complete-wall`. These measurements establish a wall-building
difference. They do not establish that walls determine the winner.

The native baseline advances at 30 explicit updates per simulated second.
On the reference PC, 1,821 consecutive Windows clock advances ranged from
75 to 90 simulated milliseconds, with a median of 76. Feeding the start of
this sample to the native island battle moved its finish to 13.073 s and left
three winners alive. The same experiment on open ground ended at 17.693 s.
This measures sensitivity to update frequency. It uses a clock sample from
the economic game, so each combat's original startup cadence is still unknown.

The original seed-four economic match first lost P2's Command Center between
3,773.792 and 3,775.317 seconds. P2's game-state byte changed from 0 to 2
between 3,773.717 and 3,788.746 s, leaving P3 as the sole active computer.
P2 still owned 101 objects at the latter sample. The observer remained in
play because the authored trigger required zero owned objects. Its manually
closed Achievements screen reads 1:04:51. That time records the observer
exit, not the competitive finish. The independent native replay cycling 915
sampled Windows step lengths lasted the full ten simulated hours without a
result. Its last sample at 35,991.569 s had 110 and 61 live objects.

### Complete Command Center raid on the same Desert terrain

Using the same seed-four economy and starting stockpiles, each side also gets
two basic rams and three mounted troopers near the opposing Command Center.
The scenario declares victory for a player when its opponent owns zero Command
Centers. Both computer players receive identical reinforcements before play.
The Windows process had session seed 30795. The capture contains 680 normal
simulation clock advances between zero and the Achievements screen.

| Event | Galactic Genie, 30 Hz | Galactic Genie, captured Windows steps | Windows Clone Campaigns |
| --- | ---: | ---: | ---: |
| Scenario result (simulated seconds) | 41.400 | 41.465 | 52.103 |
| Command Centers remaining, P2 / P3 | 1 / 0 | 1 / 0 | 0 / 0 |

Windows first lost P2's center between 50.709 and 51.023 s, then P3's
between 51.023 and 51.409 s. Achievements displayed both computers with
victory markers. The native scenario ended on the first lost center. This
run differs in target destruction order as well as result dispatch time.

To use the desktop simulation clock in the headless replay, append the
Windows clock capture path after the session seed. Each line holds the
cumulative world time in milliseconds and the step length, separated by a
comma, starting with the first advance from zero. The runner checks each
consumed row and fails if the trace runs out before a native result.

The 30 Hz seed-four economic replay also reached its ten-hour bound. It still
had 90 and 123 live owned objects, with 12,907 landed attacks. The final
attack count was already present at 32,750.002 s. In the original data,
RandomGame (resource 60037) loads resign.per (60054). On Moderate, a rule
checks elapsed time, soldiers, workers, monuments and special victory objects
before setting a resignation goal. Subsequent rules can delete owned workers
and buildings, announce resignation and resign with other objects still on
the map. The original P2 state transition is consistent with this mechanism.
The exact rule that fired in that match was not captured.

### Six-seed native Conquest sweep

Each Tiny Arid match used Moderate difficulty, 75 population, two Empire
players, the installed RandomGame personality on both sides and a ten-hour
simulation limit. Result times and attack counts are from the ordinary
two-player headless skirmish entry point.

| Map seed | Outcome | Simulated seconds | Landed attacks |
| ---: | --- | ---: | ---: |
| 1 | P2 won | 6,653.333 | 10,809 |
| 2 | P2 won | 6,883.434 | 11,070 |
| 3 | Still active at limit | 36,000.000 | 4,946 |
| 4 | P1 won | 4,215.134 | 8,833 |
| 5 | P2 won | 8,368.967 | 10,547 |
| 6 | Still active at limit | 36,000.000 | 15,069 |

Seeds 3 and 6 both returned a failing test status. Four wins in this fixed
set establish seed-dependent outcomes. No population-wide win or completion
rate follows from six consecutive seeds.

### Full seed-two economic match on Windows and macOS

Windows generated the Tiny Desert terrain with two starting locations and
map seed 2. The comparison used identical SC1 bytes on both hosts, session
seed 24592, Moderate difficulty, 75 population and one Command Center,
three workers and one scout per competing Empire. The objective was to
destroy the opposing Command Center. Slot 1 had an idle observer allied to
both computers and placed away from their bases. Slots 2 and 3 were enemies.
Windows recorded 1,027 tribute from P2 to the observer. The earlier neutral
observer fixture ended at 1,421.628 s when the observer was eliminated with
both computer centers intact and is excluded from the victory comparison.

| Execution | Winner | Scenario finish | State at the Windows finish |
| --- | --- | ---: | --- |
| Windows Clone Campaigns | P3, Captain Bradei | 3,985.095 s | P2 center destroyed, P3 center standing |
| Native, 30 Hz | P2 | 11,625.433 s | Both centers standing |
| Native desktop scheduler, captured Windows steps | Still in play at end of capture | — | Both centers standing, 99 / 92 live objects, 1,650 landed attacks |

Windows reached Achievements automatically at 1:06:25. P3 had 101 kills,
19 conversions, 12 buildings razed and no buildings lost. The instrumented
30 Hz native match and the repository replay both finished on the same frame
with 9,986 landed attacks. The 30 Hz replay took 2.92 times the Windows
duration and produced the opposite winner. The desktop-clock comparison
consumed all 53,086 observed advances through the Windows finish.

| Tech level completed | Windows P2 | Native P2, Windows clock | Windows P3 | Native P3, Windows clock |
| --- | ---: | ---: | ---: | ---: |
| 2 | 13:07 | 24:39 | 11:46 | 25:22 |
| 3 | 30:19 | 40:20 | 28:30 | 40:43 |
| 4 | — | — | 50:18 | — |

Times are minutes and seconds. Dashes mean the player had not completed the
level when Windows ended. P3's first age-up was already over 13 minutes late
on the native desktop clock. This gives economy and research scheduling a
measurable target before the decisive attack.

Local fixture `ggseedtwoallies.sc1` has SHA-256
`4f5e630aaf8d3c3695dc1fcc5decf2ce043672a7db24a28c01c344dbf4e8cffb`.
Clock trace `seed2-allied-clock.csv` has SHA-256
`d3c4110fc57be3ca0ae794624d2b9b11c6a431d422c579d78fc40538cc11d162`.

### Seed 2 opening economy on the scenario lobby clock

A fresh Windows run used the SC1 and session seed above. Read-only samples
recorded each owner's stockpile, object IDs and worker-role prototypes through
1,013 simulated seconds. Native measurements used the same SC1 and the 53,086
normal-speed increments from the earlier complete Windows capture. The new
Windows run had its own frame cadence. All times below are simulation seconds.

| Opening event | Windows P2 | Native P2 | Windows P3 | Native P3 |
| --- | ---: | ---: | ---: | ---: |
| First positive food receipt | 64.6 | 148.2 | 46.9 | 49.8 |
| First positive carbon receipt | 36.7 | 36.7 | 40.8 | 42.1 |
| First prefab adds population capacity | 23.8 | 27.7 | 23.8 | 29.5 |
| Food Processing Center foundation appears | 61.9 | 63.1 | 61.9 | 63.1 |
| Tech Level 2 purchase | 702.5 | — | 614.2 | 1,009.2 |
| Tech Level 2 completion | 802.4 | — | 714.1 | 1,109.2 |

Windows times are the first sample showing the change, with about 0.7 s
between samples. Both age purchases debited exactly 500 food. Native credit
times come from the worker deposit callback and age times from the Command
Center queue and completed research. P2 stayed at Tech Level 1 until defeat.

Three shared behaviors changed. The original AI producer search
(57b7d0 → 587510 → 596680) rejects active training, queued training and
research. Both Windows AIs bought one worker at the start. The old native
build had prepaid four per Command Center by 4.8 s. The original map-type
fact reads the lobby field through 5eedb0 and 57cae0. Its live value was
9 (Desert). Preserving that field lets the installed script turn off
civilian exploration. At 10 s, both engines assigned P2 two carbon workers
and one builder, and P3 one carbon worker, one herder and one builder.
The original symbol table (410ec0 → 552fd0) also distinguishes lowercase
resource names from uppercase goal constants. Executing its registration
routine with all entries in one hash bucket retained food=0, FOOD=2,
metal=2 and METAL=4. Native code had evaluated the food discovery fact
against the ore flag.

At 600 s Windows P2 had eight hunters, six carbon workers and one farmer.
Native P2 had seven workers targeting farms, six targeting animal carcasses
and two targeting carbon. Windows P3 had nine herders and six carbon workers.
Native P3 had four workers targeting farms, eight targeting carcasses and
three targeting carbon. The original role and native target counts describe
assigned work. They include travel. Native worker deposits through 600 s
totaled 940.0 food and 387.3 carbon for P2 and 983.2 food and 490.0 carbon
for P3. The sums of positive sampled Windows stock changes were 780 / 646
and 941 / 630 respectively. Simultaneous spending can conceal a delivery
from that Windows measure. Individual cargo-to-bank transitions also
confirmed ten-unit deliveries in both engines.

Windows P2 acquired the four Banthas at the map edge (IDs 2018–2021)
by 14.3 s. Its original builder switched to herding at 24.5 s and the new
worker joined at 25.2 s. At 29.2 s the corresponding two native workers
were targeting an Eopie (ID 2100). The native scout captured those four
Banthas between 64.9 and 66.4 s.
This separates the late first food receipt from the rate paid for a delivery.

Native P2 placed its first farm at 109.7 s. Windows P2 first placed one
at 519.6 s. For P3 the native first farm appeared at 274.9 s, and the
Windows opening capture ended before its first farm. P3’s Power Core
foundation was much closer at 207.3 s native and 208.7 s Windows.

At 605 s native P2 already held 570 food, had an idle Command Center and
still lacked the required buildings. On Windows the Troop Center foundations
appeared at 482.2 / 467.2 s for P2 / P3. Native P3 started its Troop Center
at 875.6 s. The first prefab also affected production priority. On the native
clock the first worker finished just before the prefab, and both centers
began Basic Training at 25.5 s. Windows had already gained five population
slots before the worker finished and spent 50 nova at 102.1 s.

The opening prefab positions explain part of that delay. In original map
coordinates, Windows placed them at (48, 4) and (15, 73). Native selected
(56, 13) and (23, 83). Both Windows sites also passed the native placement
validator. Each scored 240, the same as the selected site. The first native
builders reached their foundations at 7.7 / 9.5 s and completed them 20 s
later. Candidate order and the RNG state entering the tied placements remain
open comparisons.

To reproduce the captured-clock comparison, run
`swgb-skirmish-test <Data> --scenario-duel ggseedtwoallies.sc1 24592 seed2-allied-clock.csv --map-id 9`.
Omit the CSV to use the fixed 30 Hz scheduler. Each checkpoint reports the
two owners in slot order, including remaining centers, workers, stockpiles
and Tech Level 2 status.

On the captured Windows clock, P3 destroyed P2's Command Center at
3,069.720 s. The observer's result was 0, P3 retained its center and the
game counted 3,794 landed attacks. A repeat after the building-type check
produced identical checkpoint output through victory. This was 915.375 s
earlier than the Windows match that supplied the clock. In the previous
native comparison both centers were still standing at the end of that clock.

The fresh Windows match also finished with a P3 victory. Its clock froze
at 4,388.114 s (1:13:08 on the Achievements screen). P2 lost its Command
Center and P3 kept its own. The two Windows finishes on this scenario were
403.019 s apart. The native recorded-clock finish preceded both.

A third Windows opening tracked the same eight Banthas by object ID and
position. P3's four animals came within four tiles of its Command Center
by 15.8 s. P2 captured all four of its animals in the 13.5 s sample, and
all four came within four tiles of its center by 32.4 s. Each animal moved
at least seven tiles from its spawn in this opening. In the native replay
all eight stayed at their spawn coordinates for the entire 167 s probe.
The scout route and the movement order given to captured livestock can
therefore be compared independently of worker gather and deposit rates.

With fixed 30 Hz updates, P2 bought Tech Level 2 at 1,183.333 s and
finished at 1,283.367 s. P3 bought it at 1,330.000 s and finished at
1,430.033 s. At the 9,000 s checkpoint (over twice the longer Windows
match), both centers were standing with 3,605 landed attacks. The same
scenario and session seed can therefore yield different research order and
match duration under different simulation schedules.

### Bringing captured livestock home (seed 2)

Scripted computer players now route newly captured idle livestock toward the
nearest completed owned Command Center or Food Processing Center. The original
owned-resource action searches these two building types by squared center
distance and uses a strict footprint gap of more than 3 and less than 30 tiles
for a fresh order. The native implementation dispatches when ownership changes.
The worker's original child-action timing and its propagation of the order to
nearby animals are still open. A gameplay test checks the nearer food depot
and verifies that a human retains control of captured livestock.

| Event (simulation seconds) | Windows | Native before | Native after |
| --- | ---: | ---: | ---: |
| P2 last starting Bantha within four tiles of home | 32.4 | none through 167 | 87.1 |
| P3 last starting Bantha within four tiles of home | 15.8 | none through 167 | 18.3 |
| P2 first food delivery | 64.6 | 148.2 | 122.9 |
| P3 first food delivery | 46.9 | 49.8 | 42.8 |
| P2 completes Tech Level 2 | 802.4 | never reached | 865.9 |
| P3 completes Tech Level 2 | 714.1 | 1,109.2 | 1,097.2 |

The Windows movement and economy columns come from the separate opening
captures above. The native runs share the same recorded clock. The new native
age purchases occurred at 765.9 and 997.1 s. P2's first farm foundation moved
from 109.7 to 617.3 s (Windows 519.6 s). P3 still started a farm at 229.8 s
while Windows P3 had none through 1,013 s.

P2 scout 1963 starts at (38.5, 14.5) on both engines. At 3.0 s Windows
sampled it at (32.0, 13.0), and by 6.0 s it was at (34.2, 6.8). At 2.855 s
the native picker read (27, 13) as unexplored and in the current zone. It
sent the scout there from (32.1, 13.0). This identifies an early decision at
which to compare the Windows information grid, reachability and arrival
notification. The position samples alone do not identify the Windows command.

Two subsequent live Windows restarts read the four candidate cells directly.
In the second capture, at 2.929 s the scout was exactly at (32, 13). The
information byte for (27, 13) had changed from 255 to 0 and the player's
explored bit was set there. By 3.155 s the information byte for (37, 3) was
also 0, while the tile still had neither the player's visible bit nor its
explored bit. This matches the original waypoint routine reserving a cell
before the scout reaches it. The first capture showed the same sequence.
Native selected (27, 13) while it was still unexplored. The first discrepancy
to resolve is which tiles are marked explored at arrival.

The updated match still had both centers at the end of the 3,985.095 s
recording, with 2,424 attacks landed. To inspect what followed, a second run
used the original frame intervals in their recorded order, then repeated them
with cumulative timestamps. Only its first pass through the intervals is
paired with Windows.

The continuation reached Tech Level 4 at 5,159.3 s (P3) and 5,704.4 s (P2).
At 6,600 s the original script's attack-control goal was enabled for both
players. Both classified the enemy force at 30. For that classification,
attack.per's timed attack rule requires 30 defenders. P2 had 28 and no
attack group. P3 had 16 soldiers, 15 available defenders and a one-member
group targeting unit 2501 (prototype 993). Both attack timers advanced. At
10,800 s both centers still had 2,500 HP and the players had 28 and 27 idle
soldiers. Housing capacity was 75 for each.

P2 and P3 reached Tech Level 3 at 28:36 and 28:09 on the recorded clock.
The Windows match that supplied that clock recorded 30:19 and 28:30.
Windows P3 reached Tech Level 4 at 50:18. Native P3 was still at Tech Level
3 when that recording ended.

At 6,600 s the P2 PER trace showed why several reinforcements were missing.
The laser trooper, two mech lines, artillery, ram and mobile anti-air rules
already counted their requested forces. The mounted, fighter and bomber
lines had no available member. Both Mech Factories were idle and could train
prototype 500, but its 350 nova cost exceeded the 128 available outside
escrow (540 in the bank). The ordinary attack timer and the 30-soldier
threshold are present in the installed script. Unit availability, army mix
and escrow remain separate Windows comparisons.

The extended replay hit the runner's ten-hour cutoff at 36,000.066 simulated
seconds. Both centers were still standing, both populations were 48, and the
final attack counter was 5,932. The previous native build won on the captured
clock, so the improved opening exposes a full-match completion regression
on this seed. The optimized skirmish suite, full ASan/UBSan skirmish suite
and desktop render/audio smoke test passed.

### Seed 2 livestock, military production and wall plans (2026-11-19)

The original game kept a slaughtered Bantha (object 2024, prototype 833) in
Gaia's food records while workers harvested it. Its HP was zero and it still
held 72.72 food at 160 s. The native carcass uses graphics prototype 834.
The AI now uses its source animal's gather class for resource admission,
distance checks and the farming rule. Original training also checks the
enabled base master and an idle producer, including numeric requests for
an upgraded trooper excluded from the player's build menu.

| Opening event | Windows | Native at 5cb6039 |
| --- | ---: | ---: |
| P2 first food delivery | 64.6 s | 122.949 s |
| P3 first food delivery | 46.9 s | 42.821 s |
| P2 Tech Level 2 complete | 762.2–769.7 s | 834.411 s |
| P3 Tech Level 2 complete | 732.1–739.6 s | 694.718 s |
| P2 farms / laser troopers around 600 s | 2 / 2 | 0 / 5 |
| P3 farms / laser troopers around 600 s | 0 / 5 | 1 / 5 |

Windows first credits are from the earlier cargo capture. The age intervals
and army counts are from a fresh run of the same scenario and session seed.
Intervals bracket the change between observations. At 600 s both engines had
15 workers per AI. Windows P2 had eight hunters, six carbon workers and one
farmer. Native P2 had eight herders and seven carbon workers. Native delivery
callbacks through 600 s credited P2 with 767.2 food and 700.0 carbon, and
P3 with 1,124.4 food and 740.0 carbon.

The Windows nursery-headroom fact at 57c9d0 reads the count computed at
591fc0. Each completed owned nursery (319) adds its master capacity and
subtracts its current occupants. The original animal.per then purchases a
nursery when it has no free slots. The native Empire AIs now unlock and train
mounted trooper 359 through the installed tech tree. At 32:30 the native
counts were four for P2 and two for P3. The first Windows samples containing
a mounted trooper were at 27:01 for P2 and 30:33 for P3. The native samples
first contained one around 31:00 and 26:00 respectively (30 s sampling).

Original map constants enable the installed Desert wall rules. At startup,
the native 120-tile scenario produced the same ordered endpoints, lengths
and active flags for all 59 inner/outer segments inspected in the Windows
process. Only the outer ring was enabled for each AI, and its tiles are now
reserved during ordinary building placement. Windows bought its first walls
and gates immediately after Tech Level 2. Wall and gate purchases, builder
assignment and construction remain outstanding in the native AI.

An intermediate desktop-clock replay at 1e7c5c4 ended in P3's victory at
4,733.254 s (4,226 landed attacks). Its Windows clock source ended in P3's
victory at 3,985.095 s. The native replay repeated the original frame
intervals after the capture ended. The intermediate build's fixed-30-Hz
run still had both centers at 9,960 s when stopped. Adding the original map
constants and reserving wall sites changed the match again. Those intermediate
victories are not a claim about every update schedule.

A fresh Windows capture ended at 4,036.076 s (Achievements 1:07:16).
Captain Bradei (P3) scored 9,421 to General Veers' 3,802. The final
snapshot showed P2's goal 1 at 19, the surrender branch in resign.per.
In the last 1.277 simulated seconds the Command Center, Troop Center, Jedi
Temple, Mech Factory and Heavy Weapons Factory all disappeared. P2's stocks
also dropped to zero. This matches the script deleting its own structures.
Matching the final score screen therefore requires comparing the decision to
concede as well as damage dealt to the Command Center. At 60:00 Windows P2
had nine workers and no mobile military units. The native nursery build still
had 30 workers and 23 idle soldiers, with its Command Center at full HP.

The original goal constructor (583685) fills 75 slots with -1. The goal
predicate (57c8b0) indexes this table through 58aa40. After the Windows match,
the untouched slot 75 was still -1 for both players. P2's personality slot was
99, while P3's was -1. The native PER loader also skips weighted load-random
includes. In the original routine (412680), each directive draws 1–100
and checks cumulative percentage ranges; the Moderate diplomacy script
specifies 20/5/5. Reproducing the load-time RNG stream and when diplomacy
includes run remains a separate comparison.

The two original compiled personalities each contained 96 train actions.
Their generic hash entry for UNIT-MEDIC was 167, yet their compiled Empire
operand was 939. The compiler applies 4dad80 to names beginning with unit-,
boat-, siege- and sub-, and 40fd10 to ut- research names. Running both
original functions over IDs 0–1599 for all eight civilizations produced 51
unit families and 25 research families. Literal numbers and signed unit-line
constants retain their values. The independent fortress symbol registration
at 57ec51 reads the four DAT civilization fields and the unique unit master's
line field. For the Empire this last operand is positive 26. The native
ordered list of train operands at bd7b0c5 matched Windows for all 96
actions for each player. Which rules fire and when they fire can still differ.

Both native AIs produced Empire medics in ordinary play. The first 30 s
samples containing one were at 36:30 for P2 and 28:30 for P3. On Windows
they first appeared at 29:25 and 31:48 respectively. The two native starting
scouts were killed by Gaia predators of type 1251 at 4:56 (P3) and 7:37
(P2). Both Windows players still had a scout at 10:00. The fresh native
opening reproduced the first food and Tech Level 2 timings in the table
above. P2's first carbon credit occurred at 36.654 s and P3's at 44.997 s.

At 15:00 Windows P2 had 27 standard wall pieces and two gates. P3 had
24 wall pieces and two gates. The Empire DAT lists five ore per standard wall
(117) and 30 per gate (487), putting the visible fortifications at 195 and
180 ore. Windows had 15 and 43 ore in the bank. Native P2 and P3 had 250
and 280 with no fortifications. These are asset costs and bank snapshots,
not a complete expenditure ledger. Gate end pieces are excluded.

The original build-wall handler (575e40) selects the next eligible segment,
sends its two endpoints in order and stores the selected wall master there.
Build-gate (575d90) checks gate availability and affordability, marks the
chosen segment and sends its oriented master, midpoint and plan tag
(10000 times the one-based plan number plus the zero-based segment index).
Thirteen isolated handler runs verified indices, argument order, upgraded
wall master and rejected purchases at the dispatch boundary. They do not
exercise subsequent Windows construction, debits or builder assignment.

The original soldier-count predicate (57dfb0) reads the full soldier
admission registry. Attack-soldier-count (57ac20) counts current members of
type 100 groups. Defend-soldier-count (57c280) subtracts the latter from the
former. The original three predicates agreed with 378 comparisons across
empty and mixed groups, including an inconsistent fixture with more attackers
than registered soldiers. Native gameplay now exposes all three to the
packaged PER upgrade and army rules.

The desktop-clock seed-2 replay at 1734244 **finished at 7,854.385 s
(2:10:54)** with 11,215 landed attacks, P2's Command Center standing and
P3's gone. The independently sampled economy replay also reached the match
result. The captured clock repeats after 3,985.095 s. Windows P3 won the two
reference runs at 3,985.095 s and 4,036.076 s. The native winner is reversed.

The first hour separates the combat and opening-economy gaps. Around 30:00
Windows P2 had eight laser troopers, four mounted troopers and two medics.
Around 35:00 it had lost all twelve of those troopers and retained both
medics. Native P2 had five laser troopers at 30:00 and eight at 35:00.
At 60:00 Windows P2 had nine workers and no mobile military. Native P2 had
30 workers and 20 mobile military. P3 completed Tech Level 3 at 27:57 on
macOS and P2 at 36:11. P2 later reached Tech Level 4 at 1:48:49. Native P3
was still at Tech Level 3 at defeat. Compare the missing 30–35 minute
engagement and wall/gate construction before interpreting subsequent
resource differences as gather-rate errors.

### AI construction on surveyed wall segments

The wall survey in Clone Campaigns (58a320, 578aa0) examines one segment
at a time. It records the number of unexplored and buildable tiles. An
outer-wall survey on the seed-2 scenario matched the players’ explored-tile
masks on all 3,145 outer-segment readings through 15:55. A selected segment must have
no unknown tiles and at least one buildable tile. The PER affordability fact
prices that number of tiles. The build action itself dispatches the line
without a second whole-segment funds check. The native world command pays
for each foundation it successfully places.

After a line has been ordered, the gate selector (58a4b0) can reserve it and
choose its oriented master and center. Native gameplay tests match the
original selector in all four orientations for segment lengths three and
four. Another test pays 30 ore for six standard walls and 30 for a gate,
replaces the overlapping walls, and follows a worker until the gate closes.
A direct order with five ore buys one tile. These checks use Clone Campaigns
data and the normal AI rule and simulation command paths.

Native surveying currently runs on PER evaluation ticks and uses native
visibility and obstruction. Wall geometry still uses the supported 120-tile
startup profiles. Site choice, build timing and exact survey cadence remain
open comparisons.

### Seed 2 after enabling paid walls and gates

With the same scenario, Empire players, map ID 9 and session seed 24592,
the native AI built fortifications on both sides. At 30:00 native P2 had
50 standard wall pieces and four closed gates. P3 had 55 pieces and five
closed gates. The new Windows run had 55 pieces and four closed gates for
P2, and 60 pieces and four closed gates for P3.

The army difference was already present before contact. At 32:00 Windows
P2 had eight laser troopers, four mounted troopers and two medics. Three
of those troopers were within nine tiles of the enemy Command Center.
Native P2 had five laser troopers, four within 15 tiles of its own Command
Center. Its fifth trooper was 18.5 tiles from the enemy center. Windows P2
had seven soldiers assigned to land attack groups at 29:00 and 32:00.
Native P2 had none on either reading and still had none at 35:00. At 34:00
native P3 had 15 assigned attackers targeting a P2 worker, and by 35:00 the
group was targeting P2’s animal nursery.

Windows P2 had reached Tech Level 3 by 28:35 in this run and by 29:10 in
the earlier run. Native P2 reached it at 35:28. Compare the original
production queues and attack-group admission across this transition when
investigating the missing early offensive.

Between 32:00 and 35:00 the new Windows capture lost track of three P2
laser troopers and three mounted troopers after their HP dropped. The three
mounted troopers were last seen within five tiles of P3’s Command Center.
New arrivals left P2 with five laser troopers, four mounted troopers and
both medics at 35:00. The earlier Windows run had lost all twelve troopers
by 34:56. The native run retained all five of its 32:00 laser troopers and
had eight laser and two mounted troopers by 35:00. A 47-second interval
of the Windows position capture is missing before 31:00. Both engines
have position coverage throughout the full 32–35 minute window.

The full native seed-2 rerun at 41197f7 finished at **17,843.046 s
(4:57:23)**. P2 won with 15 workers and its Command Center standing. P3
had zero workers and lost its Command Center on the final step. The
simulation recorded 17,286 landed attacks. The preceding build finished at
2:10:54, also with P2 winning. The two completed Windows references ended
in P3 victories at 1:06:25 and 1:07:16. The Windows clock trace used to
drive the native replay repeats after 3,985.095 s. Wall construction is now
observable in the match, while the winner and match length still diverge.

### Seed 2 production before first contact (19 November 2026)

The original AI training and research lookups share producer selection at
596680. They use the first 16 eligible producers in enumeration order. A
successful training command remembers its producer for the next lookup in
that building category. Research and availability checks leave the cursor
alone. A two-Command-Center fixture checks this through actual production
queues. Clone Campaigns queues worker 83 and chooses its variant when the
worker exits (56e390). The native production path now performs that draw,
and the worker-exit test observes both 83 and 293. Builder selection now
checks the worker's active job against the farmer exclusions in 5a7c10.
The wall-and-gate fixture exercises this with a working farmer.

The Windows comparison used the two-AI scenario, session seed 24592 and
map ID 9. The native replay used the saved Windows clock steps. Windows
unit training was sampled at the buildings. Research was independently
checked against P2's technology table, progress and age. A blank training
queue can coincide with active research. Group snapshots record the land
attack group's member count, state, target object and target owner.

Windows P2 finished Tech Level 2 near 12:15, against 13:39 natively.
It had a Mech Factory, a Jedi Temple and eleven farm objects by 25:00.
The building prerequisite (technology 7) was first seen complete at 25:45.
Tech Level 3 was underway by 26:52 with 2.78 seconds elapsed and the
age changed by 29:20. Earlier Windows runs reached this age by 28:35 and
29:10. Native P2 had 1,629 food and 250 nova at 25:00, but neither
prerequisite building. It eventually completed a Mech Factory and never
qualified for Tech Level 3 before defeat. The producer-only control still
reached it at 35:28. Enabling the farmer change in isolation moved it to
39:28. The final build also draws the worker variant on exit.

The native carbon bank gained only 10–20 per minute from 17:00 through
27:00. Two workers (2127 and 2134) stayed at the same positions with
partial loads and a live tree target (514). At 19:00, 22:00 and 25:00,
both had passable start positions but the path search to the tree's work
range failed. Their gather order kept the same target. This reproduces one
source of lost income. It does not establish where the original chooses
another tree after a failed approach.

Between 15:00 and 32:00 the Windows Command Center spent approximately
404 seconds training workers and medics. The native center spent zero
seconds training units in that interval. It did research technologies 128
and 126. The Windows Troop Center spent about 161 seconds training laser
and mounted troopers, against 80 seconds of native laser-trooper training.
Durations are estimated from sampled Windows actions and native queue
transitions. At 32:00 Windows P2 had 14 registered soldiers, native P2
had five, and both had zero assigned to land attack groups. Earlier
Windows runs saw seven P2 attackers at that time. In this Windows run
P3 had seven soldiers targeting P2's power core (object 2128) at 27:46.
The group still held that target with one member at 30:06 and was gone
by 30:27. Native P3 had no assigned attackers on the half-minute samples
over that window.

The full native seed-2 replay finished at **3,949.969 s (1:05:50)**.
P3 destroyed P2's Command Center. Remaining workers were 9 and 30 for
P2 and P3 respectively, with 4,061 landed attacks recorded. The native
match finished inside the original clock capture. Two previous Windows
games ended in P3 victories at 1:06:25 and 1:07:16. A third Windows
achievement screen showed P2 winning at 52:57.

The desktop smoke test passed 60 frames with effects, streamed music and
looping. The separate fallback skirmish exceeded its 900-second victory
deadline in optimized and sanitized runs. Extending only the diagnostic
runner established that the AI wins at 922.4 seconds in both map reveal
modes and the scripted player wins at 637.5 seconds. The checked-in
deadline is unchanged.

### Failed approaches to live trees (19 November 2026)

A failed movement request at 408731 sets movement state 13. For a live
tree, the gather action has an attack child for felling. Its failed pursuit
returns status 3 (401f0d). The gather parent's state-12 dispatch at 56b512
enters state 3. Five bounded executable controls in the local
`live-tree-route-failure-control.py` distinguish a completed felling child
from a failed one and exercise the next drop-site request. The original
uses the secondary site if present, otherwise queries the owner's buildings
with the worker's two DAT drop-site IDs. It sends event 514, task 613,
resource class 31 and the resulting site ID. This control supplies the
lookup result and intercepts the notification. It does not run Windows
pathfinding or show which individual tree the worker chooses next.

In Galactic Genie, a worker that cannot approach a live tree now releases
its target references and uses the existing drop-off action for a partial
load. The native continuation selects an equivalent nearby resource whose
route ends within work range. A partial path that stops short is
insufficient. A temporarily throttled approach keeps its order. An empty
worker with no accessible alternative becomes available for assignment.
Both recovery cases have isolated gameplay tests. The loaded-worker case
fails on the preceding engine and passes on the corrected engine.

On seed 2, workers 2127 and 2134 previously kept tree 514 and partial
loads for ten minutes. On the corrected build both were already working
toward tree 531 at 19:00. From 16:00 through 27:00, positive per-step
changes to P2's carbon stock totaled 586.4, up from 140 in the baseline.
These totals measure the bank and can include other transactions during
the same simulation step.

| P2 milestone | Before | After | Windows reference |
| --- | --- | --- | --- |
| Building prerequisite for Tech Level 3 | Never met | 40:46 | Seen complete at 25:45 |
| Tech Level 3 research begins | Never started | 40:47 | About 26:49 |
| Tech Level 3 reached | Never reached | 43:17 | Seen at 29:20 |
| Registered soldiers at 32:00 | 5 | 5 | 14 |
| Soldiers assigned to land attack at 32:00 | 0 | 0 | 0 |

The native Mech Factory foundation was placed at 35:58 and finished at
36:58. The Jedi Temple foundation was placed at 38:07 and finished at
40:46. Research began 1.051 seconds after the Temple completed. Windows
P3 had seven soldiers targeting P2's power core at 27:46. Neither native
player had an attack group in that window. Later, the native 56:00 sample
shows P3 assembling 25 attackers. By 56:30 the group had target 2135.

P2's first nonempty land attack group in the 30-second samples appears
at 1:13:30 with 26 members in assembly state. At 1:14:00 those same
26 members had target 2213. These are observations at sample boundaries.
The saved Windows order trace ends at 32:32, so it cannot establish when
P2 first attacked later in that particular Windows run.

The full replay at a7cda89 ended in a **P2 victory at 19,756.232 seconds
(5:29:16)**. P2 had 30 workers and its Command Center. P3 had zero
workers and lost its Command Center on the last step. The previous native
run ended in a P3 victory at 1:05:50. The completed Windows references
span 52:57–1:07:16. The replay repeats the recorded Windows clock steps
after 3,985.095 seconds. The earlier economic recovery therefore coexists
with a much larger full-match timing discrepancy.

Desktop rendering and audio smoke passed. Optimized and ASan/UBSan
skirmish suites reached the existing 15-minute fallback victory assertion
and failed there. An optimized diagnostic run with a longer observation
window still won at 922.4 seconds in each reveal mode, matching the
previous build. The focused recovery checks passed; the preceding
engine failed the loaded-worker case with the same fixture.

### Seed 2 Mech Factory and Jedi Temple construction

Same two-AI scenario, map ID 9, session seed 24592 and recorded simulation
steps as above. The Windows production capture samples owned objects roughly
every two seconds. Each Windows foundation time below marks first appearance.
The capture does not record individual building completion times.

| P2 milestone | Windows | Previous native | Corrected native |
| --- | ---: | ---: | ---: |
| Mech Factory foundation | 22:46 | 35:58 | 30:29 |
| Mech Factory complete | — | 36:58 | 31:14 |
| Jedi Temple foundation | 24:27 | 38:07 | 31:11 |
| Jedi Temple complete | — | 40:46 | 32:33 |
| Building prerequisite complete | Seen by 25:45 | 40:46 | 32:33 |
| Tech Level 3 research begins | ~26:49 | 40:47 | 35:26 |
| Tech Level 3 reached | 29:20 | 43:17 | 37:56 |

P2 pays 180 carbon and 25 ore for the factory, and 180 carbon and 25 nova
for the temple. Previously the factory first became affordable at 2157.385 s.
The AI requested it 0.375 s later, and placed it another 0.075 s later.
On the corrected run it became affordable at 1828.818 s, with 184.4 carbon.
The request followed in 0.225 s and the foundation in another 0.075 s.
The factory builder started in that same update. The temple builder took
21.539 s to start work, down from 99.510 s. Its 60 seconds of work agrees
with the unmodified single-builder rate.

Two shared mechanics changed. Resource gathering now reads the active
worker role's upgrades, including work rate and the rounded carrying limit.
For a carbon worker with the 25% carrying upgrade, a base capacity of 10
becomes 13. With only this correction the factory appeared at 36:49,
the temple at 37:22 and P2 reached Tech Level 3 at 40:59.
The original construction update at 0x566b37 also uses the builder role's
work rate, task 101's work value and positive owner attribute 195 (capped at
1.2 for monument 276). For N active builders, each contributes a fraction
(1 + 0.33 × (N − 1)) / N of that work. Executing the original instructions
with one to four builders verified the multiplier and monument cap. Native
gameplay checks measure one and three workers on the same factory type.

The remaining factory delay coincides with fewer carbon workers. At 20:00
P2 had seven on Windows and four natively. At 22:00 it had eight and three.
From 15:00 to 25:00, sums of positive observed carbon-bank changes were
about 1,029 on Windows and 599 natively. Sums of decreases were about 991
and 595. These are changes between samples, so simultaneous spending and
deliveries can cancel. From 25:00 to 30:00 positive changes were similar
(558 and 559). At 33:00 the native building prerequisite was satisfied,
but P2 had only 91 nova and could no longer afford Tech Level 3.

The shipped Moderate AI sets goal 67 (halt worker training) when it
enters Tech Level 2 without its economic upgrades. Native P2 set the goal
at 13:40 and stayed at 15 workers. Upgraded Motivator completed at 17:22,
Fusion Cutter at 19:41 and Irrigation at 21:50. The AI cleared the goal
and ordered a worker at 21:51. Windows P2 was already training workers in
the 16:51 sample. The Windows production trace covers the Command Center
and Troop Center, so it cannot date the original Irrigation completion
at the Food Processing Center.

An earlier difference is visible at the Carbon Processing Center. Windows
P2 placed it at 5:31 and spent 100 carbon, taking the bank from 109.46
to 9.46 between consecutive samples. Native P2 had 130 carbon at 5:00,
but the original script's dropsite distance condition (>5 tiles) was false.
By the 6:00 sample that condition passed and affordability failed. The
native foundation appeared at 11:11 and finished at 11:44. From 10:00
to 12:00 both engines showed six carbon workers at both endpoints.
Positive observed bank changes totaled 210 on Windows and 120 natively.
P2 entered Tech Level 2 with 120 food and 45 carbon on the native run.
The Windows observation immediately before its age transition showed
266 food and 277 carbon. This puts a measurable divergence before any
of the three Tech Level 2 economic upgrades.

The complete native rerun ended in a P3 victory at 11,688.482 seconds
(3:14:48). P2 had no workers or Command Center at the end. P3 retained
its Command Center and 30 workers. In the 30-second group samples P3
first had 11 assigned attackers at 36:00, compared with seven already
targeting P2 at 27:46 on Windows. P2 had five registered soldiers at
32:00, versus 14 on Windows; both showed zero assigned land attackers.
The previous native run took 5:29:16. The completed Windows references
span 52:57–1:07:16. After 3,985.095 seconds the native driver repeats the
captured clock sequence.

The desktop menu, rendering, sound effects and streamed music smoke passed.
Optimized and ASan/UBSan checks still stop at the existing 900-second
idle-opponent victory assertion. Extending only the diagnostic observation
window yielded a win at 922.4 seconds in each map reveal mode, as before.

### Seed 2 first Carbon Processing Center and worker delivery

A fresh Windows replay used the same two-AI scenario, session seed 24592 and
unpatched Clone Campaigns executable. Read-only samples of P2's InfoAI carbon
records, world object table and bank were taken during play. A separate
observer counted P2's owned foundations. Times below are simulation seconds.
Windows values mark first observation and can lag the event by one sample.

| P2 event | Windows replay | Native before | Native after |
| --- | ---: | ---: | ---: |
| Opening cached tree at distance 3 | 2069 | 2068 | 2069 |
| Tree 2069 gone from world lookup | Seen by 269.579 | — | 267.072 |
| Cached minimum first exceeds 5 tiles | 280.982 | 346.643 | 308.146 |
| First Carbon Processing Center foundation | 320.758 | 671.361 | 309.423 |
| First Troop Center foundation | 468.239 | 327.436 | 443.046 |

The earlier Windows processor first appeared at 331.282 s. The opening
Windows carbon record IDs were 2074, 2069, 2068, 2072, 2073, in that
order. The native opening now matches all five records and byte coordinates.
Two trees have the same truncated distance of three. The first observed
wins the tie. Original 0x615771 appends newly exposed tiles while scanning
sight rows. InfoAI 0x585570 visits their occupants in queue order. Native
now orders observations within each economy refresh by sight source and
original tile row and column. The original queue can receive callbacks
between native refreshes, so later observations can still diverge.

The PER fact (0x57c500) reads the cached minimum. Original 0x590eb0 ranks
compatible depots by squared center distance, preferring the resource's
movement zone, and the stored distance is truncated to a byte capped at
255. A tree remains in the cache after it disappears until the appropriate
refresh or selection. At 0x586fcd a missing lookup invalidates its record.
If that ID held the minimum, 0x587431 rebuilds it after the selection pass.
Tree 2069 depleted at almost the same time in both engines; the subsequent
cache update was about 27 seconds later natively. By then native P2 had
134.81 carbon. Previously it had 20.02 when this gate opened, having
already bought the Troop Center, and waited another 325 seconds to place
the processor. The corrected run placed it 1.277 seconds after the gate.

Worker delivery has separate rules. Action 110 requests a delivery at
0x56b897 when it exhausts a resource, even with a partial load. Automatic
depot search (0x4af3e0) checks movement zone and route eligibility before
ranking eligible centers. Native now deposits the partial load, keeps the
worker's role for the return search, and skips blocked automatic depots.
Manual delivery without a primary work target ends after unloading.
Gameplay checks cover two adjacent trees, no-primary delivery, a nearer
processor across water, a nearer processor behind a wall, and equal
distances presented in reverse tile order.

The partial-load and reachable-depot changes alone left the processor at
671.361 s. Correcting observation order moved it to 309.423 s. The
Windows center was at original coordinates (37,33), bringing the cached
minimum down to two. Native chose (41,27), bringing it down to five;
a second native center appeared at 13:46. Opening timing therefore agrees
more closely than site placement. Tracing the native placement return showed
that its depot scoring grid picked (41,27) on a fresh search. There was no
preset or fallback for this foundation. At the Windows candidate, one
cell (35,31) in the 4×4 footprint-plus-margin was marked occupied by
object 637 (prototype 217) centered at (35.5,30.5). The resource pass
left that cell open. The static-obstruction pass closed it. A diagnostic
build requiring positive area overlap opened that cell, but selected
(27,23) instead. This rules out boundary contact alone as a complete
placement fix. The original path-map bits and the competing candidate
scores still need comparison.

The complete rerun used the same two-AI scenario, clock trace and seed.
The downstream Windows milestones come from earlier captures of this
scenario. The fresh Windows observation stopped at 12:33.

| P2 milestone (game clock) | Clone Campaigns | Native before | Native after |
| --- | ---: | ---: | ---: |
| Mech Factory foundation | 22:46 | 30:29 | 25:20 |
| Jedi Temple foundation | 24:27 | 31:11 | 26:35 |
| Tech Level 3 | 29:20 | 37:56 | 31:44 |
| End of match, either player | 52:57–1:07:16 | 3:14:48 (P3) | 1:16:50 (P2) |

At 32:00 native P2 had 12 registered soldiers and 11 assigned to attack
object 2404. Windows P2 had 14 soldiers and none assigned to attack at
that point. Native P3 had eight soldiers and none assigned at 32:00.
Windows P3 already had seven targeting P2 at 27:46. Native P2 won at
4,609.749 seconds with 29 workers and its Command Center intact. The driver
repeats the Windows step sequence after 3,985.095 seconds. Completed Windows
captures include wins for both players, so a matching winner by itself
does not establish tactical parity.

The desktop menu, rendering and audio smoke passed. Both optimized and
ASan/UBSan runs reached the existing 900-second idle-opponent victory timeout.
The sanitized run reported no sanitizer diagnostic before that assertion. With
the observation window extended, the native AI won at 922.4 seconds in
both reveal modes and the remaining checks passed.

### Seed 2 first processor site scores

A fresh Windows restart of the two-AI scenario (seed 24592, map ID 9)
produced a placement grid at 324.129–324.279 simulated seconds. The
next foundation observation at 324.734 contained P2's processor at (37,33).
The grid changes during the search. At (27,23) the early pass still
scored 3,018. The final captured grid scored 1,700.

The following scores use the final 4×4 footprint-plus-margin at each
site. The original x86 scanner was run separately on each captured byte
matrix with category 11, a two-tile building, origin (47,13), and no
planned-position penalty. That isolated scan measures preference before
master placement validation. A live native trace checked the validator
and confirmed the selected site.

| Candidate in original coordinates | Windows | Native before | Native after |
| --- | ---: | ---: | ---: |
| (37,33) | 3,813 | Blocked | 3,873 |
| (41,27) | 1,948 | 2,036 | 2,036 |
| (27,23) | 1,700 | Blocked | 2,085 |

Two different checks rejected (37,33). The Windows path map had bit
0x4000 at (35,30), and none of bits 0x4003 at (35,31). Native included
the latter tile in the broad collision index for object 637. Placement
now uses the same half-open static footprint as original wall planning.
With only that correction, the three sites were scoreable, but native
rejected (37,33) with hill error 6 and placed the processor at (27,23).

DAT hill mode 3 in the original master validator (0x48e697) compares
tile heights along the left column and last row with their shared
corner, within one level. In original axes the two rows at the winning
site read [5,4] and [5,4] in the Windows inspection. Native previously
used the range of all rendered corners. Shared building placement now
applies the same tile rule to human and AI orders and to RMS temple
validation, including the coordinate rotation for imported scenarios.

| P2 event (game clock) | Windows | Native before | Native after |
| --- | ---: | ---: | ---: |
| Processor foundation | 5:25 this replay | 5:09 | 5:15 |
| Minimum tree distance after foundation | 2 | 5 | 2 |
| Second processor foundation | One processor at 20:00 in earlier capture | 13:46 | 44:18 |
| Mech Factory foundation | 22:46 | 25:20 | 21:41 |
| Jedi Temple foundation | 24:27 | 26:35 | 23:30 |
| Tech Level 3 | 29:20 | 31:44 | 27:12 |

The later Windows milestones come from earlier sessions. Native's
processor finished at 348.519 seconds. At 32:00 native P2 had 12 soldiers
and zero assigned attackers, compared with 14 and zero on Windows.
Native P3 still had zero assigned attackers at that point, while seven
had an attack target at 27:46 in the Windows comparison.

A second original restart exposed a different outcome from the same seed.
P2 built at (41,25), present by 336.631 s. In the final grid at 333.175 s
two live class-60 food animals occupied margin tiles. Object 2045 was at
(38.143,34.377), inside the margin of (37,33). Object 2044 was at
(41.603,28.551), inside the margin of (41,27). Both sites were blocked.
The (27,23) and (41,25) sites scored 1,575 and 1,865, respectively.

The nearest read of the original resource list at 333.251 s contained
373 resolved, enabled records, including 325 carbon records. Replaying
those records in order through the native resource scoring code exactly
reproduced all 64 bytes of the four 4×4 Windows candidate matrices.
This comparison covers those sites at that decision. Native's own live
decision had 447 resolved records, including 379 carbon records.
The divergence is already measurable at 1:00. The repeat Windows sample
at 60.647 s had 68 resolved carbon records and native had 146, with 59
IDs in common. At 5:30 the counts were 325 and 379, with 189 IDs in
common. Differences in sight, resource knowledge and moving animals can
change the site ranking even with identical score arithmetic.

The full native match ended in a P3 victory at 8,854.698 s (2:27:35).
The preceding native run ended in a P2 victory at 4,609.749 s (1:16:50).
At 67:00 this run still had 16 P2 workers and 30 P3 workers, versus 30
and one in the preceding run. Both Command Centers were still standing.
The longest captured Windows result was 1:07:16. The native run repeats
the captured clock sequence after 3,985.095 s.

The asset-backed building placement check passed on flat ground, a gentle
slope, a disallowed edge and an allowed interior height difference. The
three captured site-score regressions passed under ASan/UBSan. Original
wall route/annex and full Forest regression checks passed, along with
the desktop menu and the 60-frame rendering/audio smoke. Running the
same combat and general gameplay checks on the previous commit reproduced
the combat validation failure and the same six general check failures.
The default 900-second idle-opponent limit remains red. With the time
window extended, native won both reveal modes at 966.9 s (previously
922.4 s). The scripted player won at 727.0 s.

### Seed 2 scout arrival and individual tree discovery

On the first approach to (32,13), the Windows sight trace still showed
(27,13) as unknown at 2.853 s. At 2.929 s the scout was at (32,13) and
(27,13) had become explored and out of sight. By 3.155 s the AI had
reserved (37,3) as its next destination. Native used to finish the move
inside its arrival tolerance and send the scout back toward (27,13).

An isolated 75 ms movement test ran the original x86 controller on a
worker approaching x=1. Its successive x positions were 1.100002,
1.040002, 0.980002 and 1.000000. The final correction was a separate
update. Native explorers now retain the full passable step so the
ordinary sight update can observe the crossed tile before correction.
An asset-backed regression exercises this through a worker's exploration
order and checks the final position, current sight and retained sight.

| P2 resolved tree records | Clone Campaigns | Native before | Native after | Shared IDs before → after |
| --- | ---: | ---: | ---: | ---: |
| 1:00 | 68 | 146 | 67 | 59 → 32 |
| 5:30 | 325 | 379 | 252 | 189 → 97 |

The first row compares native at 60.015 s with Windows at 60.647 s.
The second compares 330.061 s with 330.242 s. Of the 67 native trees,
62 were visible to scout 1963 alone on their admission frame. The
other five were in starting Command Center sight. In the previous run
113 of 146 were visible to scout 1963 alone. The membership divergence
increased even as the first-minute total converged.

Native now chooses (37,3) after (32,13), matching the Windows destination.
It assigns a single straight path segment. At 4.055 s it is at
(33.218,10.565). The Windows scout was at (32.220,11.016) at 4.052 s
and (34.045,6.955) at 6.005 s. Those samples demonstrate a bend. They
do not identify which intermediate nodes the original planner stored.
The Windows sight, trajectory and economy recordings came from separate
restarts of the same scenario and seed.

The full native replay ended with P2 retaining its Command Center and
P3 losing its center and all workers at 5,853.165 s (1:37:33).
Previously P3 won at 2:27:35. P2 founded its first processor at (27,23)
at 5:15 and completed it at 6:10. Tech Level 3 moved from 27:12 to
35:49, versus 29:20 in the earlier Windows capture. The native clock
repeats recorded intervals after 3,985.095 s. These later timings are
sensitive to earlier scouting, economy and combat decisions.

### Seed 2 local tile route from (32,13) to (37,3)

In the retained Windows trace, scout 1963 left (32,13) heading almost
north, then followed a 45-degree diagonal to (37.5,3.5). An isolated
run of the original worker movement controller used the scenario terrain
translated by 24 tiles in X onto a 32-square map. The coarse search
(0x4982f0) emitted an intermediate point corresponding to (35.5,7.5).
The local tile search (0x4bd6a0) and turn reconstruction (0x4be980)
instead emitted (32.5,8.5) and (37.5,3.5) in travel order. Those points
account for both headings in the Windows scout trajectory. The controls
used the game's distance-table initializer and session tile-search
initialization. Four more original outputs cover other directions,
an equal-cost tie and a straight route.

The short local search tests a ten-tile distance limit at 0x4a4d55.
Native had a direct-segment shortcut independent of length. For longer
ground exploration on clear segments, native now uses the original
map-axis neighbour order, distance scores, turn penalty, heap ties and
first discovery of the goal to recover tile-centre waypoints. It checks
each resulting leg against the unit's swept footprint. Obstructed routes
and original coarse-to-local subpath dispatch still need independent
comparisons. The original can retain a coarse waypoint on other orders.

Native kept its direct first approach to (32,13) and then followed the
two Windows headings through (32.5,8.5). At 6.007 s native was at
(34.555,6.445) and Windows was at (34.040,6.960) on the same diagonal.
On the following order toward (57,3), Windows also visited y=2.5 while
native continued along y=3.5. The two runs are already out of phase
before reaching that stretch.

| P2 tree memory | Windows | Native before | Shared before | Native after | Shared after |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1:00 | 68 | 67 | 32 | 61 | 35 |
| 1:30 | 132 | 127 | 65 | 140 | 67 |
| 2:00 | 147 | 188 | 69 | 153 | 71 |
| 5:30 | 325 | 252 | 97 | 284 | 101 |

At one minute, the new matches were IDs 530, 531 and 556. All 32
previously shared IDs remained. Native dropped nine Windows-absent
IDs (575, 599, 600, 631, 664, 665, 666, 696 and 697). Both native
frames bracketing the Windows reads at 60.647 s and 330.242 s gave
the same counts and intersections. The Windows route trace and resource
list were captured in separate restarts.

The replay reached the 36,000-second limit without a winner. Before the
change P2 won in 1:37:33. By 2:38:00 both players had zero workers,
both Command Centers were still standing and the landed-attack count
was 14,618. The count remained there through ten hours. In a separate
replay at 2:55:00 both centers had full health and empty production queues.
Four of P2's five mobile survivors were near its own center and retained
target 2524, a P3 Fortress founded at (14,74). Both P3 mobile survivors
were near their own center and had no attack target. This identifies the
stalled orders. It does not establish why the attackers stayed home.

The asset-backed exploration and blocked-turn regressions passed, as did
38,220 open-grid endpoint pairs under ASan/UBSan and the 60-frame desktop
rendering/audio smoke test. The default idle-opponent skirmish check failed
its 900-second deadline. A diagnostic run with a longer observation window
won at 916.0 seconds in both reveal modes, versus 827.1 before. The
scripted-player check won at 719.3 seconds.

### Seed 2 Fortress pursuit from inside P2's base

On the stalled native replay, troops 2607 and 2615 waited behind artillery
2625, which was behind unit 2668. All four held attack target 2524.
The artillery's partial path ended at (49.5,12.5), beside its own Command
Center. Unit 2668 had no path. The attackers kept rotating perimeter slots
on the distant Fortress. At 1:47:00 all four could path within the pocket
to (50,9), but none could path south to (49,24), east to (55,14) or west
to (39,12). A footprint-only flood test still enclosed both collision
radii after excluding all mobile units. Omitting the one-tile building
at (49.5,13.5) opened an exit for both radii in that test.

In the local Clone Campaigns executable, the attack controller at 0x401f43
retained an active movement child outside firing range, including on steps
away from the target. In a separate 32×32 movement control, the original
actor reached (22,13) on open ground with result 2. With a ring of
impassable terrain it stopped at x=18.8 and returned result 1. These
controls distinguish movement outcomes but do not trace a complete
Windows battle at the native checkpoint.

Native pursuit now counts unobstructed movement along a detour as progress.
After a stalled empty or partial approach, it uses the same firing-range
reachability check as target acquisition and releases an unreachable order.
The asset-backed regression orders an attacker through a U-shaped enclosure,
verifies that it damages its target without rotating its slot, then seals
the opening and verifies that the attacker drops the order.

From the beginning of the same scenario (RNG 24592, map 9, looped
reference clock), the detour fix alone gave P2 victory at 7,920.202 s.
With both changes P2 won at 6,893.603 s with 7,794 landed attacks.
The final report had one P2 Command Center, zero P3 Command Centers,
and worker counts of 15 and zero. The unchanged build reached its
36,000 s limit. The ordinary skirmish checks also passed: AI victory
at 849.1 s with both reveal settings and scripted player victory at
664.7 s. The desktop smoke test rendered 60 frames and exercised effects,
streamed music and looping.

A separate pair of runs preserved the original trajectory until 9,480 s.
Both entered the checkpoint with identical positions, target 2524 and
14,618 landed attacks. With only the detour fix the four remained on that
order at each 20 s sample. With both fixes all four had released it at
9,600 s, but were ordered onto the Fortress again by 10,180 s. The hit
count stayed at 14,618 in both runs. The fresh-match victory therefore
does not imply that the old workerless armies can escape their buildings.

### Seed 2 group orders inside the home enclosure

The comparison ran the Windows executable's retained-target controller
(0x5a31c0), its direct path query (0x4bd560) and the ranked candidate
loop (0x593938). The retained check uses the first valid member, with zero
weapon clearance. For a live hostile building and group flags 41, a failed
path clears the target and initialization and returns the group to gather
state 1 without a Stop. A successful path keeps state 2 and emits one
forced opcode 2 attack order.

The 32×32 reference fixture used the four recorded unit positions, collision
radii and terrain restrictions, translated to a flat local map. Nearby
friendly buildings used the recorded footprint sizes on Command Center
masters. An enemy Command Center represented the distant Fortress outside
the enclosure. Lookup, diplomacy, visibility and command emission were
controlled; the building registration, path solvers and group decisions
ran in the executable. This tests the enclosure independently of the rest
of the battlefield and its candidate scores.

| Reference control | Closed pocket | Building 2657 omitted |
| --- | --- | --- |
| Direct retained-target query from each of the four positions | All four failed | All four succeeded |
| Idle group with the target already assigned | Cleared target, state 1, no dispatch | Kept target, state 2, forced attack |
| Fresh ranking with the building as the only candidate | Selected it via the blocker fallback | Selected it directly |

The closed-pocket ranked result also held with weapon range inputs 4 and 8.
The original therefore permits a group to release a target and later receive
it again while its members remain enclosed. Native retention previously
accepted partial paths and used the group's weapon clearance. The shared
retained-target check now requires a complete path to the footprint. The
asset-backed tests cover an open approach, a water separator, a closed
friendly enclosure, reopening the lane, and a fresh planning cycle that
can select the same building. The native ranked path provider still
approximates the original blocker-list solver.

In the paired native replays, P2 group 200 had exactly members 2607, 2615,
2625 and 2668, with 2607 first. Both runs reached 9,480.04 s with target
2524, identical member positions and 14,618 landed attacks. The control
group retained 2524 at every 20 s sample through 10,180 s, including samples
where the members had released their individual attack orders. With the
retention fix enabled at 9,480 s, the group had cleared its target and
returned to state 1 by 9,500.01 s. At 9,520.06 s it held target 3048.
Later samples alternated between gathering and attacking 3048. The four
stayed enclosed and the hit count remained 14,618. The original control
used a single ranked candidate; it establishes that another planning pass
can reselect a blocked target, but does not identify which candidate the
full Windows match would rank first.

A fresh seed 2 replay ended in P2 victory at 6,893.603 s with 7,794 landed
attacks. Every periodic report and the final report matched the preceding
successful run byte-for-byte. The military regressions, full skirmish
checks and 60-frame desktop smoke test passed. Local reference materials
are in the windows-reference directory under seed2-fort-group,
seed2-fort-ranked and seed2-fort-rescue-probe-group.

### Which target follows the seed 2 Fortress

The first fresh ranking after enabling retained-target validation at 9,480 s
occurred at **9,483.045 s**. The native group chose P3's Medic 3048. We
replayed the decision in the local Windows executable using P2's captured
knowledge and group state. The original candidate filter (0x5934a9)
admitted the same 104 candidates in the same order from 1,396 resolved,
active known-object records. The original metric builder (0x592430),
scorer (0x592980) and ordering routine (0x592c30) reproduced all 104
native scores and their complete order. This used the captured damage,
reload, threat, position, visibility and diplomacy inputs. Both 53-bit
and 64-bit x87 precision reproduced the metrics; forcing 24-bit precision
changed some low bits without changing the order.

| Rank | Target | Estimated kill time (s) | Distance to footprint (tiles) | Score |
| ---: | --- | ---: | ---: | ---: |
| 1 | Medic 3048 at (11.5, 79.5) | 4.409 | 78.396 | 84.956 |
| 2 | Medic 3049 at (11.5, 80.0) | 4.409 | 78.834 | 84.768 |
| 21 | Fortress 2524 at (14, 74) | 108.486 | 69.928 | 38.582 |

Both Medics had 55 HP and identical combat metrics. Distance broke the
tie between them. The Fortress was closer but much slower for these four
attackers to destroy. The three targets were in the same priority bucket.
The original orders by bucket before comparing scores inside it, so a wall
with a higher numerical score can still come later. The five-record native
regression retains the full set's normalization extrema and checks scores
and order against an independent reduced run of the original scorer.

In the stalled-position replay the group alternated between gathering and
fresh orders on 3048. The four remained enclosed, with 14,618 attacks
landed through the last sample at 10,180 s. From the beginning of the
scenario, P2 won at 6,893.603 s with 7,794 landed attacks. The full fresh
match log was byte-identical to the preceding run.

The Medic ranked first. A correction to the original path-selection fixture
changes the result of the subsequent reachability check. The first fixture
skipped the start of the tile engine initializer (0x4bccb0), leaving five
terrain override slots at zero. The complete initializer sets each to −1,
as confirmed in Clone Campaigns on Windows at 977 ms. With this correction
the original selector (0x593938) tried 3048, failed both path checks and
returned without a new target in the observed pass. The reconstruction
uses the captured 120×120 raster and footprint-matched object prototypes.

A separate native seed-2 match exposed an indefinitely pending target search.
The first member of P3 group 90 stood inside its own Research Center,
beside its Airbase and Troop Center. A reconstruction of this position
with 1,985 registered object centers reproduced the original path failure
against the next enemy. At attack ranges 0, 6, 10 and 14 the original tile
solver rejected that target. At 16 and 30 it accepted the target from the
starting tile. Galactic Genie now rejects enclosed departures and tests
the next ranked candidate. Group 90 exhausted its search and returned to
the gathering state by 67 minutes. The units remained physically enclosed.
At 75 minutes P3 also had a second attack group with a target. In the
complete seed-2 comparison on revision 8e0ae96, both Command Centers
survived the 9:48:02.405 simulation limit. Adding the first, zero-range
version of the enclosed-start correction to that same revision produced
a P3 victory at 1:50:04.957. Clone Campaigns recorded a P3 victory at
1:05:10.134, 44:54.823 earlier. Both native runs used the original AI work
budget until the Windows match ended and the same native scheduler afterward.
The obstructed layout comes from the native match and was replayed in
the original pathfinder.

Local research files include seed2-replan-original-rank.json,
seed2-rank-select.log, medic-fixed.log, scene-final.log and the
TILE_OVERRIDES record in seed2-stock-nightArmy474-2026-12-02.

### Seed 2 opening on a fresh Windows recording

Clone Campaigns ran the same Desert-layout scenario file as the native duel
(SHA-256 `4f5e630aaf8d3c3695dc1fcc5decf2ce043672a7db24a28c01c344dbf4e8cffb`).
Both opponents were Galactic Empire computers on Moderate, population 75,
normal speed and normal map reveal. The older native run used 24592, read from the Windows controller. The later
results-screen check below identifies the active application seed and the world
time of the recording's first RNG checkpoint.

The first object-ID difference was already present after scenario import.
Windows kept Gaia scenery object 0 at (118.5,37.5) and assigned ID 2109
to P2's first prefab. Native had assigned 2109 to that scenery object to
avoid its null-ID sentinel. Reusing a gap left by a deleted editor object
preserves the scenario's first runtime ID. Garrison and trigger references
reserve their IDs during that search. Imports with no safe gap still use a
replacement above the authored IDs.

The first construction difference was prefab placement. Running the original
x86 scan with the native score grid, rejection mask, bounds and incoming
random state reproduced both previous native selections, scores and final
random states. P2 consumed 25 tie draws and P3 consumed 11. The original
master validator adds an exploration check at 0x48e635. With the actual
scanner arguments and a prefab proposed at (10.5,10.5), it queried (9,9)
through (11,11). One tile with an owner-visible or owner-explored bit
returned success. An entirely unseen footprint, an unrelated owner's bit
or an explored tile just outside the footprint returned code 5.

The following comparison uses the new Windows recording's clock deltas for
the corrected native run. Coordinates are in original map axes. The Windows
time is the position of the build command in the recording. The native time
is the first observation of its foundation. The Windows commands also
carry a timestamp 150 ms after their recording position.

| Owner and structure | Windows order, s | Windows site | Native foundation, s | Native site |
|---|---:|---|---:|---|
| P2 first prefab | 0.150 | (48,4) | 0.150 | (48,4) |
| P3 first prefab | 0.301 | (15,73) | 0.150 | (13,73) |
| P3 second prefab | 50.909 | (23,81) | 51.135 | (15,73) |
| P2 second prefab | 50.985 | (56,12) | 51.135 | (46,4) |
| P3 food processor | 61.415 | (4,83) | 61.641 | (24,81) |
| P2 food processor | 61.490 | (37,14) | 61.641 | (37,12) |

The P3 prefab is the first remaining difference in these construction
records. Windows recorded its initial P3 training and scout commands
in the same batch as P2's prefab, then recorded P3's prefab two clock steps
later. Substituting the recorded world checkpoint in an isolated native
control matched P3's first two sites and food processor, but moved P2's
first site to (46,4). The shipped engine uses its own RNG sequence.

### Did Windows P2 trap the same four units?

No. Captain Needa (P3) won at 1:05:20 with a score of 9430. Grand Admiral
Thrawn (P2) scored 4510. The recording contains 52,202 positive clock steps
through 3,920.117 s and 275 build orders, including repeated requests.
Of P2's 197 orders, exactly one requested a Fortress, at (61,44) at
34:10.128. Its two Power Core sites were (40.5,14.5) and (22.5,13.5).
The 40-minute save confirms a completed, 5000-HP Fortress at (61,44).

The old native enclosure required P2's Fortress at (52,13) and Power
Core at (49.5,13.5). The 33-minute Windows save instead has a prefab
at (53,12) and farms centered at (50.5,11.5) and (50.5,14.5).
At 50 minutes the Windows save locates P2 artillery 4191 at (20.59,22.51)
and Dark Trooper 4111 at (48.74,20.58). Across the entire recording P2
issued three training orders for 993, seven for 691 and zero for 713,
the ram in the historical native group.

With both fixes, P2 won the native duel at 7,890.408 s on the earlier
looped reference clock. P2 retained its Command Center and 30 workers,
P3 lost its center, and 14,687 attacks landed. On the fresh Windows
recording's clock the native game was still in progress at the Windows
finish. At 3,900.002 s both sides still had a center and 30 workers.
The immediate placement improvement does not close the full-match timing
or outcome difference.

Local evidence includes `seed2-build-end.mg1` (SHA-256
`57c317dc01a31a50d1e2ccbd6ba2d6962fa2019f4b2fa127582b631a6808683e`),
`seed2-build-end.orders.csv`, `seed2-build-score.jpg`, the original saves,
`seed2-build-pocket-comparison.png` and `seed2-build-final-sight-duel.log`.

### Seed 2 prefab scheduling and scenario constructor RNG

The Windows results screen retained world time 3,920,267 ms. The application
field written by normal startup at 0x61e054 contained session seed **474**,
and its map seed was **2**. The controller's separate retained seed was
24592. The recording header stored current/previous/delta milliseconds
150/0/150, world checkpoint 15871, and next object ID 2109. The first save
at 6,606 ms contains both original foundations, 2109 and 2110.

Recording reads the current world time at 0x432745 and passes it, together
with each dequeued command, to the writer at 0x4328a5. P2's prefab command
at (48,4) has world timestamp 300 ms. P3's at (15,73) has timestamp 451 ms.
Their offsets on the recording clock are 150 and 301 ms. The timestamps
describe queue dispatch. The exact earlier call that selected a site and
its incoming CRT state are absent from the order records.

Native construction now uses the shared world tactical budget. Exhaustion
preserves the owner and its phase. Completing phase 23 can admit the
next computer within the same step. Phase 17 starts a site search and
phase 18 resumes it. Original 0x589740 allows the first column even when
the budget is already spent, then checks elapsed host time before each
subsequent column. The saved scoring grid, best tile, best score and next
column survive a yield. Placement validation and tie draws execute in the
current owner callback. The PER evaluation counter remains independent.
Several tactical bodies, including military planning and civilian work,
still have native scheduling or incomplete implementations.

The seed-2 scenario imports 1,802 carbon deposits (217), 36 nova (66),
22 ore (102) and 10 timber trees (350). Local executable controls entered
the original scenario factory at 0x5ce480 with the decoded masters. Each
deposit drew at 0x54c44f, 0x423742 and 0x4a099a. Timber drew only at
0x54c44f. Modeled boundaries included allocation, spatial/owner callbacks
and renderer invalidation. The native import now consumes those **5,590**
constructor draws before restoring scenario appearance. The regression
checks the next troop's constructor timer for each deposit and static timber.

On the updated native opening, an uninterrupted original x86 scan supplied
with native inputs reproduced both sites, scores and final RNG states.
P2 used 23 tie draws, selected (46,4), score 240, and finished at
2085909036. P3 used 11 draws, selected (13,73), score 240, and finished
at 831265485. These are controlled scanner results. In five normal native
openings using the recording clock aligned to world time, all P2 foundations
appeared at (46,4) at 150 ms. Four P3 foundations appeared at (14,73) at
150 ms and one at (13,73) at 300 ms. The wall-clock budget can split the
scan across different owner RNG sequences. The historical original's exact
per-phase wall times and the remaining upstream RNG differences are open.

A second offline control held only P3's site search until a chosen owner
update. At world times 0, 150, 300, 376 and 451 ms its first sites were
(14,73), (13,73), (13,73), (15,73) and (14,73), respectively. At 376 ms
the scan entered with CRT state 1204004979. The native scan and the
original x86 scan on the same inputs both selected (15,73), consumed 11
tie draws and ended at 1929293436. The native foundation then appeared
at 451 ms. This reproduces the observed P3 location and timing by changing scheduling
alone. The control is local to the experiment. The game's scheduler uses
its shared budget for all players.

The original tactical serializer writes phase (+0x1484), three continuation
cursors (+0x1618..+0x1620) and the last successful construction timestamp
(+0x1634) in the sequence at 0x59eeb8..0x59ef39. In the 150 ms recording
header, P2 had phase 0 and a successful request at 150 ms. P3 had phase
18 and last success 0. In the 6,606 ms save both had returned to phase 0,
and their last successful requests were still the first prefabs, at 150
and 376 ms respectively. The 300 and 451 ms order timestamps are the
following command drains. This pins down the original scheduling difference
independently of looking for matching coordinates.

The original can also suspend before the site scan. The dispatcher at
0x58eb30 processes grid initialization, known resources, terrain, owned
buildings, known buildings and wall plans. The resource iterator saves
the next record on timeout (0x58c822). Terrain saves the next column
(0x58cb17) within the candidate rectangle expanded by two tiles.
Native now preserves those stages and consumes the SN168 placement draw
before grid work, once per request. A zero-budget regression exercises
each resume boundary and checks the site and final RNG against a continuous
search through the same world state.

The original controller constructor seeds its periodic rule counter with the
owner ID at 0x595009. The serializer writes that counter at 0x595fed, then
its last update time at 0x59600b. The intervening module's save method
(0x5b2910) writes no bytes. This gives two independent clock checks:

| World time | Positive updates | P2 counter | P3 counter |
|---:|---:|---:|---:|
| 150 ms | 1 | 3 | 4 |
| 6,606 ms | 86 | 8 | 9 |

Both rows equal (owner ID + positive updates) modulo 20. P2's successful
request at 150 ms also identifies which opening frame admitted the full
controller. Native local startup now retains the zero-time world step and
owner RNG wrapper, and begins full computer evaluation on the first positive
step. Direct simulation steps and RMS construction prepasses remain explicit.

Five ordinary native openings with session seed 474 and the aligned world
clock put P2's first foundation at (38,13) at 300 ms. P3 appeared at
(14,73) at 300 ms four times and at (13,73) at 376 ms once. At 150 ms the
native world checkpoint was 10096 versus 15871 in the recording header.
With P3's scan held until 376 ms, the independent x86/native result above
still reproduced (15,73) and its 451 ms foundation. The ordinary runs used
the host clock and their own RNG. The exact original cutoff within the
placement grid and the original scanner entry RNG are still unknown.

At the Windows finish of 3,920.267 s the bounded native rerun still had
both Command Centers, 19/29 workers, 21/47 population and 3,399 landed
attacks. The original finished with a P3 victory.

A second ordinary run played to completion. It followed the recorded
intervals through 3,920.267 s, then reused them after the end of the
recording. P3 destroyed P2's Command Center at 5,443.050 s, after
10,875 landed attacks. That is 25 min 22.783 s later than the original
P3 victory. The tactical host-time budget can change a match between runs.

### Seed 2 opening trace, from scenario loading to the first prefab

The saved Windows world contains four players including Gaia. The SC1
contains eight secondary player records but its header specifies three
enabled players. Counting all eight records in the world added five
per-player RNG wrappers and five entries in the owner-update rotation.
The reader now counts the enabled players and retains higher active or
object-owning slots.

On the Windows results screen, Play Again generated session seed 129
and retained map seed 2. Passive samples of the running executable
(SHA-256 c01d78a039514211a845b41338c6f342e0d9c9b3396c8ff558f05d00ae67420d)
show these world RNG checkpoints:

| Checkpoint | Windows, session 129 | Native, session 129 |
|---|---:|---:|
| After map allocation | 18007 | 18007 |
| After Gaia construction | 4605 | 4605 |
| After the normal players | 19550 | 19550 |
| After importing the scenario and activating its owners | 7105 | 7105 |
| After the admitted zero-time world step | 29429 | 13097 |

The first unaccounted factory in the old import sequence followed the
initial carbon deposits. The static holocron runs two graphics draws and
four controller draws. Gaia animals also need their graphics and controller
constructors. Empire workers run seven draws, scouts eight, and a completed
Command Center runs four before reseeding with its fifth draw. The original
factory controls use captured masters. The exact combination also reproduces
the separately observed Windows checkpoint 7105 on the full 2,040-object map.

The live sample saw both PER counters increment on the zero-time update.
P2 carried an unfinished resource-grid stage from 0 to 75 ms. At 75 ms
P3 traversed resource-grid stage 1 through completed stage 8 and issued
its order during that same update. Repeated asynchronous process reads can
cross a world boundary. These observations use the persisted phase and
success timestamp as well as the world clock. This startup differs from
the seed-474 recording header, which contains one controller visit at
150 ms. Recorded-clock replay now primes its host baseline without injecting
an extra world update. Ordinary local startup still admits its first zero
step when its clock baseline is unset.

For the historical session seed 474, native import gives 26400 before the
first world step. At 150 ms the native checkpoint is 9627, versus 15871 in
the recording. Native records no object-list RNG consumption ahead of its
per-player wraps in this step. The recording captures neither its incoming
per-object CRT state nor the transient placement-grid cursor. At 150 ms it
does preserve P3's tactical phase 18 and last successful build time 0.

Five ordinary seed-474 replay openings put P2 at (48,4) at 300 ms in every
run. P3 placed at (13,73) at 376 ms three times and (15,73) at 300 ms
twice. Windows issued P3's order at 376 ms and drained it at 451 ms.
The bounded duel still had both Command Centers at 3,920.267 s. A separate
completion run reused recorded intervals after that time. P3 destroyed P2's
center at 5,855.749 s (10,114 landed attacks).

### First world update on Desert 2, session 474

A fixed-session Windows restart confirmed the post-import checkpoint of
26400. The first RNG call belongs to Gaia's first holocron (object 1965,
master 285). Its controller calls 419ee5 and restores the returned draw
20713 as the new seed. All five holocrons take that path on their first
visit. They made no such call on the next three observed Gaia visits.

The next calls are at 4217f9. Each animal compares unsigned world time
minus its constructor offset against its retained interval. At 150 ms,
46 animals resampled. At zero, 64 did. Two of the 46 are livestock that
native code previously transferred to P3 before Gaia could visit them.
The native scenario importer now retains the timers it constructs, and
Gaia visits those actors ahead of the ownership transfer.

| Session | First world time | Windows world checkpoint | Native world checkpoint |
|---|---:|---:|---:|
| 129 | 0 ms | 29429 | 29429 |
| 474 | 0 ms | 8395 | 8395 |
| 474 | 150 ms | 15871 | 15871 |

For the 150 ms retries, the debugger set the initial host-clock baseline
and detached before simulation. The passive observer read the world
checkpoint and controller fields over successive updates. One restart
left P2 holding the construction turn at 150 ms. Another completed P2's
order and left P3 in tactical phase 18 with continuation set, grid stage
8, next scan column 5 and last successful construction time 0. P3 resumed
the scan at 300 ms and its foundation appeared at 376 ms. The original
checks its host-time budget between scan columns at 589748 and saves the
next column at 589e8d. The historical recording preserves phase 18 but
does not establish that its cursor also stopped at column 5.

In six ordinary native recorded-clock openings the first prefabs appeared
at (48,4) for P2 and (15,73) for P3, both at 300 ms. A separate native
diagnostic exhausted the host budget at P3's fifth column check. It
resumed at column 5, ordered at 300 ms and placed at 376 ms on the Windows
retry's tile. The native world checkpoint at 300 ms in that control was
12725 versus 28152 in the Windows retry, after the first P2 foundation.
The historical P3 foundation appeared at 451 ms. The release build uses
the host clock without forcing a player's deadline or site.

A separate Windows trace starting at the first live building constructor
(5531a0) counted seven draws per prefab for both owners, ahead of the Gaia
update. In order, the return addresses were 54c454, 423747, 4183d5,
418547, 41856a, 423747 and 423c68. Starting from the shared checkpoint
15871, seven draws followed by the ordinary owner and world wrappers
produce 28152 in the one-foundation retry. The native control took those
wrappers directly and produced 12725. Other foundation graphics and
controller families still need their own constructor evidence.

The extended native seed-2 duel ended with P3 destroying P2's Command
Center at 11179.727 s, after 19394 landed attacks. Windows ended with
the same winner at 3920.267 s. Only the first 3920.267 s have recorded
Windows intervals. The extended run repeated those intervals after that
point. The opening fix improved the first-update RNG and both prefab
sites, while this particular full match finished later than the previous
native run.

### Live prefab foundation and builder role, Desert 2

Checking the two sprite pointers from the Windows factory trace separated
the building's draws from its worker's. Graphic 883 is the standing prefab
(flags 6, one angle). Its facet and sprite take one draw each, then
418320 takes three for the building controller. The final sprite is
graphic 7066, the worker's builder-role standing graphic (flags 7, eight
angles). Its base frame and animation phase take one draw each. A builder
role switch also changes the worker's animation, so native assignment now
uses the existing sprite reset. A foundation without a builder takes five
draws. The integration check assigns a new builder and then reuses it for
another foundation to distinguish those paths.

| Session 474, column-5 pause | Windows world / CRT | Native world / CRT |
|---|---:|---:|
| 150 ms, P3 search suspended | 15871 / 1040125636 | 15871 / 1040125636 |
| 300 ms, P2 foundation at (48,4) | 28152 / 1845028529 | 28152 / 1845028529 |
| 376 ms, P3 foundation at (15,73) | 29225 / 4062785647 | 27468 / 3947646653 |

The Windows values come from the fixed-seed passive capture at frame end.
The native comparison reproduced the Windows search deadline at column
5. The full-match runner uses the ordinary host-time construction budget.

The ordinary seed-2 rerun finished at 3757.217 s with P2 destroying P3's
Command Center after 7639 landed attacks. Windows finished at 3920.267 s
with P3 winning, 163.050 s later. This native run ended inside the original
recorded clock. The previous native run took 11179.727 s and P3 won.
These are individual match outcomes under host-timed AI scheduling.

The desktop smoke test passed. The skirmish suite reported 137 passing
groups before its idle-opponent time assertion failed. Separate compact
fixture runs reached victory at 919.467 s (explored) and 916.233 s
(standard). The existing deadline is 900 s.

### P2 actor updates after P3 places its first prefab

A fresh Windows restart with session 474 and map 2 reproduced the
one-foundation checkpoint 28152 at 300 ms. The debugger supplied host
intervals of 100, 100 and 51 ms for world times 150, 300 and 376 ms,
then traced the original RNG calls during the third update. The independent
passive capture and this traced update ended with the same RNG values.

P3's foundation and builder consumed seven draws. The CRT state after
that command was 554057985. Owner 1's wrapper left 2395 for P2. The
first missing draw was at 419ee5 when P2's Command Center (1955)
looked up nearby objects. The three workers (1957–1959), scout (1963)
and prefab (2109) followed in that order. Only the prefab's secondary
timer drew before its report in this update.

The base action controller starts its sight-report elapsed time and
deadline at 1000 ms each. The selected owner's update adds its accumulated
simulation time. A computer actor reports when elapsed time strictly
exceeds its deadline. The callback restores a saved draw around the
spatial lookup, restores another around owner notifications, then samples
a new interval of 4000–4999 ms. The native change models this RNG and
timer behavior for actors with initialized controller clocks. AI knowledge
still uses the engine's existing visibility handling.

| One-foundation opening | Windows world / CRT | Native world / CRT |
|---|---:|---:|
| 300 ms | 28152 / 1845028529 | 28152 / 1845028529 |
| 376 ms | 29225 / 4062785647 | 29225 / 4062785647 |
| 451 ms | 21980 / 1440484358 | 4516 / 296002435 |

The native diagnostic held P3's scan at column 5 on the first turn.
P3 placed prefab 2110 at (15,73) at 376 ms. The ordinary match uses the
host-time scheduler without the diagnostic pause.

A native diagnostic also matched the incoming CRT value at each of the
six P2 sight reports. In the ordinary full-match rerun P3 destroyed P2's
Command Center at 5027.182 s after 9426 landed attacks. The recorded
Windows match ended at 3920.267 s with the same winner. The native runner
repeated the recorded intervals after that time. The preceding native run
had P2 winning at 3757.217 s.

The desktop smoke test passed. The skirmish suite reported 137 passing
groups before the existing 900 s compact-match assertion failed. Separate
runs on the explored and standard compact maps ended in AI victories at
926.100 s and 921.333 s, respectively.

### Scout Stop and herd capture at 451 ms (Desert 2, session 474)

The Windows command trace showed both scouts receiving a tactical gather move
(724) with destination (-1,-1,-1) and range 4. The movement action retained
those coordinates during preparation. At 451 ms, Stop (opcode 1) cleared
each movement action before that scout received its exploration order (705).
Objects 1963 and 1964 each changed from walking graphic 6503 to standing
graphic 6500. Each change consumed two CRT draws before Gaia's update.
Stopping an actor already showing its standing graphic preserved the sprite.

The original phase 7 routine (5ab090) samples existing group members for
gather destinations before it fills vacancies. A new group therefore retains
the constructor's unset destination on its first pass. The native controller
now samples its first recruit on the next admitted turn. It retains the
walking graphic while the unset movement request is pending. Route solving
for an unset destination beyond that pending state remains unverified.

Windows also captured neutral Banthas recursively. After the first transfer,
5657f0 scans visible tiles in a clipped three-tile square, with original X
as the outer loop. A newly owned animal gains its recipient's line of sight
and can immediately reveal another neutral animal. Both engines transferred
2023, 2024, 2022 and 2025 in that order. On P3's scheduled turn, each animal
changed from walking graphic 5 to standing graphic 1 before its sight report.
The native initial captor choice and the AI order to bring livestock home
still use the existing distance-based policies.

| World time | Windows checkpoint / CRT | Native matched opening |
|---|---:|---:|
| 150 ms | 15871 / 1040125636 | 15871 / 1040125636 |
| 300 ms | 28152 / 1845028529 | 28152 / 1845028529 |
| 376 ms | 29225 / 4062785647 | 29225 / 4062785647 |
| 451 ms | 21980 / 1440484358 | 21980 / 1440484358 |
| 526 ms | 32668 / 2140948907 | 17192 / 1126741300 |

The Windows values come from passive sampling. Separate debugger restarts
identified the command and sprite callbacks. Host-time budgets changed
which opening these restarts took. In 20 release openings with the recorded
clock and ordinary placement budgets, five matched all four checkpoints
through 451 ms. All five placed P2's prefab at (48,4) at 300 ms and P3's
at (15,73) at 376 ms. Fourteen placed both prefabs at 300 ms. One reached
the 376 ms checkpoint and diverged at 451 ms.

In the ordinary full-match rerun P3 destroyed P2's Command Center at
6946.610 s after 13,247 landed attacks. P3 won the Windows recording at
3920.267 s. The native match ran 3026.343 s longer, repeating recorded
clock intervals after the recording ended. The preceding native finish
was 5027.182 s. These figures compare individual runs.

The desktop smoke test passed all 60 frames, including effects and streamed
music. The skirmish suite reached the existing 900 s compact-match limit
after 137 passing groups. With a longer observation window the AI won the
explored compact map at 918.267 s and the standard map at 941.700 s.

### Gaia's second turn at 526 ms (Desert 2, session 474)

The Windows debugger caught five calls to the same nearby-object lookup
(41bc8a → 419ee0) from Gaia's idle holocrons, objects 1965 through 1969,
in list order. Each call saved one CRT draw and restored that value as its
seed. A separate passive Windows run captured 21980 on entry and
32668 / 2140948907 on exit. Starting from 21980, the five lookups followed
by the three player wrappers and the two world-tail draws reproduce both
exit values. The native importer previously armed this lookup only once.
It now runs for each idle, visible-in-world Gaia holocron on Gaia's selected
turn. A single-relic scenario checks three such turns and the intervening
owner visits.

Five of 20 ordinary release openings matched all nine sampled world and CRT
values from 150 through 827 ms. Twelve first diverged at 300 ms and three at
451 ms. The next difference for the five matched openings was 902 ms.
Windows entered that update at 16382 and consumed only the player and
world-tail draws, reaching 15760 / 1032849194. Native reached 1718 / 112593294.

P3 won the full native match at 6915.511 s after 10,832 landed attacks.
The recorded Windows finish was 3920.267 s. The native runner reused the
recorded clock intervals after that point. Desktop rendering and audio smoke
checks passed. The skirmish suite passed 137 groups before reaching the
existing 900 s compact-match victory deadline.

### Gaia animal timers at 902 ms (Desert 2, session 474)

At 902 ms the original advanced from world seed 16382 to 15760 and CRT
state 1032849194 using only the three player wrappers and two end-of-update
draws. The native simulation was also renewing expired idle animal timers
during other owners' visits. Idle Gaia controllers now advance those timers
only when Gaia is the scheduled owner. A herd-animal regression covers
timer expiry and the intervening owner visits.

Eight of 20 release openings matched the world seed and full CRT state at
all 13 sampled updates through 1127 ms (7552 / 2642440967). Those eight
first diverged at 1202 ms, reaching 6593 / 432114703 against the original
21568 / 1413518720. The other twelve first diverged at 300 ms.

P3 won the full rerun at 6157.215 s, with 8647 landed attacks and only P3's
Command Center standing. This run finished 758.296 s earlier than the
holocron-only run and 2236.948 s later than the recorded Windows game.
The native runner repeated the recorded clock intervals after the Windows
finish. This single match does not establish a typical finish time.

Rendering, effects and streamed music passed the 60-frame smoke test. The
skirmish suite passed 137 groups before failing its existing 900 s victory
deadline. In a separate run with a longer cutoff, the compact AI won at
918.267 s on the explored map and 941.700 s with fog.

### Distinguishing owner scheduling from RNG agreement at 300 ms

Forty fresh release openings used map 2, session 474 and identical world
intervals. The observer sampled both owners' tactical phase, current owner,
remaining budget and placement cursor after each completed world update.
All forty reached 15871 / 1040125636 at 150 ms.

| Tactical state at 150 ms | Runs | Foundations at 300 ms | World / CRT at 300 ms |
|---|---:|---|---|
| P2 held phase 18, P3 still at phase 0 | 22 | P2 only | 28152 / 1845028529 |
| P2 finished, P3 held phase 18 | 18 | P2 and P3 | 18567 / 1216840773 |
| Windows passive reference, P3 held phase 18 with next column 5 | 1 | P2 only | 28152 / 1845028529 |

All forty native budgets were exhausted with **no saved placement grid**.
Even the 22 runs with matching RNG had spent their first tactical turn
differently from this Windows opening. P2's prefab was at (48,4) throughout.
In the two-foundation branch, P3's was at (15,73). The first visible RNG
difference follows the earlier queueing of P3's foundation. The trace
does not justify changing its constructor or forcing a specific column.

### Idle Command Center target search at 1202 ms

The Windows debugger caught the human observer's Command Center (2102,
master 109) making an empty target search before the player wrappers. The
controller at 5b79e0 sets a base interval of 1000 ms. Its call to 41e410
sets the deadline to 750 plus the next draw modulo 500. The owner update
checks accumulated elapsed time strictly against that deadline. The lookup
at 41a169 calls 419ee0, which saves one draw and restores it as the seed.

The debugger restart had a different incoming world seed. Independently,
applying the traced lookup to the passive recording's incoming 7552,
then applying the three owner wrappers and the world tail, reproduces the
recorded 21568 / 1413518720. The native importer already consumed the
constructor draw, but discarded its value. Imported completed Command
Centers now use that interval for their idle target search. A human-owned
fixture checks both RNG states through repeated empty searches.

In 40 fresh ordinary release openings, nine matched all 14 sampled world
and CRT values through 1202 ms. Those nine reached 4525 / 296584873 at
1278 ms, versus 27497 / 3949572770 on Windows. Nineteen first diverged
at 300 ms and twelve at 451 ms. The controller-state comparison above
remains necessary even when all sampled RNG values match.

A further live debugger run reproduced the incoming seed 21568 at 1278 ms.
On P2's turn, both traces agree through Command Center 1955's secondary
timer and target lookup. Windows then renewed prefab 2109's timer. Native
first renewed worker 1958's timer (last reset 102 ms, interval 1151 ms).
The worker had no native movement, construction or resource order. Removing just this
extra draw in the arithmetic reproduces both Windows exit values. The
trace does not establish the worker's corresponding Windows task state.

P3 destroyed P2's Command Center at 10500.357 s in the full native rerun,
after 24221 landed attacks. The recorded Windows P3 finish was 3920.267 s.
The native runner repeated recorded world intervals after that finish.
The previous native finish was 6157.215 s. Each figure describes one game
with host-timed AI scheduling.

The 60-frame rendering, effects and streamed-music smoke test passed. The
skirmish suite passed 137 groups before its existing 900 s compact-victory
deadline failed. With an extended cutoff, the compact AI won at 918.267 s
on the explored map and 941.700 s with fog.

### Worker 1958 at 1278 ms (Desert 2, session 474)

A live Windows restart entered the update with the reference seed 21568.
The owner callback visited all three starting P2 workers. Workers 1957
and 1958 had command, task and target all set to -1. Worker 1959 held
command 702, construction task 602 and target 2109. Native likewise had
1959 building the prefab and no order on 1958. Worker 1958's original
timer fields were 102 / 1151, so its deadline had already passed.

The workers' controller table (666000) dispatches slot +e4 to 5b3df0.
That override only handles command 700 with an unset target and returns 9.
It never calls the base timer routine. The Command Center and prefab use
420e20 in the same slot. Both renewed their timers on this P2 turn.
Native now reserves that base timer update for non-workers. Worker
construction still consumes the initial timer draws, and computer sight
reporting still runs. The regression runs two worker prototypes under an
active computer personality beyond their initial deadlines.

The focused regression failed on the previous engine and passed with the
worker callback correction. In 40 release openings, fourteen matched all
15 passive Windows checkpoints from 150 through 1278 ms, including world
27497 and CRT 3949572770 on exit. The other 26 first diverged at 300 ms.
All fourteen first differed at 1353 ms, native 5615 / 2515471657 versus
Windows 15208 / 996680997. This comparison covers sampled RNG values.

P3 destroyed P2's Command Center after 5873.478 s and 10326 landed
attacks. The Windows recording ended with P3 winning at 3920.267 s, a
1953.211 s gap. The previous native run took 10500.357 s. The native
runner repeated the recorded host intervals beyond the Windows finish.
These timings compare individual matches under host-timed AI scheduling.

At 1353 ms native P3's captured Banthas were walking. Windows retries
with different incoming RNG states showed three of them (2023, 2024 and
2025) with unset tasks and expired timers. Applying three ordinary draws
after P3's Command Center lookup reproduces the passive Windows checkpoint.
The individual herd callbacks still need a trace with the same incoming
RNG before this can establish a shared gameplay fix.

Rendering, effects and streamed music passed the 60-frame smoke check.
The skirmish suite passed 137 groups before its existing 900 s
idle-opponent victory assertion failed.

### Captured Bantha movement and actor timers at 1353 ms (Desert 2, session 474)

On a Windows restart with the reference world intervals, all 15 outgoing
world seeds through 1278 ms matched the earlier passive recording. The
next update entered with 27497 and exited with world seed 15208 and CRT
state 996680997. This restart set the session seed and paced the clock.
The game produced each world RNG state itself.

All four actors had command, task and target set to -1. Their underlying
herd action continued independently. On P3's turn, 4217f9 renewed expired
timers in visit order. Native previously used the walking state to suppress
this callback. The native update now polls it on the autonomous livestock
approach as well. The values below are milliseconds. Positions use original
map coordinates at the end of the update.

| Object in visit order | Last poll / interval before | Last poll / interval after, both engines | Windows position | Native position |
|---:|---:|---:|---:|---:|
| 2023 | 150 / 973 | 1353 / 834 | 4.9591, 80.6148 | 5.4195, 80.6176 |
| 2024 | 150 / 903 | 1353 / 876 | 4.7096, 79.5124 | 5.0192, 79.4297 |
| 2022 | 150 / 1216 | 150 / 1216 | 1.9732, 78.5000 | 2.4040, 78.7826 |
| 2025 | 109 / 1193 | 1353 / 828 | 3.8607, 76.7164 | 4.3015, 77.0047 |

All four native animals moved during the first 150 ms. On Windows, 2023,
2024 and 2022 first moved at 752 ms and 2025 at 827 ms. During the 1353 ms
update, 2024 stayed still on Windows while the other three advanced 0.0525
tile each. Native advanced all four. A separate passive opening identified
the original herd action at vtable 663f50. Its state 6 update at 565180
checks capture and can choose an Animal Nursery (319) or a Command Center /
Food Processing Center (109/68). At 565342 it dispatches the home move.
This is an autonomous herd action, distinct from a worker gathering livestock.
A further passive sample caught object 2023's herd action installing its
movement child (vtable 654d5c) in state 3. The child advanced to state 4
on the next world update while the animal remained stationary. It first
moved on the following update. Native dispatches a solved path directly.
The native movement start, route and obstruction handling still differ.

| Full seed-2 match | Winner | End time | Landed attacks (native) |
|---|---|---:|---:|
| Windows recording | P3 | 65:20.267 | — |
| Native, original full-match clock intervals | P2 | 44:27.108 | 3036 |
| Native, verified opening intervals then full-match intervals | P2 | 38:28.176 | 2341 |

The full-match recording used 1351 ms on step 16. The checkpoint capture
used 1353 ms. For the last row the runner replayed the captured first 17
intervals, checked both RNG values at 1353 ms, then continued with the
full-match interval sequence from step 18. The scenario, session seed and
engine were identical. AI time budgets still use host time.

A second Windows run observed the animals without debugger breakpoints
during simulation. At 1353 ms all four positions, timer intervals and the
outgoing RNG matched the call trace. Across two batches of 40 native
openings, 12 matched all 17 sampled RNG pairs through 1428 ms. The other
68 first differed at 300 ms (36 runs) or 451 ms (32 runs).

The moving-livestock regression failed on the previous engine and passed
after the fix. The desktop smoke check passed 60 frames, effects, music
and looping. The skirmish suite passed 137 groups before the existing
900-second idle-opponent victory assertion failed. Local evidence includes
`seed2-1353-windows-matched.log`, `seed2-1353-native-movement.log`,
`seed2-1353-duel.log` and `seed2-1353-verified-opening-duel.log`.

### Captured herd movement children and first displacement (Desert 2, session 474)

The parent herd action installs a child in state 3. Preparation advances the
child to state 4. Movement consumes an available route on a later world step.
On the recorded opening clock the P3 ownership reset discarded the first
child at 451 ms while its animal was still at spawn. The next parent update
installed the herd action, which requested another movement child. Preparing
this child at 677 ms did not displace the animal during that update.

Windows evaluates the owner path allowance at 4a49b9 and charges successful
admission at 4a49d4. At 677 ms P3 began with six attempts. The trace counted
two for 2023, one for 2024, two for 2022 and one for 2025. Animal 2025 then
requested its next leg, received a denial at count six and retried at 752 ms
after the owner counter reset. These admissions were observed at the original
call sites, independently of the actor timer RNG.

| Bantha in visit order | First displacement on Windows | First displacement in Galactic Genie | Position difference at 1353 ms, before → after (tiles) |
|---|---:|---:|---:|
| 2023 | 752 ms | 752 ms | 0.460 → 0.094 |
| 2024 | 752 ms | 752 ms | 0.320 → 0.263 |
| 2022 | 752 ms | 752 ms | 0.515 → 0.143 |
| 2025 | 827 ms | 827 ms | 0.527 → 0.009 |

All 40 native opening runs matched these first-displacement times. Ten also
matched all 17 world/CRT checkpoints through 1428 ms. Eighteen first
diverged at 300 ms and twelve at 451 ms.

Native herd children share a per-owner search allowance and retain unfinished
work across updates. They use the native short approach and region solvers.
Windows first searches a coarse block graph, simplifies its waypoints, and
can run a local search or start another leg. At 677 ms its retained route for
2023 went via (8.5,81.5) and its route for 2025 via (8.5,79.5). For 2024
it removed a collinear waypoint and ran the short search on the same attempt.
The native corridor check and solver produce different headings. Other
native movement controllers still use their existing path admission. In
particular, Windows charged the scout against the same allowance at 451 ms.

The focused regression uses four long approaches to a home on a separate
map and verifies that the fourth animal starts one update after the first
three. The previous engine fails the stationary-on-capture assertion.
Local traces include `seed2-child-budget-windows.log`,
`seed2-child-nodes-windows.log`, `seed2-child-matched-opening.log` and
`seed2-child-openings.txt`.

| Full seed-2 match | Previous native winner / time | Current winner / time | Current landed attacks |
|---|---|---|---:|
| Windows reference | — | P3 / 1:05:20.267 | — |
| Native, full-match intervals | P2 / 44:27.108 | P3 / 2:16:10.874 | 11411 |
| Native, verified opening then full-match intervals | P2 / 38:28.176 | P3 / 1:19:50.544 | 6685 |

P3 destroyed P2's Command Center in both native runs. The verified-opening
run finished 14:30.277 after Windows and the ordinary run finished
1:10:50.607 after Windows. The runner reuses recorded host intervals beyond
the Windows finish. Host-time AI budgets also vary between runs, so these
two results do not isolate the herd change's effect on the winner.
The desktop smoke check passed 60 frames, effects and streamed music.
The skirmish suite passed 137 groups before its existing 900-second
idle-opponent victory assertion failed.

### Scout 1964 yields Bantha 2024's waypoint (Desert 2, session 474)

Windows scout 1964 installs its route at 451 ms and first displaces at
526 ms. When it crosses the herd, caller 4a5c47 invokes 4a3f10 on the
higher-ID Bantha with a delay of 0.5 seconds. The Bantha takes its
already scheduled fourth step at 977 ms. Its path wrapper retains the
waypoint and decrements the wait to 0.425 seconds on that update and
0.049 seconds at 1353 ms. The movement controller reports zero speed
during the hold. Another Windows opening took a different heading at
977 ms and received the same yield from the same scout.

The short-path solver 4aa650 found one obstruction on the line from
(4.5,79.5) to the home center (14,82). It used worker 1961 at (8.5,80.5)
and the two master radii, 0.20 and 0.35 tiles. Its first candidate is
perpendicular to that line and offset from the worker by
(0.20 + 0.35) × sqrt(2) tiles. Testing both legs accepted
(8.6979494,79.7477951). Galactic Genie now uses this bend on eligible
short herd approaches and admits the explorer's first waypoint before
moving. A crossing exploration route can delay higher-ID friendly walkers
that moved since route creation. Native collision registration, multi-object
replanning and the final building approach still differ from Windows.

| Bantha 2024 at 1353 ms | Original map X | Original map Y |
|---|---:|---:|
| Windows reference | 4.70963478 | 79.51235962 |
| Previous native | 4.97215271 | 79.53149414 |
| Native with matching opening | 4.70962524 | 79.51235962 |

Across 40 native openings, ten matched both recorded random states through
1428 ms. All ten held from 977 ms and reproduced the checkpoint to within
0.000010 tile. All 40 reproduced the four first-movement times. In the 30
openings with an earlier RNG difference, 25 reproduced the hold, four took
the fourth step one update later and one continued walking at 1353 ms.
These counts come from separate scenario starts. The Windows yield trace
and solver trace were also collected on separate starts.

The translated herd fixture checks the first displacement, and an
independent scout/worker crossing checks the committed step, six
stationary updates, and resumption. Local captures include
`seed2-2024-windows-yield.log`, `seed2-2024-windows-bend.log` and
`seed2-2024-final-openings.txt`.

| Full seed-2 match | Winner | Finish | Difference from Windows | Landed attacks |
|---|---|---:|---:|---:|
| Recorded Clone Campaigns | P3 | 1:05:20.267 | — | — |
| Galactic Genie, full-match intervals | P3 | 1:37:31.842 | +32:11.575 | 10019 |
| Galactic Genie, RNG-checked opening then full-match intervals | P2 | 3:16:56.666 | +2:11:36.399 | 18564 |

Both native matches finished by destroying the opposing Command Center.
The second runner required both original RNG values at 1353 ms before
continuing. At 8220 seconds P2 had five workers to P3's thirty. By
10860 seconds it had fifteen to P3's one. Matching the livestock movement
and opening RNG leaves later economy, combat and scheduling differences.
Beyond the Windows finish the harness repeats recorded clock intervals.

The desktop smoke check passed 60 frames, menu navigation, effects and
streamed music. Both new gameplay fixtures passed. The broader suite
again reached the existing idle-opponent victory deadline and failed it.

### Seed 2 economy after 1,353 ms — first prefab work

For Desert 2, session 474, the opening probe samples both players' four
stockpiles, the six initial workers' carried resources, and the two
prefabs' hit points after each world update. In the previous native build
the first difference in those fields was P3's prefab (2110) at 2,330 ms.
It went from 1 to 3 HP while the Windows builder was still walking.
Both players still held 150 food, 175 carbon, 250 ore and 100 nova.

The original build action passes its DAT task 101 work range to the
movement child at 565fd9–56602e. Both builder roles use 0.1 tile.
On an unobstructed approach the builder heads toward the center. P2's
builder approaches around a tree, turning at the corner expanded by
the worker's collision radius. The Windows action spends an update
entering state 7 before crediting work. At 556570–5565a5 the foundation
adds HP for the credited work, including on its first tick, and caps
the result at maximum health. A 75 ms tick on an 800 HP, 20 s prefab
therefore takes it from 1 to 4 HP.

| First work on a prefab | P2 at (48, 4) | P3 at (15, 73) |
|---|---:|---:|
| Previous native, opening RNG verified | 3,455 ms | 2,330 ms |
| Updated native, opening RNG verified | 3,980 ms | 3,380 ms |
| Live Windows, opening RNG verified | 3,980 ms | 3,380 ms |
| Live Windows, both foundations placed at 300 ms | 3,980 ms | 3,305 ms |
| Live Windows, both foundations placed at 376 ms | 4,055 ms | 3,380 ms |

The matched Windows run reproduced the opening by controlling the host
time available to the initial placement search and pausing P3 at its
fifth scan column. The debugger restored the ordinary budget after that
first world update. It also supplied the recorded simulation intervals.
The game generated the orders, sites and random draws. Both engines
placed P2's prefab at 300 ms and P3's at 376 ms, with world/CRT states
15208/996680997 at 1,353 ms and 27067/1773916612 at 1,428 ms.
The RNG streams next differed at 1,503 ms.

Construction health, both stockpiles and all six worker cargo values
agreed through 8,710 ms (absolute tolerance 0.002). Both command centers
trained a worker, with elapsed progress within 0.09 ms across 200
owner/update samples. Four workers' role IDs first differed at 5,106 ms.
At 8,785 ms Windows worker 1958 had collected 0.02925 carbon. The native
worker still had empty cargo and was walking to tree 2068. The local
evidence includes `seed2-builder-windows-matched.log`,
`seed2-builder-after.log` and `seed2-builder-matched-comparison.txt`.

The original full-match save provides an independent later check. At
6,606 ms its prefab HP was 109.12 for P2 and 127.12 for P3. At the
nearest native update (6,608 ms) the old values were 129.12 and 174.12.
The updated values are 109.12 and 133.12. The original recording also
dispatched P3's foundation later than the matched-opening retry.
The regression fixtures cover the first movement update with and without
a tree, the first work credit, builder replacement, and the work rate
after three builders reach a factory.

| Full-match clock | Winner | Finish | Landed attacks |
|---|---|---:|---:|
| Recorded Windows match | P3 | 1:05:20.267 | — |
| Native, full-match intervals | P2 | 1:52:10.720 | 10,884 |
| Native, RNG-checked opening then full-match intervals | P2 | 1:37:58.735 | 6,655 |

Both native duels ended with P2 destroying P3's Command Center. Host-time
AI budgets can vary between fresh starts. After the recorded Windows
finish the runners repeat its clock intervals. The skirmish suite passed
137 test groups, and the installed app passed its menu, 60-frame render
and audio smoke checks.

### Seed 2 civilian assignments and first gather actions

Two fresh original openings reproduced world RNG 15208 and CRT state
996680997 at 1,353 ms. At 5,106 ms, the original task records showed
P2 workers 1957 and 1958 assigned to tree 2068, P3 worker 1961 to owned
Bantha 2024, and P3 worker 1962 to tree 2076. Their role IDs were 123,
123, 590 and 218. These are task and target IDs read from the running
Windows game. The local traces are `workers-win-65.log` (roster and
stocks) and `worker-actions-68.log` (action children, health and cargo).

The native tactical AI now allocates gatherers on its scheduled turn.
It retains its position in the civilian roster when the host-time budget
expires. On three RNG-matched runs with cached terrain regions, all four
workers chose the original targets. Workers 1957, 1958 and 1961 changed
roles at 5,106 ms. Worker 1962 changed at 5,181 ms. These runs used
the recorded update intervals and accepted 3 of 12 openings.

The Windows herder remained at (8.5, 80.5) while the Bantha moved home.
At 10,436 ms the gather action resumed pursuit. At 12,012 ms it created
an attack child, which reached its attack state at 13,962 ms. The hit
landed at 14,413 ms, the animal entered its death state at 14,488 ms,
and the first food credit was 0.02475 at 14,788 ms. Before introducing
the wait for livestock, native worker 1961 received that credit at
6,758 ms in all three accepted runs.

Native felling now routes a worker toward the standing tree's footprint
and checks the corner of a coworker already at work. On the original
two-worker assignment the first hit landed at 7,434 ms, the second at
8,410 ms, and worker 1958 collected 0.02925 carbon at 8,785 ms.
Worker 1958's measured positions through that transfer were within
0.0001 tiles of Windows. A translated two-worker fixture exercises both
the clear approach and the bend.

Native livestock work now waits for the herd, approaches to strike, and
uses the shepherd's attack graphic, reload time and damage. Across four
RNG-matched samples (20 starts), worker 1961 first carried 0.02475 food
at 14,788 ms in all four. The detailed action replay also matched the
Windows hit at 14,413 ms. The herder's final position still differed:
the Bantha had taken a different route to the Command Center.

Opening RNG agreement does not guarantee identical gather assignments.
Two of those four samples produced the original four targets. In the
other two, worker 1958 received its assignment one update later and
chose tree 2069. By then worker 1957 had both a gather reference and a
movement-child reference to tree 2068. Both engines' carbon selectors
skip a tree with more than one reference. The per-worker host-time
budget poll was not recorded in those samples. P3 worker 1962 credited
its first carbon at 9,610 ms in all four native runs and at 9,535 ms in a
separate Windows trace with the matched opening.

Immediately after tree 2068 fell, both original workers requested a
zero-range move to its center. Their measured edge distances were
0.01060 and 0.05526 tiles. Both requests succeeded. Worker 1958's route
reported completion immediately, and worker 1957's stayed active for one
step. Native worker 1957 credits carbon at 8,785 ms in the shared-tree
case. Windows first credits that worker at 8,860 ms. The later collision
trace below records one 0.0600-tile step by worker 1957. Worker 1958
completes without displacing. The Windows route and action traces are
retained locally with the economy samples.

| Seed 2 full-match run | Winner | Game time | Landed attacks |
|---|---|---:|---:|
| Clone Campaigns on Windows | P3 | 1:05:20.267 | — |
| Native, recorded full-match intervals | P3 | 59:21.283 | 2,969 |
| Native, RNG-checked opening | P3 | 55:20.354 | 7,201 |
| Native, RNG-checked opening repeated without concurrent test jobs | P3 | 1:02:45.330 | 6,905 |

All three native runs ended with P2's Command Center destroyed. The
same winner across these runs does not establish identical battles.
The release skirmish suite passed 137 test groups. The desktop smoke
test completed 60 update/render/present frames and verified effects,
streamed music and the end-of-track loop using SDL's dummy drivers.

A separate 90-second comparison gives a reproducible construction
difference worth following. Three more native openings passed the
1,353 ms RNG check and assigned worker 1958 to 2068. All three placed
P3's second prefab at (23,81) and P2's at (46,4), at 51.061 and 51.137
seconds respectively. The Windows full-match recording dispatched
those orders at 51.059 and 51.135 seconds, to (23,81) and **(56,12)**.
These compare native foundation appearance with Windows command dispatch.
The full recording and controlled openings already differ in initial
P3 prefab timing, so the later site difference alone cannot identify a
fault in the placement scorer.

### Seed 2 — why P2's second prefab moved from (46,4) to (56,12)

At the original search origin (47,13), both sites had four cells worth
120 each and a squared distance of 82. On native inputs the original
x86 scan reproduced all eight native results, including every validation
request and tie draw. The difference lay in the answer to one of those
requests. In Windows the scanner preferred (46,4) over (45,4), then asked
the master placement validator about **(46.5,4.5)**. It returned code 6
and blocker ID 2109, the first prefab at (48,4). The candidate clearance
and the existing prefab both have half-extents (1,1). Their rectangles
overlap by half a tile along X. The old native check snapped to (46,4)
first, where the two rectangles touch without overlapping.

Windows subsequently accepted (56,11) and then (56,12), which is closer
to the search origin. The validator approved (56.5,12.5). The native AI
now passes the continuous, rotated candidate position into its shared
placement validator, then snaps the chosen site to place the foundation.
The four-way translated regression fixture rejects overlap on the two
negative-axis approaches and permits placement on the two positive-axis
approaches. It failed against the previous implementation. With the
corrected checks, the search picked (56,12) on four independent input
states, including the previously failing native seed and the observed
Windows scan seed.

The live debugger's extended placement deadline allowed the entire Windows
scan to be observed. The independent recording supplies the reference
finish time and the build order stamped at 51,135 ms. Local evidence is
in `seed2-second-prefab-2026-11-25/second-p2-shapes-69.log`.

A separate original trace caught the human observer's idle Command Center
(2102) renewing its secondary timer at 1,503 ms. The native simulation
previously polled it only for computer players running an AI script.
With the shared owner-turn fix, the matched opening reaches the original
world checkpoint 21707 and CRT state 3570127721 at 1,503 ms. At 1,578 ms
the next known difference is P2 scout 1963's timer during exploration.

Eight additional RNG-checked, 65-second scenario starts all placed the
two second prefabs at (56,12) for P2 and (23,81) for P3. The P2 food
processor was at (37,13) in five starts and (37,12) in three, compared
with (37,14) in the original recording. The P3 processor matched the
recorded (4,83) twice and was at (4,81) in the other six.

| Full match | P2 second prefab | Game time at result | Winner |
|---|---|---:|---|
| Original Windows recording | (56,12), order stamped 51.135 s | 1:05:20.267 | P3 |
| Native with recorded full-match intervals | (56,12), foundation at 51.135 s | 50:52.024 | P3 |
| Native with RNG-checked opening | (56,12), foundation at 51.137 s | 46:14.999 | P3 |

Both native games ended with P3 destroying P2's Command Center. The
previous native runs on the same two clock profiles finished at 59:21.283
and 55:20.354 respectively. These runs reproduce the construction decision
but finish earlier than both the prior samples and the Windows recording.
Host-time AI scheduling varies between runs, so these times cannot
isolate how much the single site affects the outcome. The skirmish suite
passed 137 test groups, and the desktop smoke check passed 60 rendered
frames, effects and streamed music.

### Seed 2 — P2 scout's secondary timer at 1,578 ms

On the P2 update from 1,503 to 1,578 ms, the original scout (1963,
master 550) retained Explore command 705, task 605, and target ID −1.
Its explore action (4) was in state 11 with a movement child (1) in
state 4. The actor controller still called the base task handler. Its
secondary timer had last renewed at 344 ms with a 976 ms interval, so
the 1,234 ms elapsed qualified for renewal. The draw from CRT state
5388 produced 17633 and a new interval of 883 ms. The next P2 turn
visited the same moving action before expiry and consumed no renewal draw.

Native had the correct old interval but skipped the poll while the
explorer was walking. Active exploration orders now use the shared
secondary timer on their owner's scheduled turn. A moving-scout
regression fixture failed with the old code and passed after the fix.
Six accepted control openings before the change produced world/CRT
18403/3353546565 at 1,578 ms. The corrected comparison produced the
original 3160/2354593482, and both states continued to match on every
sample through 2,255 ms. The first difference in the detailed trace
was at 2,330 ms (native 5041/2477864970, Windows 1140/74712993).

Both full native reruns kept the second prefabs at (56,12) and (23,81).
On the recorded full-match intervals, P2 placed its Food Processing Center
at (37,14) at 61.640 s, the original recorded site and order timestamp.
On the RNG-checked opening clock P2 placed it at (37,12) at 61.717 s.
Six additional corrected openings passed the 1,578 ms checkpoint; three
chose (37,12) and three chose (37,13). On six pre-fix control openings
one chose (37,12) and five chose (37,13). These are sample counts, not
probabilities. P3's processor sat at (4,81) in both full runs, versus
(4,83) in the recording.

A separate live Clone Campaigns search found a score of 960 at each site
from (37,11) to (37,15). It admitted (37,12), kept it on the even tie
draw 8092 at (37,13), then accepted (37,14) on the odd draw 10537.
The Windows debugger used an extended search deadline for this measurement.
The site and time in the preceding comparison come from the independent
recording. The completion logs, timer trace, and placement captures are retained
locally under `seed2-scout-1578-2026-11-25`.

Three corrected-build diagnostic runs reproduced each P2 site. For the
ties at (37,13) then (37,14), draws 25236/4364 kept (37,12),
15379/12492 promoted (37,13), and 9350/6393 selected (37,14). All three runs
matched the Windows RNG at 1,578 ms. The recordings establish why these
local scan outcomes differ even after the scout correction.

A follow-up capture isolated the 2,330 ms difference to Gaia. In both
engines actor 2050 (master 1364) renews its timer and leaves CRT state
0x0194d082. Windows then draws 29776 for a wander check and advances to
0xf450b53d without moving. Native visits the next actor without that draw.
Later in the same pass, Windows Bantha 2084 also makes a target lookup
that saves and restores a draw. P2's scout does not draw on this update.

| Seed 2 full match | P2 first Food Processing Center | Winner | Finish | Landed attacks |
|---|---|---|---:|---:|
| Clone Campaigns recording | (37,14) at 61.640 s | P3 | 1:05:20.267 | — |
| Native, recorded clock intervals | (37,14) at 61.640 s | P3 | 3:58:34.889 | 27,876 |
| Native, RNG-checked opening | (37,12) at 61.717 s | P3 | 46:32.725 | 2,926 |

Both native games ended with P2's Command Center destroyed. On the
recorded clock, the native game continued using repeated intervals after
the Windows finish. It ended 2:53:14.622 later than Windows. The run with
the RNG-checked opening finished 18:47.542 earlier. These are individual
match results; they do not isolate the scout change's effect on finish
time. Six additional short reruns matched the 1,578 ms checkpoint and
split evenly between (37,12) and (37,13). The skirmish suite passed 137
test groups and the desktop smoke test passed 60 render frames, effects,
and streamed music playback.

### Seed 2 — Gaia wildlife and livestock at 2,330 ms

The original scenario constructor gives each animal a separate primary
deadline. Ronto 2050 drew 2,254 ms and its neighbor 2051 drew 2,415 ms.
At 2,330 ms, 2050 renewed its secondary timer first, then declined a
wander on roll 29,776. At 4,730 ms the same animal accepted the roll
and requested (48.5,31.5) from (49.5,31.5), in original map axes.

Bantha 2084 had a 2,257 ms primary deadline and performed a nearby-unit
lookup at 2,330 ms. Its neighbors 2083 and 2085 had deadlines of
2,576 and 2,676 ms and did not search. The original restores the lookup's
saved random draw as the new seed. Scenario loading now retains these
per-animal deadlines. Random-map games also restore the timers from the
object's placement draws. The forest and flat-map herd fixtures check the
individual live timers and the original end-of-generation RNG state.

On six native openings checked against the same initial RNG and world
steps, every sampled world checkpoint and CRT state from 1,353 through
2,780 ms matched Windows, including 1140/74712993 at 2,330 ms. The first
difference on all six was at 2,855 ms. By then P3 owned Banthas 2023 and
2024. Both animals searched on that P3 update in the original.

The captured-herd correction retains the time already accumulated on
Gaia's turn and advances the same clock on the new owner's scheduled
turn. An automatic return to the Command Center permits the lookup.
An explicit move keeps accumulating time and defers the lookup. In the
Windows trace, both Banthas had accumulated 3,005 ms by 2,855 ms, beyond
their individual 2,960 and 2,858 ms deadlines. The two lookups reseeded
the CRT to 0x7348 and then 0x789c. Native now reaches 27485/1801310276
on that update. Six further openings match all 25 sampled RNG pairs from
1,353 through 3,155 ms. At 3,230 ms, two P3 animation draws in the
original account for the entire difference (native 5502/360634361,
Windows 20535/3493297054). The Gaia draws on that update still match.

Wildlife uses the same point-movement action as the original tactical
command. For Ronto 2050, the Windows trace records a stationary dispatch
at 4,730 ms, a stationary preparation frame, then four displacement frames.
An isolated native actor reproduces that sequence, the original footprint
range and the following retirement frame with the recorded step lengths.
This checks the movement independently of the later seed-2 RNG divergence.

### Seed 2 — builder arrival at 3,230 ms

Windows traced both animation draws to P3 builder 1960 entering build
action state 6 at its foundation. P2 builder 1959 remained in state 4.
The incoming CRT state was 0x1fe9; the two draws left it at 0x685b2308 and
then 0x657b55ab. The sprite was UNIT-WORKERA2-C1 (SLP 2395, sequence
flags 7, eight frames at 0.2 s, replay delay 1 s). On the same native
frame, worker 1960 transitioned from walking graphic 7085 to standing
graphic 7066, which references that exact sprite. It previously started
at frame zero. Builders now use the existing sprite initialization when
their approach ends in work range and their graphic changes.

Six controlled reruns after the fix match all 26 sampled world/CRT pairs
from 1,353 to 3,230 ms, ending at 20535/3493297054. The first difference
is now 3,305 ms (native 19684/1290033219; Windows 4943/2471444580).
One of the six P2 Food Processing Centers occupied the recorded (37,14),
four occupied (37,13), and one occupied (37,12).

The next Windows update installed three sprites with sequence flags 7.
Gaia's Dewback 2049 installed ANIMAL-DEWBACK (graphic 17). P2 scout
1963 installed UNIT-MBIKE (graphic 6500), which has one frame and no SLP
of its own. P3 builder 1960 advanced from build action state 6 to 7 and
installed UNIT-WORKERA2-J-C1 (graphic 10334, SLP 2401, nine frames).
P2 builder 1959 stayed in state 4. Keeping only the first pair of draws
reproduces the native end state exactly. The native P3 builder selected
the composite work graphic 10333 on this update. The reference captures
and native rerun logs are retained locally under
`seed2-gaia-2330-2026-11-25`.

| Seed 2 full match after builder arrival fix | P2 first Food Processing Center | P3 first Food Processing Center | Winner | Finish |
|---|---|---|---|---:|
| Clone Campaigns recording | (37,14) at 61.640 s | (4,83) at 61.565 s | P3 | 1:05:20.267 |
| Native, recorded clock intervals | (37,12) at 61.640 s | (4,83) at 61.565 s | P3 | 53:11.490 |
| Native, RNG-checked opening | (37,13) at 61.717 s | (4,83) at 61.567 s | P3 | 51:40.101 |

Both native matches kept the recorded second-prefab sites, P2 (56,12)
and P3 (23,81), and ended with P2's Command Center destroyed. They
finished 12:08.777 and 13:40.166 ahead of the recording, respectively.
The two runs sample different host-time AI search behavior. Their timings
do not isolate the effect of the animation change. The full skirmish
suite passed all 137 reported groups. The headless desktop smoke test
passed menu navigation, 60 rendered frames, effects, and streamed music.

### Seed 2 — exploration arrival and construction work at 3,305 ms

The scout's exploration movement changed to idle when it reached its
waypoint. Windows initialized standing graphic 6500 on that transition,
including both draws for its one-frame sequence. In a native run with
only the scout fix, the checkpoint became 29437/4076696492, the exact
result of retaining the original Gaia and scout draws without the
builder draws.

On the same frame, P3 worker 1960 entered the work phase of its build
action. Its task references graphic 10333. The matching civilization
variant is 10334 (SLP 2401, nine frames). The original installed that
variant during the worker's object update. The native renderer already
selected it, but the simulation had skipped its initial animation phase.
Construction now resolves the work sprite for the owner's civilization
and initializes it on the worker's turn. A fixture covers farms and
prefabs for two civilizations. The scout fixture checks both the
successful arrival and movement frames before it.

With both corrections six controlled openings matched all 27 sampled
world checkpoints and CRT states from 1,353 to 3,305 ms, ending at
4943/2471444580. The next difference was at 3,380 ms in all six. The
buildings' first work increments still matched at 3,380 ms for P3 and
3,980 ms for P2.

At 3,380 ms, Windows P2 first renews its Command Center's timer.
Scout 1963 then processes movement-completion event 510 and forwards
owner event 514 for exploration task 605. The owner restores the draw
saved at the start of its notification. Only then does the scout renew
its own expired timer. Swapping the notification and that final renewal
reproduced the entire previous native discrepancy. Completion now waits
for the scout's scheduled owner turn. Pause holds the pending request
and a forced retarget replaces it.

Six controlled starts with this change matched all 33 sampled RNG
pairs from 1,353 through 3,755 ms, including 19295/1264565672 at
3,380 ms. The next difference is at 3,830 ms, where native reaches
717/2194511758 and Windows reaches 31686/2076590595.

At 3,830 ms, the first differing object was Gaia holocron 1965.
It made its usual search, then its separate primary timer expired and
triggered a second search. The 3,830 ms of accumulated time exceeded its
3,752 ms interval. Neighbor 1966 had a 4,078 ms interval and searched
once. The original constructor takes its fourth controller draw modulo
2,500 and adds 3,750 ms. The game now retains this interval both for
scenario objects and RMS placements, preserving the map-generation
random stream. A two-holocron scenario fixture checks recurring searches
and independent deadlines. This comparison covers searches that leave
ownership unchanged. Transfer to a newly discovered owner remains unverified.

Six controlled openings then matched all 41 world/CRT samples from
1,353 through 4,355 ms. The first discrepancy in those runs is at
4,430 ms, with 5349/350575750 in native and 17176/1125671235 in Windows.

At 4,430 ms both engines consumed the same first twelve Gaia draws.
Dewback 2045 was walking under task 610 with its actor command unset.
Windows renewed its secondary timer: it had been 1,200 ms since the
previous renewal and its interval was 1,053 ms. Native skipped the poll
while it was walking. With the timer polled on Gaia's selected turn
during wildlife point movement, six controlled runs matched all 47
sampled world and CRT pairs from 1,353 through 4,805 ms. At 4,880 ms
the first differing pair is native 24555/3756747057 against Windows
24503/3753322849.

### Seed 2 — first carbon from the shared tree

A new Windows collision capture identifies why the two workers finish
their movement at different times. At the 8,485 ms check, worker 1957's
swept footprint intersects both tree 2068 and worker 1958. Worker 1958
intersects only the tree and completes immediately. On the next check,
1957 also intersects only the tree and completes. Its 0.0600-tile
movement is visible between the 8,560 and 8,635 ms samples. Windows
credits 0.02925 carbon to 1958 at 8,785 ms and to 1957 at 8,860 ms.

In three of six additional native starts the two workers chose the same
tree, and both received carbon at 8,785 ms. In the other three, 1958
chose tree 2069, so its timing measures a different assignment. Applying
the Windows swept-box test to the two native positions produces two
contacts at the segment start. Applying it to the Windows positions
reproduces the two different collision lists. The earlier approach
leaves worker 1958 about 0.000038 tile away from its Windows coordinate
on each axis. Reproducing that corner matters to the route result.

In all six four-minute reruns with the RNG-checked opening, P3 placed
its first Power Core at (13.5,85.5). Windows ordered it at (11.5,88.5)
at 199.713 s. P2 selected (46.5,16.5) five times and (43.5,16.5)
once. Windows ordered P2's at (40.5,14.5) at 195.283 s. Every native
Power Core in these runs started earlier than its Windows counterpart.
This provides a repeatable building-placement comparison after the
more variable Food Processing Center.

| Final seed 2 comparison | P2 first Food Processing Center | P3 first Food Processing Center | Winner | Finish |
|---|---|---|---|---:|
| Clone Campaigns recording | (37,14) at 61.640 s | (4,83) at 61.565 s | P3 | 1:05:20.267 |
| Native, recorded clock intervals | (37,13) at 61.715 s | (4,83) at 61.565 s | P3 | 1:25:04.888 |
| Native, RNG-checked opening | (37,14) at 61.642 s | (4,83) at 61.567 s | P2 | 43:19.297 |

Both native runs retained the original second-prefab sites. The recorded
clock run repeated intervals after the Windows recording ended and
finished 19:44.621 later, with 6,869 landed attacks. The controlled
opening finished 22:00.970 earlier, with 2,422 landed attacks. The
loser's Command Center was destroyed in each game. These results
establish opening callback parity over the sampled interval only. The
full skirmish suite passed all 137 groups. The desktop smoke test
verified the menus, 60 rendered frames, sound effects and streamed
music using SDL's dummy drivers. The Windows traces, CPU replay logs
and collision comparison are local in `seed2-sprites-3305-2026-11-25`.

### Seed 2 Command Center sight timer and Power Core placement

Clone Campaigns runs the Command Center's idle target lookup before its
sight report when both expire on one owner turn. At 4,880 ms, P2's
Command Center 1955 and builder 1959 each received 300 ms of accumulated
owner time. Both refreshed sight. The Command Center also performed its
idle lookup. Six native openings that passed the 1,353 ms checkpoint
matched the Windows world and CRT states at all 49 sampled updates
through 4,956 ms. At 5,031 ms the states diverged during Gaia's turn,
between the probes on animals 2051 and 2083.

The native AI previously placed P3's first Power Core at (13.5,85.5)
on the first free tile in its radial search around the Command Center.
The Power Core now uses the original placement grid. The scorer takes
account of unpowered buildings, existing cores, registered positions and
a one-tile margin around the proposed foundation. It uses twice the
configured search radius. Eight 32-by-32 grid controls match the
original executable. Separate simulation checks cover allied power in
both directions of a one-way alliance.

In six opening runs with the new scanner, P2 chose the Windows site
(40.5,14.5) four times. P3 chose (12.5,89.5) in all six runs, one tile
along each axis from its recorded site (11.5,88.5). On a native grid
the selected footprint scored 810 and the recorded footprint scored
795. Two herd animals, 2085 and 2031, reduced the scores of two cells
in the latter footprint. The engine looks up the animals' current
positions when scoring. Their earlier resource-discovery positions are
(24,92) and (27,97).

Replaying the original scanner against the twelve native grids, search
seeds and recorded placement decisions reproduced the winning tile,
score and outgoing RNG state in every scan. A diagnostic run omitted
only those two animals from P3's Power Core resource grid. All three
trials then selected (11.5,88.5) with a score of 810. The production
engine includes both animals. This isolates a sufficient difference in
the search inputs and leaves the cause of their positions or admission
in the Windows game open.

On this build, the full native replay of the recorded clock intervals
gave P3 the win at 42:26.581 (2,652 landed attacks). The controlled
opening gave P2 the win at 51:51.660 (3,989). Clone Campaigns gave P3
the win at 1:05:20.267. Both native games destroyed the opposing
Command Center. Local traces and grid controls are in
`seed2-power-4880-2026-11-25`.

### Seed 2 livestock capture and return to base

The direct capture query in Clone Campaigns (565410) counts eligible
creatables in a square of tiles around the animal. In an ordinary
contest a nearby unit belonging to the animal's current owner prevents
a transfer. Distance between collision boxes ranks rival players.
Attribute 97 changes the count and owner-priority rules. A Command
Center cannot defend livestock on its own. The native simulation
matches the executable controls for those contests, the diagonal
boundary and player-order ties. It still polls on Gaia's turn.
Clone Campaigns queries eligibility from state 6 of the livestock action.

The original animal action searches completed Command Centers and Food
Processing Centers with no upper distance limit. A separate worker
gather action tests a 30-tile distance. The native animal now returns
from long distances after capture. A Bantha captured 44 tiles from its
computer owner's Command Center walked back to within five tiles in
the scenario regression.

Six of twelve native openings on the controlled clock passed the
1,353 ms RNG checkpoint. All six retained the 4,956 ms match and first
diverged on Gaia at 5,031 ms. P3's first Power Core stayed at
(12.5,89.5) in all six. P2 chose (40.5,12.5) and (40.5,13.5) three
times each. Two separate animal traces show why ownership alone is
insufficient to predict the search inputs. In one, both animals
remained P3's. In the other, P2 captured 2085 at 151.967 s and it
started walking, then P3 recaptured it at 155.194 s.

Resuming the Windows opening save at 19.895 s reproduced P3's
recorded Power Core site. The original search ran from 183.053 to
189.331 s with origin (14,82), X bounds 0–44 and Y bounds 52–112.
Its winning tile (11,88) scored 810. The later recorded build command
was at 199.713 s. Five samples between 198.568 and 200.522 s found both
animals idle, owned by P3 and carrying 200 food each. Bantha 2031
stood at (16.3515,84.3515) and 2085 at (16.3505,83.4721). The two
cells that lowered the native score at the recorded site both held 90
on the Windows grid.

Substituting those two observed positions in the native resource-grid
input reproduced (11.5,88.5) and score 810 on three fresh openings.
The animals retained their ordinary records and all other objects kept
their native positions. This pins the site difference to the positions
that the livestock movement supplies. The substitution exists only in
the diagnostic replay.

### Seed 2 predator acquisition at 5,031 ms

At 5,031 ms Gaia's idle Krayt Dragon 2056 had accumulated 4,730 ms
against a 4,751 ms threshold. Its selected-owner delta of 301 ms
expired the timer. Clone Campaigns renewed it to 4,925 ms and tried
two target lookups, first for a worker and then for an unrestricted
target. Each lookup reseeded the CRT from its saved draw. The actor
stayed idle. After the two subsequent animals renewed their secondary
timers, the original reached animal 2083 with CRT state 0x0773c96c.

The native scenario and RMS constructors now initialize the predator
timer. All six controlled seed 2 openings matched the 50 sampled
Windows world/CRT pairs from 1,353 through 5,031 ms. At 5,031 the
pair was 8175 / 2683257849. At 5,106 ms it was 6266 / 410713403
in Galactic Genie and 2191 / 143625179 in Clone Campaigns.
In the Windows trace four workers install new sprites before Gaia
updates. Workers 1957 and 1958 switch to master 123 and graphic 7258,
1961 to master 590 and graphic 7041, and 1962 to master 218 and graphic
7258. All four installations take two draws. Both engines then take
two sprite draws on wildlife 2050 and one secondary-timer draw on
2102 before the owner RNG wraps. In three diagnostic runs, adding only
the eight observed draws at command dispatch reproduced the Windows
state at 5,106 ms. The next diagnostic mismatch was at 5,181 ms.

### Seed 2 gather orders, gate access and worker sprites

The original match recording contains four opcode-2 orders emitted at
4,954 ms with an execution stamp of 5,104 ms. The aligned opening trace
reaches the same world updates at 4,956 and 5,106 ms. In order, workers
1957 and 1958 target resource 2068, 1961 targets 2024 and 1962 targets
2076. The native resource selector picked the same objects. However,
it started work during AI evaluation and deferred the master changes
to each owner's update. The last worker could miss a whole update.

A profile of the first P3 allocation measured 2,142 µs rebuilding
the path grid. P2 had just built a grid with identical geometry for
its workers. Resource selection took about 30 µs. P3 had 1 ms of AI
time available. Reusing compatible geometry brought the measured
path lookup down to 3 µs. Tests cover separate gate permissions for
owners and allies, lock state, transfer, destruction and session reset.

The AI now queues gather orders for the local command phase. Dispatch
rechecks the worker and target, installs the new role's standing sprite
and preserves fractional cargo. Ordering is still subject to the host
clock. In one set of twelve openings that matched 5,031 ms, nine
also matched 5,106 ms on the final opcode-scoped build. In a separate batch, six openings that passed
the 5,106 ms checkpoint all matched 51 sampled world/CRT pairs since
1,353 ms. All six first diverged at 5,181 ms (8832 / 578868020 native,
12660 / 829691256 Windows).

An intermediate predator-timer build gave P3 a recorded-clock win
at 1:31:25.199. Its other run was stopped after 4:16:00 with both
Command Centers standing, four units of population against six, and
the gather-order build already running. Neither result establishes
full-game timing parity.

| Seed 2 build 5a5bf2a | P2 first Food Processing Center | P3 first Food Processing Center | Winner | Finish |
|---|---|---|---|---:|
| Clone Campaigns recording | (37,14) at 61.640 s | (4,83) at 61.565 s | P3 | 1:05:20.267 |
| Native, recorded clock intervals | (37,14) at 61.640 s | (4,81) at 61.565 s | P2 | 1:46:45.808 |
| Native, opening checked through 5,106 ms | (37,12) at 61.642 s | (4,83) at 61.567 s | P2 | 2:18:53.398 |

P2 destroyed P3's Command Center in both native games, with 9,893
and 15,879 landed attacks respectively. The clock files repeat recorded
intervals after the end of the Windows match. The two native results
are individual runs. The AI's host-time budget can change the order in
which workers receive jobs on a later turn.

The final build passed all 139 asset-backed skirmish checks. The arm64
desktop smoke test passed menu navigation, 60 rendered frames, effects
and streamed music using dummy SDL drivers. The complete logs, input
checksums, diagnostic controls and Windows captures are local in
`seed2-power-4880-2026-11-25`.

### Livestock gather animation at 5,181 ms (Desert 2, session 474)

On Windows, P3 worker 1961 finishes its movement child before the gather
action enters the livestock wait (state 10). At 5,181 ms it installs the
task's proceeding graphic. For this worker, the civilization resolves
graphic 10480 to 10481. Starting from P3's RNG state 0x4c22, that sprite
installation consumes two draws. The worker waits beside the returning
animal.

Four native control openings matched Windows through 5,106 ms and all
four first diverged at 5,181 ms. The worker was already waiting and still
showed its idle graphic. Five openings with the corrected transition
matched all 78 sampled world/CRT pairs from 1,353 through 7,134 ms,
including 12660 / 829691256 at 5,181 ms. These samples were selected on
the incoming 5,106 ms state. At 7,209 ms, both games applied 25 damage
to tree 2076, and the RNG states diverged again.

At 7,209 ms Windows worker 1962 took the direct melee accuracy roll
before applying its blow from job prototype 218 to tree 2076. The
original consumed one draw even with guaranteed accuracy. The native
attack release now handles projectile-less, non-blast attacks on the
same path for military units and gathering. The 0%, 1% and 100%
accuracy controls consumed the same draw, and only the latter two
damaged the target. An opening on that build matched 89 sampled
world/CRT pairs through 7,959 ms. At 8,034 ms the next pair was
2085 / 2284183205 natively and 17699 / 1159972916 on Windows.

### How the two Banthas find P3's Command Center

In the resumed Windows opening both Banthas requested the Command
Center's center (14,82). The original coarse search ended in the
8-by-8 block at block coordinates (2,10). Descending that block
produced tile (16,82). The initial waypoints were as follows, in
original map axes. Each waypoint is at the center of the named tile.

| Animal | Start tile | Coarse waypoints, in order |
|---|---|---|
| 2031 | (27,97) | (25,95), (23,92), (18,87), (16,82) |
| 2085 | (24,92) | (23,91), (19,87), (16,82) |

The original cache has four levels, with blocks covering 1, 2, 4 or 8
tiles per side. A capture from each animal provided all 19,125 static
cells on the 120-by-120 map. The native cache reproduced both from
terrain passability and static object footprints. The native search
also reproduced both full waypoint lists with the temporary search
bits removed from the captured inputs.

Seven translated Command Center approaches and 60 additional
start/destination pairs on that layout reproduced the original paths.
On the captured Desert grid, 54 of 60 additional requests finished
with the original success code. All 54 matched waypoint for waypoint.
The other six did not produce a complete route in either engine. That
comparison counts complete routes and does not validate the original
partial-path behavior.

A coarse waypoint names an approach tile. The animal can stop earlier
when its collision box touches the depot. On Windows the local tile
search for 2031 emitted (16,86), (16,84), then (15,83). For 2085 a
later local sweep hit Bantha 2084. The collision box around that
animal changed the return path. These captures came from separate
continuations of the opening save.

### Seed 2 after connecting the coarse path to herd movement

Build c91ff5e uses the coarse path in the livestock return action.
The short child can approach the selected tile and then request the
depot itself. Its last unobstructed step matters. On the translated
32-by-32 and 64-by-64 Command Center fixtures, Bantha 2084 came to rest
at (16.397041,82.479408) after shifting the coordinates back to
Desert. The Windows capture gave (16.39704,82.47941). In the full
native opening, the original first displacement times of 752 and
827 ms and the scout-induced hold at 1,353 ms were preserved.

In a native replay checked against Windows through 7,959 ms, both
returning animals were still idle with 200 food during the Power Core
search. At 199.040 s their coordinates were as follows. The single
Windows run used for this table sampled the animals between 198.568
and 200.522 s. Other Windows continuations took different collision
paths, including one in which 2085 repeatedly requested a local
route from (16.388,83.500).

| Bantha | Native before the route change, first stop | Native c91ff5e at 199.040 s | Windows at the Power Core search |
|---|---|---|---|
| 2031 | (14.6551,84.7144) | (16.0375,84.3917) | (16.3515,84.3515) |
| 2085 | (15.7489,84.7382) | (16.3879,83.5123) | (16.3505,83.4721) |

Substituting the two Windows positions in this build's placement
calculation left the native Power Core at (12.5,89.5). At the
recorded site (11.5,88.5), two other livestock accounted for the
remaining 15 lost points. Animal 2032 at (14.9533,84.7340) lowered
one cell by five and 2033 at (14.0806,84.7176) lowered two by five.
The nine-cell score was 795, against 810 on Windows.

The native P3 scout (1964) was at (47,106) when it captured both
animals at 140.860 s. In a Windows continuation of the 19.895 s save,
2032 and 2033 were still Gaia's at 199.570 s, at their spawn positions
(43.5,105.5) and (43.5,106.5). Both had 7 HP and 200 food. In the same
Windows sample P3 owned 2031, 2084 and 2085 beside its Command Center.
This leaves a scout-route and resource-discovery difference even after
the two targeted animals reach the correct side of the building.

| Seed 2 comparison | Winner | Finish | Difference from Windows |
|---|---|---:|---:|
| Clone Campaigns recording | P3 | 1:05:20.267 | — |
| c91ff5e, recorded clock intervals | P3 | 1:11:50.315 | 6:30.048 later |
| c91ff5e, clock with matching opening RNG | P2 | 1:03:15.883 | 2:04.384 earlier |

The recorded-clock run ended with 7,057 landed attacks and P2's Command
Center destroyed. The opening-matched run ended with 6,214 and P3's
Command Center destroyed. Six preceding launches on the second
clock were rejected by the opening RNG filter. Both runs used session
seed 474, the same Desert scenario and original assets. Their schedules
are distinct. The early RNG agreement does not establish identical AI
decisions through the battle.

Six additional launches selected for matching at 5,106 ms matched all
89 world/CRT samples through 7,959 ms and first differed at 8,034 ms.
The Mac arm64 build passed its desktop smoke check for 60 frames,
effects and streamed music, including looping at EOF. The unmodified
asset-backed suite failed the explored-map fallback AI's 900-second
victory deadline. In a separate diagnostic that only extended that
deadline, the AI won at 902.9 s on the explored map and 878.7 s on
the standard map, then passed the remaining end-of-game checks.
All raw logs, Windows captures, checksums and diagnostic scripts are
local in `seed2-5181-herd-2026-11-25`.

### Seed 2 — P3 scout 1964 at the western edge

In the original recording, P3 sends an exploration order to (119,30)
at about 77 seconds. Additional Windows runs selected other distant
corners. One skipped the home-ring point (14,92) and still took the
distant route. The earlier ring order alone does not explain the two
Banthas at (43.5,105.5) and (43.5,106.5).

A live Windows trace from (1,87) tested 171 information/visibility cells.
The first 11 candidate points failed admission. Point (1,96) passed
collision and zone checks. The coarse query returned 1, short local
search returned 2, then the tile search returned 0 after 226 expansions.
Another run from (1,88) reached 201 expansions against an effective
limit of 200 with 37 nodes still queued. The computer-player branch at
0x4bdb40 sets the limit to 25 times the truncated Euclidean distance
between integer tiles. The search stops once the count exceeds the limit.
The global setting was 7,500 in these live runs.

The previous native path check accepted a complete detour around the
trees. Ground computer explorers now apply the distance budget to tile
search in the spiral, remembered-object and local destination checks.
Scout movement also checks blocked corners on long tile legs and compares
the predicted final step with the remaining waypoint distance. A translated
original tile-search control failed at 226 expansions and completed at
413 with a larger budget. A separate wall control of distance 16 failed
at 401 expansions and completed at 543 with the larger budget. The
asset-backed regression checks a reachable detour and a clear point.
Short local movement around obstacles, dynamic occupancy, and partial-route
completion still have differences. For example, after the order (4,92),
the sampled original stopped at (6.5,92.5) and native at (3.5,90.5).

After a failed path check, the original scores 16 quarters, then draws a
corner of the winning quarter. Replaying three incoming RNG states
against all three sets of quarter counts gave the same selected corner
for every table at each fixed RNG state. The live original state
0xf0378f4d produced (60,29) in all three. In a diagnostic build supplying
only that state at that decision, both native clock schedules issued
(60,29) and both animals were still Gaia-owned at 2:20.860 (nearest
recorded-clock sample 2:20.933). Later scouting captured them in both
controls. The shipping engine uses the simulation RNG.

| Seed 2 Desert scenario, session seed 474 | Winner | Finish | Difference from Windows |
| --- | --- | --- | --- |
| Clone Campaigns recording | P3 | 1:05:20.267 | — |
| Native a33443e, recorded Windows clock intervals | P3 | 1:18:54.529 | 13:34.262 later |
| Native a33443e, clock selected for matching opening RNG | P3 | 0:45:16.919 | 20:03.348 earlier |

These two complete native matches logged scout orders and herd transfers
in the same process as the final victory. On the recorded clock the
scout chose (90,89) at 77.700 s. Both animals stayed Gaia-owned through
the 199.638 s sample and were captured at 205.425 s. On the matched
opening clock the scout chose (89,119) at 77.102 s and captured both
animals at 95.657 s. The original six-minute save still had both at
their spawn points. The distant order is reproducible; the incoming
RNG and later scouting still affect capture and match timing.

The arm64 smoke check passed the menu, 60 rendered frames, sound effects
and streamed music looping. The unmodified asset-backed suite missed
the 900-second AI victory deadline on the explored map. A diagnostic
extending that deadline finished at 920.2 s on the explored map and
894.4 s on the standard map, then passed the remaining end-of-game
checks. The Windows captures and native logs are local under
`seed2-scout-1964-2026-11-25`.

### Seed 2, RNG before P3's second corner

On the opening selected for its matching RNG, the first differing draw was an
idle Gaia animal's timer at 8,034 ms. Object 2044 tried to walk past 2043.
Windows left 2043 in place until its 822 ms timer expired. Native gave 2043 a
sidestep and skipped the renewal. Keeping the idle animal in place restores
all 95 sampled RNG pairs from 1,353 through 8,410 ms. The regression covers
both orderings of the two object IDs.

The next difference at 8,485 ms came from P2's foresters 1957 and 1958.
Completing felling reinstalls graphic 7258 in Windows. Each sprite transition
consumes a frame draw and a playback-delay draw. Restoring that transition
matches the Windows RNG at 8,485 and 8,560 ms. At 8,635 ms Windows advances
1958's gather action first and advances 1957 at 8,710 ms. Native advances
both together. On a separate live Windows clock with 1,117 sampled updates,
the first differing pair moved from 8,078 to 8,389 ms.

Playback of the finalized Windows recording shows both Gaia Banthas (2032
and 2033) still at their spawn points through 8:14.668 and owned by P2 at
8:14.818. P2's scout 1963 was at (45.52,102.46) at that second sample.
P3's scout 1964 was at (102.17,61.52). The capture interval is bounded by
consecutive observations. The recording gave P3 the corner (119,30) at
1:17.400. Both full native runs below gave it (119,119).

| Seed 2 run, session seed 474 | First owner of both Banthas | Winner | Finish | Later than Windows |
| --- | --- | --- | --- | --- |
| Finalized Clone Campaigns recording | P2, 8:14.668–8:14.818 | P3 | 1:05:20.267 | — |
| Native f741b02, recorded clock intervals | P3, 1:34.754 | P3 | 1:47:06.533 | 41:46.266 |
| Native f741b02, matched opening | P3, 1:35.958 | P2 | 1:18:15.498 | 12:55.231 |

Windows reported all players active at 1:05:20.117 and P3 victorious at
1:05:20.267. Each native run logged the first transfer and victory in one
process. The two schedules exercise different AI update budgets and neither
reproduces the RNG sequence through P3's corner selection.

The arm64 desktop smoke check passed the menu, 60 rendered frames, effects
and streamed music looping. The asset-backed suite missed its 900-second
idle-opponent victory deadline. A separate run with a longer deadline won
at 855.3 s on the explored map and 915.5 s on the standard map, and passed
the remaining checks. Native logs are under `seed2-precorner-2026-11-25`
and original playback observations under
`seed2-scout-1964-2026-11-25/recorded-herd-transfer` in local research.

### Seed 2, worker 1958's approach to tree 2068

Worker 1958 starts walking from (41.5,11.5) toward (43.5,13.5). Both
engines reached the same position on the first update at 5,181 ms. On the
next update Windows rotated the stored heading from (0.70710677,0.70710677)
to (0.70686257,0.70735085). Normalizing a new direction toward the same
destination each update lost that turn in native. At 5,256 ms the errors
were +0.000015259 and −0.000015258 tile in the original map axes.

The original rounds the dot product to a float, takes its arccosine, signs
the angle with the cross product, then rotates and normalizes the previous
heading. The worker's DAT yaw limit allows the full turn. Carrying the
position in the original map axes also avoids rounding it on every conversion
to the displayed axes. At 7,209 ms the Windows route already contains the
waypoint (43.189437866,12.744735718). Its displacement from worker 1957
is perpendicular to the *incoming route*. Testing both sides reproduces all
ten original candidate positions across five obstacle controls.

Worker 1958 now reaches that waypoint at 7,884 ms and is still on it at
8,635 ms. Once felling ends, worker 1957 takes one more movement step.
The gather transition installs the standing and working graphics in order.
Workers 1958 and 1957 receive their first 0.02925 carbon at 8,785 ms and
8,860 ms, respectively. No replay state or worker coordinates were injected.
The matched opening reproduces 111 consecutive sampled world/CRT RNG pairs
from 1,353 through 9,610 ms. The first differing pair at 9,685 ms coincides
with P3 scout 1964 reinstalling graphic 6500 on Windows. On the separate
1,117-update Windows clock the first mismatch is still at 8,389 ms.

| Seed 2 run (session seed 474) | First owner of 2032 and 2033 | P3 scout corner | Winner | Finish | Later than Windows |
| --- | --- | --- | --- | --- | --- |
| Windows recording | P2 at 8:14.743 | (119,30) | P3 | 1:05:20.267 | — |
| Native 5abd9bb, recording's clock intervals | P2 at 11:41.880 | (60,29) | P3 | 1:29:47.874 | 24:27.607 |
| Native 5abd9bb, matched opening | P2 at 2:56.136 | (119,89) | P2 | 1:40:00.578 | 34:40.311 |

A second pass over the finalized recording observed P2 ownership at
494,743 ms inside the previously measured transfer interval. Each native
match logged the first transfer of both individual animals and the final
victory in the same process. Both prior native runs at f741b02 first gave
the animals to P3. With the recording's clock intervals the same winner
now finishes 17:18.659 sooner than the previous native run. Host-time AI
budgets still vary, so these individual finishes measure outcomes rather
than a deterministic timing improvement.

All 137 asset-backed checks passed in this build, including the explored
and standard idle-opponent victories at 895.9 and 860.2 simulated seconds.
The desktop menu and 60-frame rendering, effects and streaming-music
checks passed. The comparison logs and build fingerprints are local under
`seed2-worker-1958-2026-11-26`, with Windows movement evidence under
`seed2-forester-route-2026-11-26`.

### Seed 2, P3 scout's blocked exploration goal at 9,685 ms

Both engines send scout 1964 toward (14,67). The requested point touches a
mineral deposit. The previous native route ended at (13.5,67.5), leaving
the scout idle at 9,460 ms. In Clone Campaigns it first bends around tree
1268 using the second perpendicular bypass, reaches (13.5,67.5) at 9,385 ms,
and continues to (13.75,67.25) at 9,535 ms. For a destination at an isolated
footprint corner the local search compares points on a ring of twice the
mover's radius. Its accumulated edge costs and queue tie order determine
the reachable endpoint. Original-executable controls cover all four corners,
two mover radii, and a translated equal-cost case.

At 9,610 ms the movement child completes at (13.80866,67.46194) with the
walking graphic still active. At 9,685 ms the parent consumes that status
and reinstalls standing graphic 6500. The native route now reproduces
these updates. Projecting into native map coordinates accounts for less than
0.000005 tile in the reported final X. P2 provides an independent control:
its move publishes a brief crossing into tile (31,12) and corrects to
(32,13) on the same update. The tile stays explored. The scout then picks
the original next goal (37,3).

The matched opening at 27bf059 agrees on 120 consecutive sampled world/CRT
pairs from 1,353 to 10,286 ms, including 9477/621088182 at 9,685 ms. At
10,361 ms Gaia animal 2044 consumes two sprite initialization draws from
incoming state 0x690c in native. Windows passes that state directly to the
first player. On the separate live Windows clock the first mismatch is still
at 8,389 ms. Comparison logs are local under `seed2-scout-9685-2026-11-26`
and `seed2-scout-terminal-2026-11-26`.

| Seed 2 run (session seed 474) | First capture of both Banthas | P3 scout corner | Winner | Finish |
| --- | --- | --- | --- | --- |
| Finalized Clone Campaigns recording | P2 at 8:14.743 | (119,30) | P3 | 1:05:20.267 |
| Native 27bf059, recording's clock intervals | P3 at 3:11.000 | (90,89) | P3 | 1:16:31.141 |
| Native 27bf059, matched opening | P2 at 5:24.261 | (90,89) | P2 | 3:27:37.431 |

The recording-clock run finished 11:10.874 later than Windows. The
matched-opening run lasted 2:22:17.164 longer and ended with P2 destroying
P3's Command Center after 21,530 landed attacks. Both runs tracked the
two individual ownership transfers and the victory in the same process.
The early RNG match alone does not predict the later scout order or winner.
Native tracing at 10,361 ms identifies the extra sprite reset as a tactical
movement update for 2044.

The desktop menu and 60-frame rendering and audio smoke tests passed.
The unmodified asset-backed suite missed the 900-second idle-opponent
victory deadline in two runs. A separate diagnostic with a longer deadline
finished at 906.3 s on the explored map and 790.5 s on the standard map
and passed all 137 check groups.

### Seed 2, Gaia animal 2044 walking past 2043

Animal 2044 starts at (41.5,29.5) and receives a move toward (38.5,27.5).
Neighbor 2043 stands at (40.5,29.5). Previously, native let 2044 slide
past the neighbor and enter its stopping range at 10,361 ms. The switch
from walking graphic 21 to standing graphic 17 took two random draws.
The saved Windows trace has zero Gaia draws on that update.

In controls using the original executable's local route solver, the
first perpendicular candidate is obstructed. The second gives a bend
at (41.28447,28.32330) after translation into the original map position.
A mirrored control reverses the accepted side. The native short-route
solver now uses that bend for a stationary wildlife neighbor at initial
contact, checks both legs, and continues to check other obstacles. Tests
cover reversed object IDs and another animal blocking the active route.

At 10,361 ms native now has 2044 walking at (39.73014,27.86373).
It switches to standing at (39.47037,27.78692) at 10,662 ms. Starting
at 1,353 ms, 125 consecutive sampled world and CRT RNG pairs agree with
the saved Windows opening, up from 120. The first unequal pair is at
10,737 ms. On the independent 1,117-update Windows clock, the first
difference remains at 8,389 ms. The Windows movement order, the solver
controls, and the RNG comparisons are independent observations. Running
the original movement routines on the same translated geometry and clock
reproduces the 10,662 ms completion. Across all 46 movement updates from
7,284 ms, the largest native position error against that control is
0.000071 tile. The original control uses an isolated blocker and a flat map.
The Windows game itself was unavailable for new position samples.

On the independent Windows update schedule, varying the step lengths moves
arrival to 10,674 ms for both native and the isolated original solver.
The maximum position difference over its 42 movement updates is 0.000029
tile. The committed regression also fails when the old native early
waypoint tolerance is restored in a private build.

At 10,737 ms there is a second, independent difference. In the original,
the point action sends completion event 506 for task 610. The actor consumes
that event, clears task 610 and then checks its primary timer. Animal 2044
has 3,302 ms accumulated, a 301 ms owner update and a 3,392 ms threshold,
so it gets one wander roll on this turn. Running the original callback
with the matched native input 0x390f474d gives 14,800, a failed wander
trial. An unfinished move or a timer below the threshold suppresses it.
Previously, native checked eligibility while the old task was still attached.

Commit 0b0dd75 runs the movement action before the actor callback for Gaia
wildlife. The matched opening now agrees on 132 consecutive samples through
11,187 ms. At 11,262 ms, native reports 25190/1650859137 and Windows
reports 16044/1051468325. The independent clock still first differs at
8,389 ms. Its scout position at that tick agrees within 0.000002 tile.
With the native sequence of reseeds held fixed, inserting a single raw draw
between the P1 and P2 AI callbacks reproduces that independent checkpoint.
It does not identify which P2 object or manager made the draw.

| Seed 2, session 474 | First capture of both Banthas | Winner | Finish |
| --- | --- | --- | --- |
| Finalized Clone Campaigns recording | P2 at 8:14.743 | P3 | 1:05:20.267 |
| Native 0b0dd75, recording's clock intervals | P3 at 3:52.997 | P3 | 1:14:05.117 |
| Native 0b0dd75, matched opening | P3 at 3:18.814 | P2 | 0:43:32.517 |

Both native runs logged each transfer and the destruction of the losing
Command Center. The recording-clock win came 8:44.850 later than Windows.
The matched-opening game ended 21:47.750 earlier with the opposite winner.
The clocks supply simulation intervals. Host-time AI search budgets can
still affect which orders the players issue.

The desktop menu and 60-frame rendering, effects and streaming-music
checks passed. The stock suite passed 135 groups before the AI's
900-second idle-opponent deadline expired. Raising only the deadline in
a diagnostic run produced victories at 906.3 s (explored) and 855.1 s
(standard), with all 137 groups passing. The source fingerprints, route
and actor controls, opening checkpoints and full-match logs are local
under `seed2-gaia-2044-2026-11-26` and `seed2-wildlife-10361-2026-11-26`.

### Seed 2, repeatability of the full-match comparison

Two runs of the same 0b0dd75 executable with the recording's simulation
intervals gave different results. P3 won the first at 1:14:05.117. P2
won the repeat at 0:56:01.344 and took both Banthas at 22:00.876. The
first observed RNG difference between those two native runs was at
300 ms. P3 placed the same first prefab at 376 ms and 300 ms respectively.
With the matched opening, both runs showed P3 taking the animals at
3:18.814 and P2 winning. The finishes were 43:32.517 and 55:14.122.
All 1,229 sampled RNG pairs through the first 92.5 seconds agreed between
those two native runs. Exactly matching a short opening and replaying
all simulation intervals still leaves variability in the AI's host-time
budgets.

A local research build recorded 1,196,453 host-clock reads during the
first 15 simulated minutes, including the call site of each read.
Replaying them twice reproduced the same 510,979-byte observation log,
including every sampled RNG pair and all live objects' positions, health,
resources, state and path target at the endpoint. This gives a repeatable
native control for experiments on identical inputs. The captured budget
values describe this Mac's run.

A full-game control recorded 6,055,291 budget-clock reads. Replaying all
of them reproduced the same 99,343 bytes of match observations, including
P3 taking both animals at 2:39.849, P2 winning at 1:00:07.822 and 10,738
landed attacks. The capture and replay output SHA-256 was
`2876d93bde90e316f508ba16f519b0413862b0856c58fd806b23f56714109993`.
For future Windows-opening comparisons, a separate 15-minute control
retains 1,206,124 reads and reproduced all logged observations twice.
It agrees with Windows on the first 132 sampled RNG pairs. The native
builds used for player testing still use the Mac's actual budget clock.

Rebuilding each earlier revision and feeding it the same captured budget
reads isolates the two fixes. Both older builds consumed the same first
9,229 clock reads in the 12-second control.

| Native revision | Matched pairs from 1,353 ms | Last match | First mismatch |
| --- | ---: | ---: | ---: |
| 77a8f64, before the detour | 120 | 10,286 ms | 10,361 ms |
| c744d1b, detour | 125 | 10,662 ms | 10,737 ms |
| 0b0dd75, detour and action retirement | 132 | 11,187 ms | 11,262 ms |

The 11,262 ms divergence is in P3's update if the difference consists
of two omitted ordinary draws. Adding them around the native secondary
timer draw restores the Windows checkpoint. The saved Windows object
trace also establishes a separate path discrepancy. At 677 ms the
original returns three points for Bantha 2024, ending at the center of
its Command Center, (14,82). Native starts with the same bend but aims
the second leg at (11.44124,79.96275). By 11,262 ms native is standing
0.933 tile from the original's still-moving position. The gathering
worker 1961 is 0.156 tile from its Windows position. Another worker,
1962, agrees within 0.000003 tile.

Redirecting short return routes toward the center and using footprint
contact in an isolated experiment kept 2024 walking and reduced its
11,262 ms position error to 0.0524 tile. The RNG pair still differed
at exactly the same update. The experiment is available in the local
research controls. The actor responsible for the two draws remains open.

### Seed 2, session 474 — the two draws at 11,262 ms

A live Clone Campaigns trace attributes both draws to P3's Bantha 2023.
It follows its movement child around tree 2070 and reaches the Command
Center at 11,262 ms. Switching from walking graphic 5 to standing graphic 1
consumes two draws. Its incoming CRT state is 3917. The graphic switch
advances it to 840819932 and then 153837615, before Bantha 2024 updates
its secondary timer. The world/CRT pairs are 29639/4089965298 at 11,187 ms
and 16044/1051468325 at 11,262 ms.

Running the original movement and sprite routines offline with the loaded
Bantha and tree masters reproduces both draws on the same update. Across
141 post-update samples from 752 through 11,262 ms the largest position
difference from live Windows is 0.000063 tile in the translated test world.
Windows stops at (11.62743,81.94875). Removing tree 2070 delays arrival and
both draws to 11,562 ms. Removing only the other nearby tree preserves the
original arrival time. Reapplying the standing graphic consumes zero draws.

Native herd returns now retain the coarse tile when the local route must
go around a tree, predict contact with the Command Center footprint, and
restore the standing graphic at arrival. On the worker detour, the last
leg runs from the bypass toward the center of the target. The two
seed-2 animals switch to standing on their respective Windows updates.
These checks use the normal native simulation in the loaded scenario.

| Animal | Obstacle | Arrival on both engines | Distance between final positions |
| --- | --- | ---: | ---: |
| 2023 | Tree 2070 | 11,262 ms | 0.000040 tile |
| 2024 | Stationary worker | 11,712 ms | 0.000183 tile |

A second offline execution for 2023 uses a 120×120 world at the actual
map coordinates. It reproduces the two graphic calls at 11,262 ms. Its
141 positions are within 0.000067 tile of the Windows trace. A separate
2024 control supplies the observed pause between 1,052 and 1,428 ms and
reaches standing at 11,712 ms.

With the opening's AI time budget held fixed, 141 consecutive paired
world/CRT checkpoints match from 1,353 through 11,862 ms. The first
difference is at 11,937 ms (Windows 27479/1800882250, native
17294/1133435304). On that update the Windows movement child for
worker 1961 reaches its destination at (9.63397,80.61343). Native 1961
is already stationary at (9.57980,80.46092) and resumes walking at
12,087 ms. Which actor causes the RNG difference at 11,937 ms still
requires attribution.

| Seed 2 run | First capture of 2032 and 2033 | Winner | Finish |
| --- | --- | --- | ---: |
| Clone Campaigns recording | P2 at 8:14.743 | P3 | 1:05:20.267 |
| Native before, matched opening clock | P3 at 3:18.814 | P2 | 56:48.562 |
| Native after, matched opening clock | P2 at 2:42.402 | P3 | 1:13:20.969 |
| Native before, recording clock | P3 at 1:33.251 | P2 | 52:12.225 |
| Native after, recording clock | P3 at 1:50.444 | P2 | 1:44:19.010 |

The complete matches use live AI work budgets. Only the short checkpoint
comparison holds those inputs fixed. The matched-opening run reproduces
the capture owner and winner, while both clocks still produce different
capture and victory times from the recording.

### Seed 2, session 474 — worker 1961 approaches Bantha 2024

The saved Windows action trace records a movement child under gather
action 110. The worker starts at (8.5,80.5). The child takes a snapshot
of the moving Bantha, and the worker's first displacement is at 10,587 ms.
At 11,337 ms the child requests a new route. The worker continues along
the old heading through 11,412 ms. Its next displacement follows the new
heading toward the stored Bantha position (11.40585,80.89791). At
11,937 ms the worker reaches (9.63397,80.61343) and the child completes.

An isolated execution of the original movement child with worker master
590, its loaded walking/standing graphics and the recorded Bantha positions
reproduces all 20 child states from 10,511 through 11,937 ms. The maximum
position error in the translated world is 0.000027 tile. With the isolated child's default sprite settings, arrival changes
walking graphic 7060 to standing graphic 7041 and consumes two draws. In the
live game the worker's child retains 7060 and consumes zero. Both settings
reproduce the same route, so verifying the RNGs at the actor boundaries is
essential for attribution.
Giving walking and standing the same graphic preserves every position and
child state and eliminates both arrival draws. Holding the Bantha at its
10,436 ms position instead brings the worker to rest at 10,887 ms.

The per-object Windows trace attributes both draws at 11,937 ms to Bantha
2023. Worker 1961 enters and leaves its callback with state 22431. Its
walking graphic 7060 remains active when the child completes and while
the subsequent attack child approaches the Bantha. At 11,937 ms the native
worker is within 0.00003 tile of its Windows position. It reaches melee
contact at 13,887 ms and switches to the carcass at 14,488 ms.

The Bantha's parent action 107 starts a one-second timer when it issues
the depot order. That timer continues during travel. After arriving at
11,262 ms, the parent releases its first child at 11,337 ms. The timer
expires at 11,787 ms, and the next update creates a fresh movement child
targeting Command Center 1956. At 11,937 ms this child selects walking
graphic 5 and then standing graphic 1 within the same callback. Its
first movement prediction already reaches the depot. There is no
displacement. The standing sprite consumes both draws, taking 22431
through 508089318 to 2034711313. The same cycle recurs at 13,062 ms.

Clone Campaigns checks the distance between the actor and target
footprints when starting the child. Bantha 2024's gap of 0.00255 tile
is inside the 0.01-tile tolerance, so its fresh child completes without
switching to walking. Bantha 2023's gap of 0.02257 tile is outside that
tolerance but within the first movement prediction. Original-routine
controls reproduce both branches at gaps of 0.009 and 0.011 tile and
show physical movement when the gap exceeds a full movement step.

The fixed-budget native replay matches 163 consecutive Windows world/CRT
pairs from 1,353 through 13,512 ms. At 11,937 and 13,062 ms the native
before/after RNG states for objects 1961, 2023 and 2024 also match the live
Windows trace. The next RNG difference at 13,587 ms follows an earlier
ownership difference. At 13,437 ms native transfers Banthas 2018–2021
to P2. They still belong to Gaia in the Windows sample at 13,587 ms.
Worker 1959 and scout 1963 agree at their RNG boundaries. Native then
updates the four extra P2 animals, starting with 2020. The opening evidence
does not yet distinguish capture-check timing from a difference in the
scout's route.

Seed 2 full-match results after the worker and herd changes (session seed
474). Capture is the first ownership transfer for both Banthas 2032 and
2033. Times are simulation time.

| Run | First capture | Winner | Finish |
| --- | --- | --- | --- |
| Clone Campaigns recording | P2 at 8:14.743 | P3 | 1:05:20.267 |
| Galactic Genie, recording clock | P2 at 9:16.097 | P2 | 3:01:06.802 |
| Galactic Genie, matched opening clock | P3 at 5:07.657 | P3 | 51:30.115 |

The full native matches use live AI work budgets. The recording-clock
run captured the pair 61.354 seconds late and reversed the winner.
The matched-opening run reproduced the winner but finished 13:50.152
early and gave the pair to the other player. The fixed-budget opening
trace above is the reproducible check for the actor changes.

### Seed 2, P2 scout 1963 and the first four northern Banthas

P2's scout passes its prefab on the way to (57,3). Clone Campaigns keeps
(48.5,2.5) as an intermediate point in its coarse path. The fine path
visits (45.5,3.5) and (46.5,2.5) on the way there. Native previously
smoothed this to a leg through (49.5,2.5). Reusing the coarse route and
checking each retained leg restores all three turns. A regression places
the scout and prefab at different coordinates and checks all four
destinations. On the finalized Windows recording the scout was at
(52.66971,2.74528) at 15,011 ms. The corrected scout was within
0.00009 tile of that position at 15,013 ms on the matched opening clock.

Clone Campaigns installs default action 107 on the first world update.
The animal polls from state 6 on its next action update. A miss starts
a 0.5-second wait for Gaia or a one-second wait for an owned animal.
The update that expires the wait returns to state 6. The following
update polls again. Animals newly transferred to another owner also
install a fresh action. This dispatch uses the unit's default task in
the DAT and runs on the animal's owner turn.

In the canonical Windows opening, all four checks made during
13,437–13,512 ms returned empty. The scout was at (48.86237,2.52132)
when those checks started. At the next poll it was at
(50.31428,2.60672). Animals 2018 and 2019 again found no captor, then
2020 admitted P2 and propagated the transfer through the visible herd.
All four belonged to P2 at 14,113 ms. Native reproduces the 95 direct
checks in order, including which animal first finds a captor. The
35 sampled scout positions between 11.5 and 14.5 seconds differ by at
most 0.00016 tile. On the finalized recording the same transition occurs
during 14,036–14,111 ms. A native run on those intervals with the same
451 ms opening RNG captures the four at 14,111 ms.

In separate controls, correcting just the scout route moved native
capture from 13,437 to 13,587 ms. Applying the timer alone, before
correcting its initial action installation, gave 13,962 ms. The final
fixed-budget comparison matches 174 consecutive world/CRT pairs from
1,353 through 14,338 ms. The next pair differs at 14,413 ms.

All three full seed 2 matches below ran engine commit 22b5cea with ordinary
host-time AI work budgets. The first native row uses the finalized recording's
world intervals and selects an opening with the observed 451 ms RNG and
first herd transfer. The second uses the same intervals with no opening
selection. The third uses the live trace's opening clock and selects by
the earlier RNG checkpoints. Capture columns show the first transfer of
every animal in that group to the displayed owner.

| Match | Banthas 2018–2021 | Banthas 2032–2033 | Winner | Finish |
| --- | --- | --- | --- | --- |
| Clone Campaigns recording | P2 at 0:14.111 | P2 at 8:14.743 | P3 | 1:05:20.267 |
| Native, recording clock with matched first capture | P2 at 0:14.111 | P3 at 1:35.805 | P3 | 2:10:17.492 |
| Native, ordinary recording-clock run | P2 at 1:09.969 | P3 at 1:34.001 | P2 | 2:15:30.968 |
| Native, matched live opening | P2 at 0:14.113 | P3 at 8:56.795 | P2 | 3:53:58.619 |

The ordinary recording-clock run already differed from the controlled
opening at 451 ms. In the run with the matching first capture, the
later herd went to the other player and the game lasted 1:04:57.225
longer than the recording. These single matches measure outcomes on the
specified schedules. The actor-level comparison above isolates the fix.

### Seed 2, worker 1961's killing hit at 14,413 ms

The Windows step from 14,338 to 14,413 ms has two actors that change
the RNG. P1 object 2102 makes a controller query first, changing the
state from 0x1b96 to 0x5a3c in both engines. On P3's turn worker 1961
strikes its own Bantha 2024. The attack animation reaches frame 4 of
graphic 7035. The original melee routine makes one accuracy draw at
0x444790, taking 0x7ee8 to 0x9e92c20b. Bantha 2024 drops from 7 HP
to zero. The old native run made the same draw and then incorrectly
reseeded to 0x661a while reporting the hit to the animal's owner.

The original damage routine queues actor event 500 when an attacker
exists. It sends the immediate owner event 530 when the attacker has
a different owner or when damage has no attacker. With a same-owner
attacker only the queued actor event remains. Six original-routine
controls check these three source cases on both fatal and nonfatal
damage. Native now uses the owner comparison for the immediate
notification. Damage without an attacker applies the owner's RNG
reseed and records no attacker in AI memory. Generic controllers can
also send owner event 513 when they later process queued actor events;
the seed 2 comparison here covers the immediate damage callback.

On the fixed AI budget, native matches both actors' RNG changes and
175 consecutive Windows world/CRT pairs through 14,413 ms, ending at
32118/4252401165. The next differing pair occurs at 14,488 ms.
Windows keeps object 2024 in life state 4 with 200 food. Native
creates Gaia carcass 2111, switches the worker's target and starts
decay immediately. In both games the worker collects its first food
at 14,788 ms. The target identity and decay differences are measured;
the first differing RNG call at 14,488 ms has not been attributed.

Full seed 2 matches on 97ebe72, with times measured on the simulation
clock. Capture time is the first transfer from Gaia for every animal in
the indicated group. Each run ended with one surviving Command Center.

| Run | Banthas 2018–2021 | Banthas 2032–2033 | Winner | Finish |
| --- | --- | --- | --- | --- |
| Finalized Windows recording | P2 at 0:14.111 | P2 at 8:14.743 | P3 | 1:05:20.267 |
| Native, recording intervals and matching first capture | P2 at 0:14.111 | P2 at 4:53.443 | P2 | 1:02:43.676 |
| Native, recording intervals and ordinary startup | P2 at 1:09.969 | P2 at 7:28.477 | P2 | 1:32:05.857 |
| Native, live opening matched through the strike | P2 at 0:14.113 | P2 at 8:56.195 | P2 | 1:00:10.676 |

The first native recording-clock result was selected for the Windows
451 ms RNG and first herd transfer. The ordinary recording-clock run had
no admission check. Both used live AI work budgets throughout. Ordinary
launch selection on the live opening clock did not reproduce the entire
14,413 ms prefix in 100 attempts. For the third complete match the harness
replayed the verified AI work-budget reads through the strike, then resumed
live budgets on the same simulation instance. All three games gave the
later herd to its recorded owner, but P2 won all three. The opening with
the matching recording-clock capture ended 2:36.591 earlier than Windows.
The runs do not isolate the strike's effect on the final result.

### Seed 2 livestock death and the worker update at 14,488 ms

Worker 1961 kills P3's Bantha 2024 at 14,413 ms. The original lethal
damage routine transfers the animal to Gaia with its object ID intact.
Running the lethal branch with both a worker and a military attacker, once
for Gaia and once for P3, confirmed that only the worker preserves its 200
food. On Gaia's next turn the animal starts its death animation. A worker
can harvest during that animation. The first collection is 0.02475 food at
14,788 ms. The corpse enters state 5 at 15,914 ms and then decays.

Previously the native engine substituted carcass 2111 and began decay on
the first Gaia update. The shared livestock path now preserves the target
across the ownership change. The native food, worker cargo and life-state
transitions agree with 22 Windows samples from 14,338 through 15,914 ms
(food and cargo within 0.000001).

The two missing RNG calls belong to the worker's completed attack child.
The original restores its saved standing graphic at 0x40192b. The sprite
reset calls at 0x423747 and 0x423c68 advance P3's RNG from 0x773a through
0x857ea115 to 0xf5b34f84. Restoring the standing graphic in the shared
gathering path matches the Windows end-of-update world and CRT states at
178 consecutive checkpoints from 1,353 through 14,638 ms. A fresh Windows
trace identifies worker 1961 as the only P3 actor making either call. The
worker changes from graphic 7035 to 7041 while the animal changes from
standing graphic 1 to dying graphic 3.

At 14,713 ms the worker enters state 7. The original selects task 110's
working graphic 10423, resolves it to civilization 1's graphic 10424
and starts the work animation before granting any food. After the shared
task transition was corrected, both native RNG values matched all 195
archived checkpoints from 1,353 through 15,914 ms. A fresh Windows run
confirmed both sprite transitions and all 212 world/CRT pairs from
150 through 16,065 ms. Five further pairs in an earlier Windows trace
extend the verified opening through 16,441 ms.

Full matches on the same seed and scenario with the livestock and work
animation changes gave the following results. Each native run uses the
original assets. The recording-interval runs use live AI work budgets.
One selects an opening that matches the 451 ms RNG and first herd capture.
The verified-opening run replays AI clock reads through 14,713 ms and
then resumes the live host clock.

| Run | Banthas 2018–2021 | Banthas 2032–2033 | Winner | Finish |
| --- | --- | --- | --- | --- |
| Clone Campaigns recording | P2 at 0:14.111 | P2 at 8:14.743 | P3 | 1:05:20.267 |
| Verified opening, then live budgets | P2 at 0:14.113 | P3 at 5:18.098 | P2 | 1:38:46.031 |
| Recording intervals | P2 at 0:14.111 | P3 at 1:30.401 | P2 | 2:44:09.073 |
| Recording intervals, selected opening | P2 at 0:14.111 | P3 at 10:35.289 | P2 | 1:23:15.419 |
| Verified opening, separately recorded AI budget | P2 at 0:14.113 | P3 at 5:18.098 | P3 | 1:13:36.063 |

The last row also provides a before/after control for the intermediate
standing-frame correction. Replaying all 8,457,931 AI clock reads on the
final revision reproduced the same 2,411 simulation log lines, including
the winner and finish. This P3 win was 8:15.796 later than Windows. Both
engines give the first herd to P2. The later herd goes to P3 on all four
native budgets, while Windows gives it to P2.

### Seed 2 scouts on the finalized recording

A fresh playback of the finalized MG1 logged commanded destinations, scout
positions and owners. The first 15 destinations of P3 scout 1964 agree
with the previous recording-interval native run. An independent Windows
game ordered (29,82) on its eighth decision, but the finalized recording
ordered (24,82), as native did. Its observed order times are bounded by
the playback sampler; a read can fall inside a world update.

The approach to that eighth order differed. On the move from (34,62) to
(34,82), native discarded its coarse route when one short leg met trees.
Preserving the coarse turns and following the inflated obstacle corners
reduces maximum position error from 1.5184 to 0.001 tile on 121 updates
of an independently clock-matched Windows game. Both issue (24,82) at
36,563 ms in that control. The finalized recording shows it at 36,561 ms.

The first different destination in the recording-interval P3 comparison
is order 16. The original ordered (4,92) at 65,994 ms, reached the
region path's clipped endpoint (6.5,92.5) at 69,294 ms, then ordered
(1,87) at 72,296 ms. Previously the flat fallback took native to
(3.5,90.5) and it selected a distant corner immediately in the ordinary
run. The game's next recorded corner was (119,30), first observed at
77,475 ms. The reference P2 scout first captured both southern animals
at 494,743 ms. The northern four had transferred at 14,111 ms.

Inside the finalized replay the fallback actually ran at 77,325 ms.
The scout at (1,87) tested (1,96), failed the path check, and selected
quarter 13. The final draw 0x7bef selected its (119,30) corner. A native
control selected the same quarter but its RNG selected (119,59). Forcing
just the recorded corner in a private paired run did not reproduce the
Windows transfer. In both arms both animals still belonged to Gaia after
nine minutes. The simulation and AI budget histories were identical up to
the fork; host work budgets were independent afterward.

The archived recording has P2's scout at (45.52,102.46) within one update
of the southern transfer, with the Banthas at (43.5,105.5) and (43.5,106.5).
P3's scout was at (102.17,61.52). These positions establish proximity;
the recorded ownership transition identifies P2.

The original path constructor gives movement ten search attempts. After
the initial search, nine failed attempts wait 0.25 s apiece. On the
recording's roughly 75 ms steps each wait takes four updates. The last
wait expires at 71,996 ms, and the parent consumes failure on the next
update. Ground scouts now retain their intended order across this retry.
A newly opened path can succeed, and a stop or replacement order cancels
the wait. This behavior is specific to a blocked destination clipped by
the region search.

In the corrected native run with the verified opening, scout 1964 issued
(42,106) from (45,102) at 203,246 ms. Both Banthas transferred to P3 on
the following update at 203,321 ms. The first 16 P3 destinations now agree
with the recording. Order 17 and the route afterward still differ.

On the separate Windows run with the controlled opening, both RNG values
agree through 18,168 ms. At 18,244 ms Bantha 2025 switches to its standing
graphic in Windows and consumes two draws. It spent six updates stationary
on its first leg; native spent eight. This identifies an earlier difference
in RNG history. Its individual effect on the later corner and final winner
has not been isolated.

| Seed 2, session 474 | Northern herd | Southern herd | Winner | Finish |
| --- | --- | --- | --- | --- |
| Clone Campaigns recording | P2 at 0:14.111 | P2 at 8:14.743 | P3 | 1:05:20.267 |
| Verified opening, then live AI budgets | P2 at 0:14.113 | P3 at 3:23.321 | P3 | 47:40.364 |
| Recording intervals | P2 at 0:14.111 | P3 at 3:14.303 | P2 | 1:45:03.409 |
| Recording intervals, selected opening | P2 at 0:14.111 | P3 at 3:16.709 | P3 | 1:47:10.884 |

The recording-interval runs use live AI time budgets. The selected
opening required the reference RNG at 451 ms and first northern transfer
at 14,111 ms. The independent verified-opening run replayed the previously
validated AI budget reads through 14,713 ms and then used live budgets.
Two of three final native runs produced the recorded winner; all three
gave the southern herd to P3. The headless desktop smoke test passed.
The stock suite missed its 15-minute idle-opponent victory deadline
after 135 passing groups. With the runtime allowance extended to 25
minutes for that check, all 137 groups passed.

### Seed 2 — P2 scout 1963 and the southern herd

On the finalized Windows recording, P2 reached the passable edge of the
blocked forest destination (62,28) at (61.646446,28.353554). Its next order,
(67,33), appeared at 36,786 ms. The native scout now reproduces that
position and order on the matching route. It previously stopped at
(62.5,29.5) and spent nine waits retrying.

At 81,532 ms the original approached (25,26) from (21,28). Four cliff
footprints close the initial local search rectangle. Expanding it by two
tiles per side gives a 12-by-10 span. The check at 4a98f3 rejects this
expansion because its area exceeds 100. The tile solver then takes the
scout around the cliffs via (21.5,33.5), (23.5,33.5), (23.5,31.5) and
(25.5,29.5), ending at (25.5,26.5). A translated gameplay fixture checks
that this detour keeps the far side unexplored and that removing one cliff
allows the scout to reach the original fractional destination.

The route affects the *next* order. Native previously revealed (21,23) on
the approach. At the same spiral rotation as Windows, native then chose
(29,23). Replaying the original sight stencil along the Windows route
reproduces all 98 observed exploration and visibility reads and selects
(21,23). The choice also depends on the earlier order and incoming RNG.
In the controlled opening the two RNG checkpoints still match for 240
consecutive comparisons through 18,168 ms.

On Windows the scout was still carrying its (30,119) order at 494,743 ms.
From (45.684,102.132) it directly captured Bantha 2032 at (43.5,105.5).
The neighboring Bantha 2033 transferred to P2 in the same update.

In a native opening selected for the reference northern transfer and search
rotation, the first 17 P2 destinations agree. Order 17 originated at the
recorded position (25.5,26.5) and chose (21,23) at 86,338 ms, versus
88,138 ms in Windows. The trace read the rotation from a copy of the RNG
state. It did not supply either the RNG state or the orders. Order 18
differed: native chose (17,20) at 89,048 ms, Windows chose (25,19) at
90,851 ms. These are destination counts; arrival times and intermediate
positions already differ on earlier legs.
For example, the following (47,33) order appeared at 40,396 ms from
(65.5,32.5) on that native run. Windows issued it at 39,796 ms from
(65.75,32.5).

| Seed 2, session 474 | Northern herd | Southern herd | Winner | Finish |
| --- | --- | --- | --- | --- |
| Clone Campaigns recording | P2 at 0:14.111 | P2 at 8:14.743 | P3 | 1:05:20.267 |
| Native, verified opening then live AI budgets | P2 at 0:14.113 | P3 at 3:20.916 | P3 | 1:20:05.260 |
| Native, recording intervals and selected opening | P2 at 0:14.111 | P2 at 4:22.201 | P3 | 44:22.678 |
| Native, recording intervals and unrestricted opening | P2 at 1:30.401 | P2 at 6:01.342 | Undecided at 2:30:00 | Unmeasured |

The unrestricted comparison was stopped after both Command Centers survived
the 2:30:00 checkpoint. The two completed native runs agree on the winner
and differ on capture ownership and finish time. The desktop smoke test
passed. The stock suite passed 135 groups before its 15-minute victory
deadline failed. All 137 passed in a separate run allowing 25 minutes for
that check.

### Seed 2 — P2's eighteenth scout order

The Windows scout reached (21,23) and chose its next destination at 90,776 ms.
The order appeared at 90,851 ms. At entry to the spiral, CRT state
0x51d5a0fc produced 11356, so the search started in direction 0. Both
(25,19) and (17,20) were unseen, in the scout's zone and reachable. Scanning
the same cells in starting directions 0 through 3 produces (25,19),
(24,19), (17,20) and (25,19), respectively. Reconstructing sight along
either recorded approach reproduces all 112 Windows exploration and
visibility reads on this decision. The earlier native choice of (17,20)
follows from rotation 2. Changing target priority would give a wrong
result for a valid original input.

The preceding order also exposed a movement difference. The straight
segment from (25.5,26.5) to (21,23) touches the expanded cliff corner at
(23.25,24.75). Ghidra shows two distance tests in 4a47b0. Beyond five
tiles the scout requests a coarse route. Each retained leg subsequently uses
the ten-tile limit to choose its local solver. Running 4a03c0 from the
original executable on a translated route preserved the tangent turn.
Moving the obstruction 0.01 tile away allowed the shortcut. The native
gameplay regression exercises both cases.

On the first full recording-interval run with commit 6fab01b and the
selected opening, P2 followed the bend at (22.5,23.5), issued (25,19)
at 89,048 ms, and then issued (29,22). The first 19 destinations agreed.
For order 20, native chose (33,20) at 94,152 ms and Windows chose (33,19) at 95,956 ms.
The effect of the bend alone on the later RNG remains unmeasured.

A native selector trace at 88,966 ms recorded state 0x71bf8339 and
rotation 2. That control supplied the previous two recorded search states
so that P2 reached the comparison position. It left the eighteenth search
state alone. The Windows input produced rotation 0 in a separate control
on the integrated build. Neither override is part of gameplay.

The direct approach also concealed two earlier movement differences.
The original scout takes a single partial step to the tree face at
(65.75,32.5) on its ninth order. On the matching recording clock this
restores the following order at 39,796 ms. At the early crossing between
P3's scout and Bantha 2025, the original uses the two units' collision
half-widths. Replaying the crossing reproduces the six-update wait and
Bantha 2025's transition to standing at 18,244 ms.

| Seed 2, build ec4dce1 | Northern herd | Southern herd | Winner | Finish |
| --- | --- | --- | --- | --- |
| Windows recording | P2 at 0:14.111 | P2 at 8:14.743 | P3 | 1:05:20.267 |
| Native, verified opening then live AI budgets | P2 at 0:14.113 | P2 at 4:16.194 | P3 | 48:29.731 |
| Native, recording intervals and selected opening | P2 at 0:14.111 | P3 at 13:49.871 | P3 | 50:58.634 |

The full runs first differed in P2 destination on orders 17 and 16,
respectively. Sixteen additional recording-interval openings selected only
for the initial RNG and northern capture also matched the first 15 or 16
destinations. An independent native trace at (25.5,26.5) confirmed
that (21,23) remained unexplored and matched all 98 Windows queries at
order 17. The next search rotation still depended on earlier updates.

### Seed 2 — livestock occupancy and the search input for order 18

At 14,488 ms the original tile search for Bantha 2018 includes Bantha
2019's occupied tile, (55,0). With the same terrain, start, depot and goal
bounds, including that tile reproduces the first turn at (55,7).
Bantha 2020's first turn is at (52,10). Both head toward the retained
depot approach tile (49,13). The tile search excludes the receiving
building, while continuing to check terrain, other footprints and mobile
occupants. This also preserves the original second turn on the flat
32-by-32 depot fixture.

The corrected route puts 2018 in P2 scout 1963's forward sweep at
15,914 ms. The yielding animal and the scout now follow the original
single-obstacle bypass. The scout visits (55.450172,3.292762) and arrives
at (57,3) at 16,892 ms. On the controlled opening, both the world and CRT
RNG now match for 244 consecutive checkpoints through 18,469 ms.
The first different pair is at 18,545 ms. The Windows pair was
5915 / 2535160853 and the native pair was 15266 / 1000533231.

On build 64da25c, the full recording-interval run selected for the initial
RNG at 451 ms and the northern herd capture at 14,111 ms matched P2's first
18 destinations without supplying subsequent RNG states or destinations.
Order 18 went to (25,19) at 88,438 ms, 2,413 ms earlier than Windows.
Order 19 went to (29,23) at 91,151 ms. Windows chose (29,22) at 93,551 ms.
A separate control supplied the three recorded search states to verify the
selector in isolation. The other full run replayed the recorded AI work
budget through 14,713 ms. Its first different P2 destination was order 17.

| Seed 2, build 64da25c | Northern herd | Banthas 2032 and 2033 | Winner | Finish |
| --- | --- | --- | --- | --- |
| Clone Campaigns on Windows | P2 at 0:14.111 | P2 at 8:14.743 | P3 | 1:05:20.267 |
| Native, recording intervals and selected opening | P2 at 0:14.111 | P3 at 3:58.177 | P3 | 1:21:05.864 |
| Native, verified opening then live AI budgets | P2 at 0:14.113 | P3 at 18:14.155 | P3 | 51:58.638 |

The desktop smoke check passed 60 rendered frames, sound effects, streamed
music and looping. The stock suite passed 135 groups before missing the
15-minute idle-opponent victory deadline. A separate run giving that check
25 simulated minutes passed all 137 groups. The herd-arrival test observes
the standing graphic at arrival, before a worker can gather the animal.

### Seed 2 — Bantha 2022 and the nineteenth scout order

The first different draw on the update ending at 18,545 ms belongs to P3
Bantha 2022. In Clone Campaigns its tile search turns at (12,78), then
(13,79), and enters the Command Center footprint at (13,80). The target
tile itself is admissible. A diagonal entry still checks both adjoining
tiles. The animal reaches (13.5,79.6056976), switches to standing and
initializes its sprite with two draws. After 62e2ca3 the controlled opening
matches both original RNG values at all 308 checkpoints through 23,272 ms.
At 23,347 ms the original consumes two draws as P3 worker 1960 finishes
prefab 2110.

The finalized Windows recording enters P2's nineteenth scout search at
93,476 ms with CRT state 0xb721bf22. The first draw is 3820, giving rotation
zero. Both the original selector and Galactic Genie choose (29,22) with those
inputs. The queued order takes effect at 93,551 ms.

| Seed 2, session 474 | P2 order 19 | Northern Banthas | Banthas 2032 and 2033 | Winner | Finish |
| --- | --- | --- | --- | --- | --- |
| Finalized Windows recording | (29,22) at 1:33.551 | P2 at 0:14.111 | P2 at 8:14.743 | P3 | 1:05:20.267 |
| Native, isolated diagonal-entry fix | (27,16) at 1:30.251 | P2 at 0:14.111 | P3 at 4:58.857 | P3 | 1:43:27.025 |

The native match ran 61284c7 plus the movement change from 62e2ca3 on the
recorded simulation intervals. The run was selected on the 451 ms RNG and
the first northern capture. Subsequent search inputs, orders, captures and
victory came from the simulation. The first different P2 destination was
order 17. Native AI work budgets use host time, so one full game's outcome
does not determine the timing change attributable to this movement fix.

Two separate scout path controls resolve later movement differences. An
occupied intermediate point uses the scout and obstruction footprint sizes.
At 51,810 ms the scout reaches (47.5,24.1000004), then continues to (47,23).
A short local search within joined forest obstacles reproduces the partial
route via (35.25,32.25) to (33.25,32.25). The next order starts there at
65,018 ms. On eight generated obstacle maps, all 224 tested coarse routes
matched the shipped x86 routine, including 67 partial results and eight
failed starts. The comparison supplies both implementations the same
four-level connectivity grid and checks every returned turn.

Two subsequent full matches used the same opening admission and recorded
simulation intervals. Native host-time budgets beyond admission were free
to vary between runs.

| Native revision | P2 order 19 | Northern Banthas | Banthas 2032 and 2033 | Winner | Finish |
| --- | --- | --- | --- | --- | --- |
| 9e9a384 | (27,15) at 1:32.051 | P2 at 0:14.111 | P3 at 12:57.030 | P2 | 2:40:44.338 |
| 76ce73c | (27,15) at 1:33.251 | P2 at 0:14.111 | P2 at 16:56.084 | P2 | 0:50:34.380 |

On the separately clocked Windows opening, 76ce73c matches 310 consecutive
world and CRT checkpoint pairs through 23,422 ms. Prefab 2110 completes on
worker 1960's contribution and the worker switches to its standing graphic
on the following update. Across all four tested coarse-search radii (point,
0.35, 1.25, 2.35 tiles), all 896 native route results match the original on
the supplied obstacle grids, including 251 partial paths and 32 failed starts.

The completed worker retains task 101 while the target remains assigned.
Each worker update entering state 3 sends itself event 514 for order 602.
On the scheduled actor turn, each event searches the six construction
classes in order (18, 6, 8, 10, 9, 7). An unsuccessful search appends a
506 notification to the same queue. Only the first matching 506 clears the
order and notifies the owner. Windows P3 worker 1960 queued three 514s;
P2 worker 1959 queued two. Native c8ce40c matches both checkpoint pairs at
23,572 and 24,097 ms and all 333 consecutive pairs through 25,147 ms.

Both Command Centers produce a worker at 25,222 ms. The original creates
P2 worker 2111 as master 83 and P3 worker 2112 as master 293. Each creation
initializes its standing sprite and heading, followed by three base actor
clock draws. The native worker constructor in 3ee80b6 matches the Windows
world seed 8550 and CRT state 2707869344 at this checkpoint. Original frame
and facing pairs were (7,6) and (1,1). The stock skirmish suite passed on the
isolated worker-constructor change, with the AI winning its two idle-player
matches within the 15-minute limit.

Earlier native 446b6e7 completed another seed-2 match with P2 order 19 to
(27,15) at 1:33.251, the northern capture at 0:14.111, and P2 taking the
southern pair at 4:28.806. P3 won at 2:18:51.668. These match times use
recorded simulation intervals and independently sampled native AI work budgets.

### Trained workers and the northern herd in seed 2

At 25,222 ms both players' trained workers occupy the same tiles as the
Windows reference. The Command Centers place P2's worker at (44.5,15.5)
and P3's at (11.5,84.5). The original ownership callback registers them with
civilian AI immediately. On the next update P2 selects Bantha 2020 and P3
selects tree 2070.

The original coarse route for P2 Bantha 2021 starts at (52.5,0.5) and
passes through (48.5,8.5). Its local search finds both Bantha 2020 and tree
2074 on this first leg. The search also sees the nearby prefab, its worker
and a second tree. It groups overlapping expanded footprints and follows
their boundary before testing which intermediate points it can remove.
Native 519bc5b reproduces both retained bends, (51.8,0.8) and (50.35,7.35),
and reaches the Command Center at 31,229 ms. All 249 recorded graphic IDs
match through 32,957 ms, with a maximum position error of 0.000161 tiles.

The controlled run matches 431 consecutive world and CRT checkpoint pairs
through 32,507 ms. It uses recorded simulation intervals, replays the
locally captured AI work-clock calls through 25,447 ms and holds that work
clock constant afterwards. It does not inject unit positions or RNG states.
The complete games below use the recorded simulation intervals and sample
native AI work time independently.

| Build | P2 scout order 19 | Northern herd | Banthas 2032 and 2033 | Winner | Finish |
| --- | --- | --- | --- | --- | --- |
| Clone Campaigns recording | (29,22) at 1:33.551 | P2 at 0:14.111 | P2 at 8:14.743 | P3 | 1:05:20.267 |
| Native 3ee80b6 | (13,22) at 1:33.851 | P2 at 0:14.111 | P3 at 25:16.404 | P3 | 1:21:15.471 |
| Native ef0ff21 | (27,15) at 1:32.951 | P2 at 0:14.111 | P3 at 12:28.206 | P3 | 1:27:41.329 |
| Native 519bc5b | (27,15) at 1:32.951 | P2 at 0:14.111 | P3 at 3:26.326 | P3 | 1:11:26.946 |
| Native 62f0c49 | (26,15) at 1:33.251 | P2 at 0:14.111 | P3 at 2:46.681 | P3 | 1:40:53.453 |
| Native da1e3e0 | (25,19) at 1:30.251 | P2 at 0:14.111 | P2 at 8:18.345 | P3 | 1:03:46.055 |
| Native a2968f6 | (27,15) at 1:32.951 | P2 at 0:14.111 | P2 at 29:57.647 | P2 | 1:05:20.041 |
| Native cc28e45 | (27,15) at 1:33.251 | P2 at 0:14.111 | P2 at 32:24.276 | P3 | 1:20:44.467 |

On the controlled Windows opening all four northern Banthas agree with native
62f0c49 across 996 position and graphic samples through 32,957 ms. Maximum
position error is 0.000313 tiles. At 33,032 ms hunter 1959 lands the original
strike. Its standing graphic and first food arrive at 33,107 and 33,407 ms.
The newly trained hunter 2111 retains a coarse region waypoint while chasing
live prey around the Command Center. Native da1e3e0 reaches 459 consecutive
matching world and CRT checkpoints through 34,608 ms on the controlled clock.

The da1e3e0 full run captures the southern pair for P2 3.602 seconds after the
recording, and P3 wins 94.212 seconds earlier. The scout's 19th order still
differs in both timestamp and destination. Native AI work time is sampled
independently in each full run, so a change in finish time alone cannot
measure the effect of an individual fix.

### Seed 2 scout updates in a live game and in MG1 playback

Clone Campaigns can run the same scout destination selector during live play
and MG1 playback with different AI information and random state. In the
player update, 0x5cee82 reads the replay manager at game manager offset
0x1614. A positive replay mode at offset 4 skips the scheduled MainAI
and InfoAI calls for that player. The scout's request for a new destination
still reaches 0x586a70 during playback.

At the western edge, the recorded P3 scout reached (1,87) at 77,025 ms.
The playback's first-seen tile counters held 301 in map quarter (0,2)
and zero in the other fifteen quarters when the scout requested a new
destination at 77,325 ms. A live Windows run at the same western edge
counted 796 in (0,2), 379 in (0,3) and 232 in (1,2). Galactic Genie
counted 792, 378 and 231 in those three quarters on an opening that
reached (1,87) at the recorded time.

The recorded scout rejected (1,96) and issued (119,30) at 77,400 ms.
The original selector produced the same destination with Galactic Genie's
tile information, quarter counts and the recorded incoming CRT state
0x5ebcb29e. With the native run's own 0x7969375d, the original selector
and Galactic Genie both chose (119,119). This separates the incoming
RNG difference from the waypoint decision at this position.

P2 also gives different reference values depending on the run. In the
live Windows game with the controlled clock and session seed 474, its
18th order went to (24,19) at 90,853 ms and its 19th went to (20,15)
at 93,253 ms. In the finalized MG1 recording these destinations were
(25,19) and (29,22). Compare actor updates against the same live clock
when tracing the origin of an RNG difference. The recording supplies
the observed command sequence, herd transfers and final result of its
own match.

Two further controls identify the inputs to those comparisons.

- In an independently repeated live session that matched all 1,256 original
  world and CRT checkpoints, P2 tested 49 tiles for order 18 and 56 for
  order 19. The first eligible destination in each sequence passed the
  visibility, passability, zone and reachability checks. Galactic Genie
  visited the same 105 tiles in the same order with the original incoming
  CRT states 0xaa46bc2d and 0xe6ffceb0. On MG1 playback, nine samples
  from 300 through 60,064 ms kept the same P3 first-seen counters.
- Two live Windows sessions with the same world-step schedule first diverged
  at the update ending 51,061 ms. The position-sampled session first showed
  prefabs 2115 and 2116 at the ends of 51,061 and 51,137 ms. The session
  sampled at every random draw ran their seven-draw foundation constructors
  in the updates starting at 51,512 and 52,262 ms. Their first actor timer
  callbacks ran at 51,737 and 52,262 ms respectively. Combining the earlier
  position samples with the later timer samples would give an artificial
  delay between construction and the first actor update.

### Seed 2 wildlife and original AI work time

A live Windows capture supplied 2,511 tactical AI visits over the first
94.455 seconds. Replaying those visits at their recorded world updates
reproduced the active owner, remaining work budget and both tactical phases
on all 1,256 updates. The per-actor run with additional debugger probes had
2,482 visits. Its first different world/CRT pair relative to the lighter
capture was at 51,061 ms. Each workload has its own comparison trace.

Native 1eef597 matches the lightly instrumented Windows world's RNG and CRT
for 596 consecutive updates through 44,903 ms. In the previous build,
wildlife 2042 asked idle huntable animal 2034 to step sideways. The Windows
animal remained at (42.5,30.5) and polled its secondary timer on the
40,999–41,074 ms update. Its missing draw shifted the incoming RNG for
predator 2056 later in the same owner pass.

At 43,178 ms, wildlife 2044 returned towards (41.5,29.5) past stationary
animal 2043. Native 31fe1a4 and the original local solver both choose the
intermediate point (41.41216,28.41927). The Windows position and heading
agree along that leg until another moving animal crosses its path.

### Seed 2 with the Windows AI work clock through victory

The original ran 52,068 world steps and 98,390 tactical visits. The capture
contains 9,166,115 Windows clock readings. Native gameplay consumes those
readings by visit and poll site while computing its own commands, movement,
ownership and victory. If the simulated work differs at a site, the harness
records that difference. Comparisons after the first divergent state measure
the resulting game.

| Build and clock | P2 scout order 19 | First capture of southern Banthas 2032/2033 | Winner and game time |
| --- | --- | --- | --- |
| Live Windows, measured work clock | (27,15) at 1:33.253 | P3 at 5:25.311 | P3 at 1:05:10.134 |
| Native 895fd52, same Windows work clock | (28,21) at 1:34.154 | P3 at 15:48.227 | P3 at 54:51.438 |
| Archived Windows match recording | (29,22) at 1:33.551 | P2 at 8:14.743 | P3 at 1:05:20.267 |

With Windows work timings, 895fd52 matched both RNG states through 49,710 ms.
Its first different end-of-update owner, budget or tactical phase was at
1,088,829 ms. The two games agreed on those scheduling fields in 41,822 of
the 43,827 updates before the native victory. Their common winner leaves
a 10:18.696 finish-time difference.

On the same opening, d6b1e2c extends the consecutive paired RNG match to
50,461 ms. For wildlife 2042 the measured route includes an occupied goal,
a partial local path to its reachable face, and a crossing with wildlife
2044. All 610 sampled 2042 positions through 46 seconds agree within
0.00015 tile. The next difference is in 2044's movement around a recently
stopped neighbor. At 50,536 ms that animal has switched to standing in
the native run. Windows keeps its walking graphic until 50,611 ms.

### Seed 2 scout orders, herd movement and builder cargo

Two stock Windows runs using the same scenario, session seed and frame
intervals first differ in their RNG at 51,061 ms when the debugger records
different AI work timings. P2’s 19th order is (27,15) on the light capture
and (20,15) on the per-actor capture, both at 93,253 ms. Running the original
destination selector on the native visibility grid with each capture’s
incoming RNG reproduces its selection. For the light capture, all 64
quarter counters across orders 16–19 also agree. These checks isolate the
selector. Complete native matches below produce their own RNG and orders.

| Build on the light Windows work clock | P2 order 19 | First capture of 2032/2033 | Winner and game time |
| --- | --- | --- | --- |
| Original | (27,15) at 1:33.253 | P3 at 5:25.311 | P3 at 1:05:10.134 |
| Native 80ff8b7 | (27,15) at 1:32.953 | P2 at 12:37.213 | P3 at 56:32.572 |
| Native 47cd0c9 | (27,15) at 1:33.253 | P2 at 4:02.981 | P3 at 2:18:54.904 |

The recorded Windows work clock ends at the original victory. Native
47cd0c9 continued with its own clock after that point. On this revision
both RNGs match through 64,719 ms and both Food Processing Center sites
match. The P3 foundation appears at (4,83) on the 61,567 ms update and P2
at (37,12) on the 61,642 ms update. The first subsequent RNG difference
comes from P2 scout 1963 restoring its standing graphic after its
movement child fails. Native 5158932 reproduces those two draws and matches
both RNGs through 65,621 ms.

The original builder’s task 101 credits its current load when an eligible
economic building finishes. It credits the fractional amount to the bank
and sends the integer part in its AI notification. Native d8efb81 reproduces
P3’s 1.436159 food deposit at 99,188 ms. P2’s 1.114410 deposit occurs at
110,146 ms versus 109,921 ms on Windows. The separate 10-food delivery
occurs at 109,621 ms versus 111,948 ms. Both players’ food balances agree
at two minutes. The original task was exercised on nine building types,
eight cargo types and two quantities before applying the shared credit.

Native 23f610c matches both original RNG states on every update from
startup through 77,402 ms (1,029 consecutive pairs). Bantha 2030’s depot
approach includes two stationary herd members, a partial route, ten failed
retries, and a fresh movement child. Its 1,079 observed positions through
94,455 ms agree within 0.0011 tile, with the same graphic at every sample.
The next RNG difference is at 77,477 ms. Gaia animal 2053 finishes its
walk too early at an occupied forest edge.

P2 worker 2120 selects Bantha 2082 at 76,127 ms. Both Banthas score −60,
so the first record wins. Native 4d681f7 registers 2082 at the end of the
50,160→50,235 ms update and 2083 at the end of 50,536→50,611, matching
their original order before capture. The food-distance timer in 2000e8f
refreshes on the same six updates through 75,226 ms as Windows. Across all
497 measured updates from 40,023 through 77,252 ms, both records match the
original slot order, distance and depot ID. This includes the distance change
from three tiles per animal to two before the worker makes its choice.

In the original, worker 1959 is already within reach of both its food
source and the Command Center when its load fills at 95,657 ms. The two
movement children complete in place. Native eb93f32 preserves the work
graphic, deposits 10 food at 95,807 ms and resumes collecting at 96,108 ms.

### Seed 2 scout sight, destination checks and production payments

At 52,487 ms P2 scout 1963 crosses into (47,22) and snaps to (47,23).
Its transient sight reveals (51,21). Both games then reserve (52,27) at
52,637 ms. Gaia animal 2034 affects an earlier decision. On the update
ending at 47,833 ms the original rejects (43,30) and (43,31), then
reserves (43,35). Original 4a1b30 excludes the querying actor and tests
the candidate point against closed, expanded obstruction bounds.
Native 38530bb and 78ca75b reproduce both events. All 14,400 bytes of
P2’s exploration information match the live original at 81,384 ms.

On fresh Tiny Arid, Reytha, Hoth, Kessel and Zaloriis maps with seed 2,
the original scout queried all 14,400 integer destinations per map.
The native admission results agree on all 72,000 queries. Each original
map was generated through 4df9b0 and its terrain path grid was rebuilt
before querying. Path reachability is a subsequent check.

Training and research reserve resources when selected and debit the bank
at local command dispatch. With the livestock strike and return fixes,
both players’ food, carbon, ore and nova balances match bit-for-bit on
1,525 consecutive seed 2 updates through 114,652 ms. The next difference
on the measured opening is P3’s 10-food delivery at 114,727 ms.

| Seed 2, session 474 | P2 order 19 | P3 captures 2032/2033 | Winner and game time |
| --- | --- | --- | --- |
| Clone Campaigns | (27,15) at 1:33.253 | 5:25.311 | P3 at 1:05:10.134 |
| Native 2000e8f | (27,15) at 1:33.253 | 10:56.915 | P3 at 1:05:59.990 |
| Native c445e50 | (34,18) at 1:33.253 | 12:56.432 | P3 at 1:10:56.541 |

These runs use the reference’s controlled opening and recorded AI work
budget. The recording ends at the original victory. Native simulations
that run longer use the Mac clock for the remaining work budget.

### Arid mixed-civilization starts and two full reference matches (December 2)

For Arid seeds 1 and 2, all 64 ordered civilization pairs per seed matched
the original map routines. The comparison covered all 5,529,600 terrain,
elevation and slope bytes, all 258,516 objects in creation order (ID,
owner, unit, facing and both coordinates), and the final map RNG for each
of the 128 starts. Eight separate native conquest games using different
factions completed against an idle opponent. Those games exercise play
after map creation, without providing a reference for two active AIs.

The scout destination footprint check also matched the original routine
on all 576,000 tile queries across Arid, Reytha, Hoth, Kessel and Zaloriis,
seeds 1–8. This measures the initial footprint check. Route availability
and the subsequent movement still have separate discrepancies.

| Two active AIs | Clone Campaigns | Native 671dc9a |
| --- | --- | --- |
| Arid seed 2, session 474 | P3 wins at 1:05:10.134 | P3 wins at 1:47:41.821 |
| Arid seed 4, session 607 | P3 wins at 1:02:23.103 | P2 wins at 1:06:30.613 |

On seed 2 the first 30 P2 scout destinations matched, including order
19 at (27,15) at 1:33.253. P3 captured both Banthas 2032 and 2033 at
11:37.155 versus 5:25.311 in Clone Campaigns. On seed 4 both engines
placed P2’s first prefab at (107,71) and P3’s at (60,13) using the recorded
opening AI work budget. The P2 scout crossed the unworked foundation.
The original registered the movement obstruction at 4.055 seconds, on
the builder’s first work update. P2’s scout then matched the original
position to within 0.001 tile through 23.497 seconds.

### Scout paths and complete matches on the December 2 build

The native short-path check matched the original executable on every tile of
one 120 × 120 Arid map (seed 2, first scout). In a separate sample of
20,222 queries across five maps and 24 starting configurations, six raw
path results differed. In all six cases both engines rejected the destination
during the preceding admission check. These comparisons measure scout
destinations at startup. Moving units change the obstacles during a match.

| Measured event | Clone Campaigns | Native a3e3969 |
| --- | --- | --- |
| Seed 2, P2 scout order 19 | (27,15) at 1:33.253 | (27,15) at 1:33.253 |
| Seed 2, P3 captures Banthas 2032 and 2033 | 5:25.311 | 5:38.529 |
| Seed 2, winner | P3 at 1:05:10.134 | P2 at 1:57:32.494 |
| Seed 4, winner | P3 at 1:02:23.103 | P3 at 1:07:00.880 |

Both runs replay each original AI work allowance through the Windows victory.
This comparison reuses the last measured allowance for the rest of the
native match. Seed 2 shows how opening agreement can coexist with a
different winner.

On seed 4, Windows widened its local search when the scout reached the edge
of a forest. The larger search found turns at (85.75,76.75) and
(85.75,77.75). Native 80fb8ad follows both and matches P2’s position to
within 0.001 tile through 27.172 seconds, including the next order to
(91,80). The first position difference on that order occurs at 27.247 seconds.

### Exhaustive startup scout queries across five maps

Each row compares the selected scout's native short-path result against the
original x86 routine at every tile of one 120 × 120 map. The final column
counts differences that survived the game's preceding footprint check.
The original footprint routine was run separately on the same starts.

| Map | Seed | Scout owner | Tiles | Raw differences | Differences after footprint check |
| --- | ---: | ---: | ---: | ---: | ---: |
| Arid | 2 | 1 | 14,400 | 0 | 0 |
| Hoth | 2 | 1 | 14,400 | 0 | 0 |
| Kessel | 2 | 2 | 14,400 | 1 | 0 |
| Reytha | 7 | 2 | 14,400 | 1 | 0 |
| Zaloriis | 2 | 2 | 14,400 | 35 | 0 |

All 72,000 combined decisions matched. Pathfinding after the opening still
depends on moving obstacles, orders and RNG. In an isolated A/B comparison
on Arid seed 4, preserving the scout's retry budget extended P2's agreement
to 24 consecutive orders. Clean builds of dfa679d and d098380 both match
the first 12 P2 orders. On order 13 at 68.621 seconds, Clone Campaigns
chooses (116,80) and native chooses (116,70). P3 matches the first 16 orders
on both integrated builds.

### Two-AI skirmishes on a common revision

| Arid match | Clone Campaigns | Native 4a0b188 | Native finish difference |
| --- | --- | --- | --- |
| Seed 2, session 474 | P3 at 1:05:10.134 | P3 at 1:04:53.019 | 17.115 seconds earlier |
| Seed 4, session 607 | P3 at 1:02:23.103 | P3 at 1:24:37.720 | 22:14.617 later |

On seed 2, P2's 19th scout order matched at 1:33.253, but P2 captured
Banthas 2032 and 2033 at 10:20.276. In Clone Campaigns P3 captured both
at 5:25.311. The first different world/CRT pair occurred at 216.394 seconds
on seed 2 and at 20.872 seconds on seed 4. On the earlier eb903c7 build,
P2 won seed 2 and seed 4 was still undecided at the 9:48:02.405 simulation
limit. Match outcomes remain sensitive to changes in the opening.

| Arid match | Native 18b8894 | Difference from Clone Campaigns |
| --- | --- | --- |
| Seed 2, session 474 | P3 at 1:12:35.296 | 7:25.162 later |
| Seed 4, session 607 | P3 at 2:59:19.718 | 1:56:56.615 later |

On 18b8894 both matches use the original recorded AI work budgets up to
the Windows victory. The longer native runs reuse the final budget after
that point. Seed 2 agrees on both RNG states through 3,132 updates and on
P2’s 19th scout order. Native P2 captures both Banthas at 6:56.034.
On seed 4 the first RNG difference remains at 20.872 seconds. P2’s first
24 scout orders match in the full match. At 1:43.466 P2 orders its scout
to (100,57), while Clone Campaigns orders (30,30). P3’s first 20 orders
match. At 1:28.518 native picks (105,16) and Clone Campaigns picks (105,15).

For P2 order 25 on seed 4, the original scout reaches (103,53) and enters
the spiral search with CRT state 0x5b274329. Its first eligible candidate
(99,50) fails the local path check, which triggers the quarter-corner
fallback. Native 18b8894 arrives at the same position with state 0x23caa605
and accepts (100,57). In a controlled replay, changing only the selector’s
incoming CRT to the Windows value reproduces the rejection at (99,50),
the fallback to (30,30), and the order at 103.466 seconds. The production
simulation still needs to generate that incoming state naturally.

| Arid match | Clone Campaigns | Native 1c40b09 |
| --- | --- | --- |
| Seed 2 | P3 at 1:05:10.134 | P2 at 1:35:44.879 |
| Seed 4 | P3 at 1:02:23.103 | P3 at 1:55:46.087 |

On seed 2, native P3 now captures both Banthas at 6:35.604, the same owner
as the original and 70.293 seconds later. The first different RNG pair is
at 264.829 seconds. The 19th P2 scout order still matches. Seed 4 retains
the first 24 P2 scout orders and the first 21 P3 orders. P2’s 25th native
order arrives at 1:58.704 and targets (101,57). The selector control above
covers 18b8894. These longer match runs reuse the final Windows AI budget
after each original victory.

On 1c40b09, P2 reaches (103,53) at the same time and rejects the same local
candidate (99,50) as Windows. Its different incoming RNG picks the west-edge
fallback (0,29). A coordinate conversion bug then discards that order,
leaving the scout standing until 118.704 seconds. The original executable’s
705 dispatch accepts (0,29), stores it under task 605 and calls the movement
constructor with both coordinates intact. With cae70ae the native scout
receives the edge order at 103.466 seconds and takes its first step at
103.541. An isolated control that supplies the original incoming RNG picks
(30,30) at 103.466 on either build.

Final opening replays on fc6a6f2 extend to 8:34.937 on seed 2 and
1:58.930 on seed 4 (nominal limits 515 and 119 seconds). Seed 2 matches
the first 3,557 consecutive RNG pairs through 4:27.231. The first
difference is at 4:27.306. All 6,855 sampled AI work records match.
P2’s 19th order still matches. Native P3 captures Banthas 2032 and 2033
at 7:24.275, 1:58.964 later than the Windows capture. Seed 4 retains
24 matching P2 orders and 21 matching P3 orders. P2’s 25th now arrives
at the original time of 1:43.466 and targets (0,29). The original target
is (30,30). The latest complete matches in this table are on 1c40b09.

### Afternoon two-AI comparisons

| Build | Seed 2 (Windows P3, 1:05:10.134) | Seed 4 (Windows P3, 1:02:23.103) |
| --- | --- | --- |
| fc6a6f2 | Undecided at 9:48:02.405 | P3 at 59:42.911 |
| b367baf | P2 at 5:08:12.049 | P2 at 2:12:25.878 |
| aa4c8b0 | P3 at 1:13:27.200 | P2 at 1:37:53.630 |
| e8a7ad8 | P3 at 1:36:11.694 | P2 at 3:13:21.436 |

On b367baf, seed 2 P3 captures Banthas 2032 and 2033 at 7:59.725;
Windows P3 captures them at 5:25.311. The drivers reuse the last original
AI work budget after the Windows victory. On fc6a6f2 the seed 4 match ends
before that cutoff. Its P2 prefab 2130 matches the original site (109,71),
builder 1986 and foundation time 51.137 seconds.

### Seed 2 worker and wildlife updates through 4:57.957

On `5e6abb0`, Galactic Genie reproduces 3,966 consecutive pairs of world and
CRT random states in the Windows seed-2 opening with session seed 474. Both
runs use the recorded Windows AI work budget. The native run computes its
own movement, resources and random draws.

| Simulated time | Windows observation reproduced in the native run |
| --- | --- |
| 4:26.781 | P2 worker 2124 has delivered 10 of its 20 assigned carbon. Worker 2129 has delivered 20. The economic AI reassigns 2129 to food. |
| 4:32.717 | Worker 2132 deposits food while already touching its next carcass. Its return movement child completes on the deposit update. |
| 4:37.148 | P3 worker 2125 keeps its carbon-carrying animation when it moves to the newly felled tree. |
| 4:38.125 | Wildlife 2047 waits in place because 2048 covers its destination. Its movement action retains the walking animation through ten short-path attempts. At 4:40.679, Gaia forwards the failed action in its owner event callback. |
| 4:48.560 | Worker 2122 stops at the original stump position (47.259995, 19.5). Its carrying graphic changes to the work graphic at 4:48.710. Integrating four 0.06-tile steps on the reflected map axis had delayed this transition by one update. |
| 4:49.235 | Wildlife 2052 stops at the first corner beside 2053. In an isolated original-executable control, moving the destination from 0.149 to 0.159 tiles beyond the peer's face requires a second waypoint. |

The first different pair on this build is at **4:58.032**. Native wildlife
2044 consumes two draws when it switches to standing. Complete-match results
and capture timing are tracked separately above.

### Seed 2 wildlife crossings and livestock selection

On `b070e96`, wildlife 2043 and 2044 follow the recorded Windows positions
through their crossing at 4:55–4:59 within 0.001 tile. Each animal integrates
the step that its preceding update admitted. The test also checks both pauses
when the other animal crosses its next predicted step. The native run with the
recorded AI budget matches 4,109 consecutive world and CRT random states
through **5:08.709**.

Two later checks compare individual workers against the same seed. At
5:12.916, P2 worker 2120 enters the carcass work range on its fifth westbound
step at original x=48.1191063. Preserving that coordinate through the range
check restores the standing and working graphics on the next two updates.
At 5:17.198 the Windows food table gives Banthas 2018 and 2019 the same base
score of 4. Worker 2111 is already chasing 2018. Its gather, attack and move
actions hold three references to that Bantha. The original selector adds 200
to its score, so P2 assigns worker 2114 to Bantha 2019. Galactic Genie now
makes the same choice. A separate original-executable control counts three
references during approach, two on entering the attack animation, one after
the attack child is cancelled, and zero after the gather action is destroyed.

### Depot return paths and obstruction registration

Two original Windows runs exercise the same destination-hull entry search.
On seed 2 at 4:51.487, worker 2124 returns carbon past tree 2069. The
original local search visits the entry at (46.28537, 9.31463) after the
corner at (46.8, 8.8). Removing that entry from the forward search sends
the worker to (44.8, 10.8) and delays the 7.35917 carbon deposit by 750 ms.
With the entry restored, the bank changes at 4:56.231. On seed 4, worker
1986 uses (100.8, 79.2) and (101.56817, 79.60225) to round a tree beside
the Command Center. P2 places its prefab at (109, 71) at 0:51.137.

The seed 2 delivery at 5:33.423 provides an independent check on moving
obstacles. Stock worker 2122 stands at (46.69951, 18.75867) when 1957
requests its route. Substituting just that rectangle in the earlier native
obstacle list removes an extra bend and reproduces both original waypoints.
With newborn units registered as obstructions, 2122 reaches the position
naturally and 1957 deposits its ten carbon on the recorded update.

Local Windows logs for these checks are in
`seed2-stock-opening335exterior-2026-12-02`,
`arid-seed4-original-2026-12-02/seed4-607-depotqueue-69.log` and
`seed2-stock-opening327depot-2026-12-02`. Original simulation times are
independent of how fast the comparison runs on the host.

### Seed 2 opening through 5:45.431

With the Windows AI work budget, all 4,598 consecutive world and CRT random
state pairs match through 5:45.431. That comparison covers both scouts and
the opening economy in a single run. It measures the RNG sequence and does
not establish that every object has identical coordinates at each update.

At 5:24.861, worker 1958 carries carbon home past several workers at the
Command Center. Clone Campaigns compares a ray's intersection with the
obstacle edge before it stores the intersection as a float. Rounding sooner
admits a point just behind the ray's origin. Computing travel costs from the
stored coordinates also matters for an independent wildlife path at 0:44.228.
The original x86 search and the native search now agree on all four exit
chains for the worker. Its route follows the same five waypoints and reaches
(49.65307, 13.86955) at 5:33.273. The worker keeps its clipped destination
active for the next local search and deposits 10 carbon at 5:33.873, on the
same update as Clone Campaigns.

The local reference captures are in `seed2-stock-opening346exits-2026-12-02`
and `seed2-stock-opening44exits-2026-12-02`.


### Carbon Processing Center site at 5:35

In the seed 2 recording, P2 evaluates the half-tile center (41.5, 27.5) on
the update beginning at 5:34.849. Its placement command submits (41, 27) on
the following update. Both call the original building master’s placement
routine (`0x5c7b50`). Gaia animal 2044 overlaps this site. Fifteen isolated
tests of the loaded master 562 against animal master 1249 varied the owner
and position. A live mobile Gaia or owned animal could vacate the footprint.
A hostile animal blocked it when both axes overlapped, including at a corner.
Exact face contact left the site available. The native match now chooses
(41, 27) from the placement candidates. It previously chose (41, 25).

The local capture `seed2-stock-opening335valid-2026-12-02` records the two
original calls. Its debugger instrumentation changed the AI work budget
after 5:16.443. The lighter capture `seed2-stock-opening354final-2026-12-02`
independently confirms the same site and matches the canonical world and CRT
states on all 4,707 updates. Worker positions are in
`seed2-stock-opening348actors-2026-12-02`.

With the recorded Windows AI work budget, native commit `30ace66` matches
4,636 consecutive original world and CRT random-state pairs through 5:48.284.
On the next update, ending at 5:48.359, stock P2 worker 2120 publishes
standing graphic 7041 and consumes two draws. The native worker reaches its
remembered destination on the same preceding update and already shows 7041,
but omits both draws. The actor calls are in
`seed2-stock-opening371last-2026-12-02`.

Builder 2142 already takes a different route by 5:35.149. Its largest per-axis position difference across
179 original samples through 5:48.434 is 1.95 tiles.

### Returning to a depleted carcass

In seed 2, P2 hunter 2120 was returning from the Command Center when carcass
2082 disappeared. The Windows worker continued to its last reported position
and released the carcass reference. That distinction affected other workers.
When hunters 2132 and 2136 chose a target at 5:45.881, both picked carcass
2083. Hunter 2120 reacquired it later, at 5:48.509. Galactic Genie now
reproduces those choices using the shared gather action. Worker 2114 also
delivers food on the original update at 5:53.987.

On the integrated replay at `22cc537`, all 187 bank changes for P2 and P3
through 6:01.495 matched the Windows recording. The following P3 food
delivery was one update early, at 6:01.571 versus 6:01.646. The replay used
the recorded frame intervals and AI work budgets. These bank comparisons
do not establish exact positions or RNG states for every actor. The original
actor and bank captures are archived locally under
`seed2-stock-opening348actors-2026-12-02` and `seed2-p3-depot355-2026-12-02`.

### Seed 2 after restoring the gatherer's standing animation

In `fc4acfd` hunter 2120 keeps its walking sprite until the gather action
consumes the completed movement. Restoring standing sprite 7041 then consumes
the original two random draws. With the recorded Windows AI work budgets,
the two RNG states match for 4,637 consecutive updates through 5:48.359.
The first difference is at 5:48.434. Native builder 2142 changes its animation
while the Windows builder is still walking toward the Carbon Processing Center.

| Measurement | Clone Campaigns | Galactic Genie (`fc4acfd`) |
| --- | --- | --- |
| P2 scout order 19 | (27,15) at 1:33.253 | (27,15) at 1:33.253 |
| P3 captures Banthas 2032 and 2033 | 5:25.311 | 5:25.311 |
| Bantha 2033 returns to Gaia | 11:16.736 | 7:14.425 |
| Winner and finish time | P3 at 1:05:10.134 | P3 at 1:07:33.395 |

The native victory trigger fired 2:23.261 later. After the Windows finish
the replay used native AI budgeting. The complete comparison and a separate
seed 4 opening are archived locally under `seed2-lost-target-2026-12-02`.
Seed 4 matched for 865 consecutive updates through 1:05.095. The two-minute
seed 4 check used that scenario's own Windows work budgets.

### Seed 2 builder approaching the Carbon Processing Center

At 5:34.999 P2 builder 2142 starts at (44.891304,15.654714). The Windows
regional planner returns the foundation at (41,27). The first leg exceeds ten
tiles, so its movement controller uses the tile planner. The route turns at
(41.5,18.5) and continues to (41.5,26.5). With `e258393`, all 179 sampled
positions through 5:48.434 are within 0.00023 tiles of Windows. The earlier
direct approach differed by up to 1.95 tiles.

With the recorded AI work budgets, `bae1888` matches both RNG states through
5:48.434 (4,638 updates). The next difference is at 5:48.509. The local
reference capture is `seed2-stock-opening348actors-2026-12-02`.

### Local search expansion at the Command Center

P2 woodcutter 1957’s depot trip isolates two different map-cell tests.
At 6:04.875 the original planner searches for a route around the workers
south of the Command Center. All 16 sampled building cells have map word
`0x24304` and movement mask `0xf9`. The masked word is zero. The initial
row scan (`0x4a9330`) also admits cells with bit `0x4000` set and a class
other than `0x500` under mask `0x3f00`. The perimeter scan (`0x4a9880`,
`0x4a9b10`) tests only the movement mask. Its wider area admits additional
workers, but the building strip ends at the original search boundary.

Commit `3648a5a` preserves that strip. The worker passes (45.808,16.050),
heads for the west face at (44.8,12.8), and delivers ten carbon at
6:09.611, on the same update as Clone Campaigns. The reduced gameplay
regression reproduces both waypoints. The private recording
`seed2-stock-night1957only-2026-12-02` matches all 4,860 canonical RNG
checkpoints through 6:05.103. The later payment is independently recorded
in `seed2-stock-opening371last-2026-12-02`.

### Seed 2 powered-building placement

At 6:01.797 P3 evaluates 271 candidates for a category 16 building (master 87).
A registered Power Core changes the initial placement grid from 60 to 0.
Construction sites already count as registered Power Cores. The placement
controller then scores nearby owned buildings and resources and uses distance
from its anchor to break equal scores. Both (14,89) and (15,92) score 3,000.
The native scan on `0bf63eb` agrees with Windows on all 271 scores,
candidate coordinates and current best sites. The foundation appears at
(14.5,89.5) on 6:01.947. Worker 1960 takes the original route around the
foundation and delivers carbon at 6:12.991.

On the recorded Windows AI work schedule, both simulation RNG words match
for 4,871 consecutive updates through 6:05.930. The first difference is at
6:06.005. The local original captures are
`seed2-stock-nightBuilding87-2026-12-02` (site scan) and
`seed2-stock-night1957only-2026-12-02` (foundation creation).

### Seed 2 gatherer retry at a crowded carcass

P3 worker 2141 deposits ten food on 6:05.328, then tries to return to
carcass 2025. The local search reaches (15.490680,79.681763) at 6:05.629.
That point is outside harvesting range. Worker 2137 blocks the next leg.
The local solver reports failure and the movement action retries the same
destination at 300 ms intervals. It restores the standing sprite on 6:08.408.
The worker sets off for a different Bantha on 6:08.783 and starts harvesting
at (16.860119,81.826233). The closer partial waypoint for another gatherer,
2127, allows that worker to resume work immediately.

On `d727120`, all 331 sampled positions and carried food amounts for 2141
agree with the original from 6:05.253 through 6:30.050, within 0.000045
tiles and 0.000002 food. The reference capture,
`seed2-stock-nightWorkers380-2026-12-02`, reproduces all 5,192 original
world/CRT RNG pairs through its final sample. On the same AI work schedule
the native opening matches 4,940 consecutive pairs through 6:11.115.

### Seed 2 wildlife beside the Carbon Processing Center

Gaia animal 2044 rounds the building corner at (39.5,28.5) on its way
to (39.7472,25.9824). The point remains fractional after the corner.
At 6:11.190 the animal enters range and returns to standing. The Windows
actor trace records two draws for graphic 17. On `64c939a` its standing
position differs by less than 0.00007 tile. Mirrored gameplay fixtures
exercise the same turn in both directions.

Gaia animal 2042 requests a point occupied by another animal. At 6:06.381
the original local solver returns a partial route with four nodes, including
the origin. It rounds both exterior corners, then enters the obstacle hull
and finishes at (39.52465,28.84977). Previously the native movement child
stopped at the second corner on 6:13.216. The gameplay regression on
`8e0ae96` checks the final leg into the hull.

Both native RNG words match the Windows game on 5,045 consecutive updates
through 6:19.000 using the recorded AI work schedule. The first different
pair occurs at 6:19.075. The original actor poses, local route and graphic
callbacks are in the private `seed2-stock-nightWorkers395-2026-12-02` capture.

### Seed 2 carbon delivery at the Command Center

At 6:18.324, worker 2136 heads back to the carcass while woodcutter 2122 passes
with ten carbon. Clone Campaigns starts its five-point local path exactly on
the edge of the neighboring worker’s collision box. Projecting the physical
step onto the native map and back shifts the start one float inside that box.
The two routes leave the crowd on opposite sides.

On `719634f`, all 395 recorded positions of worker 2136 from 5:51.060
through 6:20.650 agree within 0.000048 tile. The woodcutter delivers ten
carbon at 6:19.675 in both engines. Across its last 72 updates the maximum
position difference is 0.000239 tile and every carried amount agrees.
With the recorded AI work schedule, seed 2 matches 5,184 consecutive
world and CRT RNG pairs through 6:29.449. The first difference is at
6:29.524. The original actor trace and replay check are in the private
`seed2-stock-nightCutter2136-2026-12-02` and `seed2-2122-depot-2026-12-02`
research directories.

### Seed 2 military defeat and scripted resignation

The packaged Moderate personality can concede while the losing player still
owns units. Its `resign.per` rules check elapsed time, workers, admitted
soldiers and objectives before setting goal 1 to 19. They queue deletions,
then a resignation. Commit `1fccedf` routes these actions through the normal
command queue. The player leaves the game when the resignation executes.
Other units can survive and other active players continue playing.

On a seed 2 native run built from `46b69d4` with that command change, P2
still had 21 workers and 20 admitted soldiers at 65 minutes. At 1:11:40.017
it had zero workers and two soldiers and set goal 1 to 19. At 1:11:40.092
the scenario awarded P3 victory. The run started from the scenario with
normal unit and RNG state. It used the recorded Windows AI work clock through
the canonical P3 finish at 1:05:10.134, followed by the host clock. The
6:29.958 difference is a measured full-game gap on this run.

An independent Windows run also gave P3 victory, at 1:04:11.109. On that
frame P2 had lost its Command Center, still had five workers and 24 completed
class-18 buildings, and still had goal 1 set to zero. A third Windows match
previously captured goal 1 reaching 19 before P2's buildings disappeared.
These outcomes distinguish an ordinary scenario victory from a scripted
concession. The independent game departs from the canonical RNG trajectory
at 6:38.008 and resumes host timing after a break in observation.

Commit `46b69d4` supplies the allied holocron and hill predicates that
protect players with victory objectives. The two original predicates were
executed across 1,152 fixture evaluations. Commit `c334bda` supplies tribute,
population comparisons and localized taunts used by the same personality.
For 140 tribute packets, the original handler produced all 980 expected
resource and statistic updates, including capped payments and tax.
`seed2-scripted-resignation-2026-12-02` contains the private recordings
and controls. The independent Windows army census is in
`seed2-stock-nightArmy474-2026-12-02`.

### Two full Arid skirmishes with the same native revision

On `c334bda`, P3 won both native skirmishes and both canonical Windows
skirmishes. Seed 2 finished at 59:18.123 on the Mac and 1:05:10.134 on
Windows. Seed 4 finished at 2:42:53.013 on the Mac and 1:02:23.103 on
Windows. Both native runs used the original recorded AI work budgets through
the end of the corresponding Windows game. Seed 4 then used the Mac clock.

On seed 2, native P2 had two workers and two admitted soldiers when the
shipped personality set goal 1 to 19. An independent native run repeated
the victory on the same update. In a third run, blocking only P2's scripted
deletion and resignation actions once it reached 19 kept the match running
for the entire ten-second observation window. The first 47,378 world/CRT
pairs were identical. The first difference was the normal victory update.

The independent Windows army census also tracked eleven workers changing
from P2 to P3 between the 40- and 60-minute samples. Following each
runtime ID across successive native samples found zero such transfers on
`c334bda`. Those Windows samples record ownership. They do not identify
the command or actor that produced each change.

Commit `88c8901` filters already-moving hostile units out of fresh army
target searches. The underlying movement check was tested with 120 original
PE admission cases. Commit `f3611bd` adds automatic conversion selection
for computer-controlled Jedi. The original controller ranks visible eligible
targets by maximum HP divided by distance, with an extra four tiles in the
denominator for scouts. There are 376 original selector comparisons and 16
controller-dispatch cases. In a normal seed 2 match, P3 Jedi 2482 and 2566
issued their first observed force orders against P2 worker 2531 at 56:19.062.
See the local research directories `seed2-scripted-resignation-2026-12-02`
and `seed2-automatic-jedi-2026-12-02` for the recorded comparisons.

### Army targeting and Jedi comparisons on two seeds

On source `abf1a82`, native P3 won seed 2 at 1:54:32.938. Windows P3 won
at 1:05:10.134. The same source on seed 4 gave P2 victory at 1:16:45.711.
Windows P3 won seed 4 at 1:02:23.103. Both native runs used the original
work schedule through the Windows finish, followed by the Mac's clock.
On seed 2 the first 5,359 world and CRT RNG pairs agree through 6:42.589.
P2 scout order 19 targets (27,15) at 1:33.253, and P3 captures Banthas
2032 and 2033 at 5:25.311. P2 reaches resignation goal 19 with one
worker and two admitted soldiers one update before native victory.

An independent Windows seed 2 match captured successful Jedi conversions
at the original owner-change routine. At 51:45.282 P3 Jedi 3316, master
180 with effective copy ID 44, finished action 104 and converted P2 worker
1958. At 52:39.347 the same Jedi converted P2 worker 1959. The original
action calls `55b820` at `568bf7`. This observer matched the canonical
match through 3:18.213 and first diverged at 3:18.289. These times belong
to that independently running Windows game.

Native `abf1a82` recorded two worker conversions from P3 to P2, at
55:32.516 and 1:36:09.364, and zero in the opposite direction. A separate
native comparison using `c334bda` plus the moving-target filter and Jedi
selector did observe P3 Jedi 2584 convert P2 worker 2136 at 1:07:13.490.
This transfer occurred after the recorded Windows work schedule ended.
The source-pinned run and both original ownership traces are archived
locally under `seed2-automatic-jedi-2026-12-02` and
`seed2-stock-nightJedi474-2026-12-02`.

### Seed 2 forest approach and tree graphics

At 385,468 ms worker 2153 starts at (44.5, 15.5). The original coarse
search ends at (35.5, 25.5), adjacent to tree 533. Its tile search
inserts the turn at (35.5, 24.5). Previously the native worker walked
directly toward the tree and struck 975 ms early. With the regional
route, the first hit occurs at 403,640 ms. All 115 paired samples agree
on the worker graphic and tree HP, with maximum position error under
0.00090 tile. A separate seed 4 control is unchanged for 2,661 updates.

At 409,646 ms tree 533 has zero HP. On the following Gaia update the
original selects dying graphic 5141 for this type-30 tree and draws once
at return address 423747. Worker 2153 then selects standing graphic
7258 on P2's turn. The native run with both corrections matches 5,478
consecutive world and CRT checkpoints through 411,525 ms. At 411,600 ms
the original selects standing graphic 5140 and then dying graphic 5141
for tree 1635. P2 previously saw this tree and lost sight of it. The
original creates P2's remembered standing tree before selecting the dying
graphic for the live tree. The observer test at 550880 and the sprite
copy at 46fbf0 were checked against 512 visibility combinations and 16
constructor cases in the original executable. Tree 533 has no eligible
observer. With the shared correction, build 28d3eac matches 5,683
consecutive world and CRT checkpoints through 426,915 ms. Its first
different pair occurs at 426,990 ms.

The full seed 2 run on 2b47789 plus the forest route ended with P3 winning
at 1:12:16.150, versus P3 at 1:05:10.134 on Windows. The separate build
on ea0a234 plus the tree sprite correction ended with P2 winning at
1:00:01.596. The builds include intervening simulation changes. These
outcomes do not isolate the effect of the tree sprite. Local raw captures
are under `seed2-stock-nightWorker2153-2026-12-02` and
`seed2-stock-nightWorker412b-2026-12-02`, with paired checkpoints and
full matches under `seed2-2153-tree533-2026-12-02`.

### Seed 2 wildlife and returning woodcutters

At 423,163 ms the original point search for animal 2047 selects animal
2048 as its obstacle. It visits two vertices and returns the starting
point and one corner. The move ends at 426,990 ms. Build `caa9aba`
restores this route and matches 5,917 consecutive world and CRT pairs
through 444,500 ms. A second original search with four obstacles and a
clipped endpoint verifies the same range check on a longer route.

Animal 2046 then walks diagonally across open ground. From the recorded
starting pose, integration in the original axes reproduces all 38
binary32 positions. At 444,575 ms its footprint remains 0.500102 tiles
from the destination, just outside its half-tile stopping range. It
stands one update later. Build `e1cd8a8` matches 5,964 consecutive
world and CRT pairs through 448,027 ms. Both wildlife corrections left
all 7,989 sampled seed 4 updates through 600,084 ms unchanged in their
respective same-source comparisons.

The next discrepancy affects worker 2153 returning to tree 533. In
the native trace, moving worker 1958 triggers a new path at 446,527 ms.
The original continues straight on the following update, waits later on
the return leg, and switches to standing at 448,103 ms. Suppressing
the initial contact alone restores the direction but starts work early.

In the complete `e1cd8a8` seed 2 replay, P3 won at 1:20:01.654.
Windows P3 won at 1:05:10.134. The measured Windows AI work schedule
ends at the original victory. Native uses the host clock thereafter.
The reference scenarios record Command Center elimination, so surviving
workers or other buildings can remain at victory. Local captures are in
`seed2-stock-nightBuried520-2026-12-02`,
`seed2-stock-nightWildNotify522-2026-12-02`,
`seed2-stock-nightCutter450-2026-12-02` and
`dec2-night-integrated-matches/e1cd8a8`.

The simultaneous 1958/2153 recording has 6,724 canonical checkpoints
through 505,101 ms. Worker 1958 doubles back near (47.85, 16.0) at
425 seconds. Native skips the return and reaches the crossing about a
second early. At 446,527 ms Windows places 1958 at (36.7353, 26.2649)
and native at (36.5000, 26.9200). Substituting only its observed poses
recovers 2153's direction and subsequent wait. The final tree contact
still ends one update early under that control. The local
`seed2-stock-nightTimber452-2026-12-02` archive includes the raw Windows
trace and 378 paired worker positions.

| Map seed | Clone Campaigns | Galactic Genie `1ebc3b3` | First differing world/CRT pair |
| --- | --- | --- | --- |
| 2 | P3 at 1:05:10.134 | P3 at 1:08:39.832 | 7:28.103 |
| 4 | P3 at 1:02:23.103 | P2 at 1:17:01.397 | 4:25.504 |

Both runs used the original AI work budgets up to the Windows finish.
On seed 2 P3's 5:25.311 captures of 2032 and 2033 and the loss
of 2032 at 7:13.075 match. The loss of 2033 occurs 6.531 seconds later
than in Windows. Both complete replay comparisons are archived under
`dec2-night-integrated-matches/1ebc3b3`.
