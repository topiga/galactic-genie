# Original-system verification

Behavior changes should be traced to the Clone Campaigns DAT, tasks, graphics,
language resources, or `battlegrounds_x1.exe` before implementation. Each
subsystem is completed as a vertical slice: reverse engineer, record a behavior
contract, add deterministic host coverage, play-test a rendered scenario, then
build and test on Vita.

## Verification ledger

| System | Original evidence | Current status |
|---|---|---|
| Production exits | `0x56e390` completes production; `0x558810` searches footprint-relative exit positions | Verified and covered |
| Building placement | Preview at `0x5fc7b0`; execution at `0x618e70`; DAT clearance/terrain/hill fields | Verified and covered |
| Command cursors | `mcursors.shp` (`51000`), 19 frames | Verified and covered |
| Gather points | Commands at `0x502580`/`0x5bcb30`; spawned-unit dispatch at `0x56e390` | Verified and covered |
| Gates | State update at `0x558390`; placement at `0x60c100` | Verified and covered |
| Shields and power | Coverage at `0x54bc40`, damage at `0x444820` and `0x55b240`, charge/drain at `0x54ed30` and `0x54ee70` | Coverage, charging and sprite selection checked for stationary and mobile generators, allied power, aircraft upgrades and sheltered passengers |
| Garrison fire | Volley logic at `0x55be20`/`0x55c0c0` | Verified and covered |
| Walls | Command executor at `0x5ba900`; preview at `0x5fc180` | Verified and covered |
| Formations | Layout/update routines at `0x478e30`, `0x479760`, `0x47c280`, `0x47e780`, `0x480060` | Layout verified; automatic line/column switching remains open |
| Pathfinding | Long-range routines at `0x4982f0`, `0x498820`, `0x4989f0`, `0x499010` | Partially verified and covered |
| Unit information UI | Panel rows at `0x5d98a0`/`0x5db840`; resource rows at `0x5daf72` | Partially verified |
| Workers | DAT class 58 and `UNIT-WORKER[A/B]1..11` task variants | Partially verified and covered |
| Combat target eligibility | Action 7 at `0x5b9995` calls the class filter at `0x41c530` | 58,996 visible-target class decisions match across all eight stock rosters. Walker Research also has separate regression coverage. |
| Base weapon damage | Packed attack and armor rows at `0x4449c0` | 364,548 level-ground same-faction comparisons match at full and half damage, before shields or upgrades. |
| Weapon and armour research | Master attribute methods for packed fields 8 and 9, damage lookup at `0x4449c0` | 9,067 applicable unit and effect combinations preserve the original attack and armour class rows. An Imperial watchpost deals four damage to the Wookiee missile ship before Redesigned Specifications and three after research. |
| Air pursuit | Moving-target snapshots and attack approach | All 16 standard fighters and bombers track their target's center. A bomber can release a shot during a worker's retreat. Moving-target tracking was compared in 576 original pursuit branches. |
| Troop controllers | Class dispatch at `0x55d45e` and constructor at `0x5b6af0` | Checked all 65 shipped class IDs and the scan timers of 378 faction-specific unit records. |
| Initial troop stance | Owner and prototype branches at `0x5b6dba` | 6,768 generic-controller roster decisions agree for human and computer players. Scenario imports, recruitment and RMS starts exercise the native constructor. |
| Weapon timing and facing | Attack action at `0x40214f`, facing gate at `0x40299d` and actor turn at `0x4a11b0` | All eight basic Force users strike at their sprite midpoint. Each faction’s assault mech follows the original turn clock before firing at an object or ground point behind it. |
| Worker response to raids | Worker hit and witness controllers and tactical shelter/release at `0x5b1040` and `0x5b1430` | Human worker and witness reactions have isolated encounter tests. The recorded seed-2 AI ordered individual shelter and release during raids. Native checks cover those orders, eligibility and assigned jobs. |
| Medic and worker target eligibility | Stock task selector at `0x5f7a50`, biological predicate at `0x54b9e0` | Explicit healing agrees on all 4,540 positive-HP faction/shared master records. Of 539 eligible patients, the Gungan transport boards the medic on an ordinary click. The repair roster covers all 4,540 records separately. |
| Idle medic triage | Original visible-index scan at `0x5b4120` | 1,080 two-patient controls verify ownership priority, missing HP less distance, stable ties and skipping patients already assigned a medic. Native tests exercise the player commands and actual HP changes. |
| Medic response to danger | Original idle medic controller at `0x5b43e0` | 552 human and computer decisions and 60 retreat probes cover combat distraction, enemy choice and withdrawal range. One visible hostile suspends computer triage until the next eligible scan. |
| Evacuation and worker cargo | Original building update at `0x55530d`, exit search at `0x558810` and post-exit rally dispatch | Tests cover shelters at 20% HP, saved worker jobs, rally orders and enclosed exits. Workers can deliver cargo even when damage prevents entry. The stock turret and Fortress exceptions are covered. |
| Guard and Follow | Sight at `0x419ee0`, movement at `0x41dfa0` and `0x4210ac`, target picking at `0x619fb0` | Guard uses the protected unit’s sight and moves when their footprints separate by over 3.5 tiles. Follow accepts visible rivals and wildlife. The HUD controls exercise every faction. |
| Passive recovery | Creatable update at `0x55a760` and rank lookup at `0x54b1d0` | All 1,204 stock character records have five paired HP and timer readings. The 141 Wookiee records were repeated after Self Regeneration. All 6,725 readings matched. Jedi Force charge and HP recovery also advance when movement ends. |
| Boarding and nested transports | Task selector at `0x5f7a50`, capacity at `0x55c880` and unload at `0x552010` | Ordinary clicks and dedicated Garrison have 224 command trials across eight civilizations. Both sea and air transports count an Assault Mech and its passengers against capacity. Unloading the mech keeps its passengers aboard. |
| Destruction on the owner's turn | Finished buildings and foundation object updates | A lethal hit leaves a building in the world until its owner's update. Native tests cover evacuation from the last Command Center, construction at zero or fractional HP, attack references, power and fog. |
| Jedi and Sith holocrons | Pickup at `0x56eb20`, return at `0x56db70`, drop at `0x5bce00` and the stock form table at `0x668988` | The 24 standard ranks across eight civilizations can collect, carry, drop and deliver a holocron. Tests cover competing orders, campaign forms, allied temples, full temples, carrier death and the original Drop button. |
| Jedi Temple income | Temple update at `0x55537e` and passenger bookkeeping at `0x556b67` | Stored holocrons provide 60 Nova per minute to Royal Naboo and the Galactic Republic and 45 to the other six stock civilizations. Native scenarios check the resource and income statistic, whole-second boundaries and ejection. |
| Field healing and repair rates | Original actions 105 and 106, including `0x569cea` and `0x5703a3` | Medics share explicit assignments. Workers repair mobile targets at a quarter of the building rate. Tests cover two-worker repairs, depleted resources, droid infantry and underwater prefabs. |
| Scout raids on workers | Class-47 comparison in the worker hit callback | All 56 stock scout profiles provoke a worker counterattack. Increasing primary attack or melee armour triggers flight. Native scenarios also check returning to the interrupted job. |
| Stand Ground and Defensive | Post eligibility at `0x5b6f50` and attack-action range at `0x40274d` and `0x402898` | Basic troopers from all eight factions fire from their posts. Separate controls cover the unassigned defender’s acquisition and pursuit boundaries. |
| Building attack approach | DAT rectangular collision footprints; attack action and path goal state | Covered; exact original slot ordering remains open |
| Attack Ground | Command-panel construction at `0x503aca`; opcode `0x6b`; DAT blast/projectile fields | Verified and covered |
| Firing presentation | DAT attack graphic, frame delay, projectile totals, secondary projectile, and impact data | Partially verified and covered |
| AI scripts | Original Computer Expanded `.per` files and DAT `name2` aliases | First economy slice implemented and covered |
| Civilization technology trees | Each DAT civilization's `techTreeId` effect; type-102 disabled-technology commands | Verified and covered |
| Air/naval transports | DAT `AVAIL-*` technologies and Airbase/Shipyard train locations | Verified and covered |
| Compact island map | Shipyard terrain `1/4`, side terrain `2/35`, and DAT movement restrictions | Covered |

## Compact island match

The Vita development match uses a deterministic 96-by-96 map with the Empire
and Rebel Alliance on separate land masses. A full-height ocean channel prevents
ground units from walking around either map edge, while aircraft retain their
DAT flying movement and cross normally. Each coast has shore terrain beside
shallow water wide enough for the Shipyard's complete clearance footprint; deep
water fills the channel center. Both economies retain guaranteed nearby
resource clusters: each island receives 12 nodes of food, carbon, ore, and
nova (48 deterministic nodes per side), placed on cleared accessible land.

Airbases and Shipyards expose transports through the original data rather than
hardcoded menu entries. At their normal prerequisite levels the Empire receives
Air Transport 1036 and Transport Ship 838, while the Rebel Alliance receives
Air Transport 1046 and Transport Ship 841. Deterministic coverage queues and
completes all four through normal production-exit handling.

## Civilization technology restrictions

Every civilization identifies a technology-tree effect through its DAT
`techTreeId`. Type-102 commands in that effect disable research for the player
before automatic technologies and menus are evaluated. This is why the Empire
does not receive technology 73, Shield Modifications; this is a source-data
restriction, not a UI exception.

Player-attribute technology commands are evaluated by `playerAttribute`.
Shield Modifications sets attribute 38, and the original eligible aircraft
classes use that value for self-shielding. Fighter and bomber coverage verifies
that the effect applies consistently for a civilization that can research it.

A shield absorbs incoming damage before the remaining damage reaches health.
A mobile creatable loses at least one HP per admitted attack packet. For
example, a unit with 50 HP and half a shield point receiving three damage
finishes with 47.5 HP. With ten shield points it finishes with 49 HP and
seven shield points. Buildings only take the overflow. If the mobile
minimum leaves fractional HP below one, the unit retires on its next update.

Shield regeneration uses player attributes 25 for the interval and 10 for
the amount multiplier. The base civilizations recharge at a one-second
interval. Shield drainage uses attribute 26 and first fires after the
accumulated time exceeds one second. Both operations share the actor's
accumulator. The original executable comparisons cover 480 damage packets
and 320 charging and draining cases. A roster comparison checks 1,204
civilization and character records inside and outside the generator field,
with and without shielding attributes. A sheltered worker continues charging
on its own turn. An active Gungan mobile generator uses graphic 10284 in the
higher graphics setting and 5033 in the lower setting.

## AI scripts

The engine loads the original `.per` files from the user's installation rather
than embedding or translating a personality. The parser handles comments,
quoted strings, nested expressions, recursive `load` forms, conditional loads,
constants, and rules. Loading `Computer Expanded.per` currently resolves 40
source files into 311 constants and 1,423 rules.

Runtime condition evaluation is three-valued: true, false, or unsupported.
Unsupported facts remain unknown, including through `not`, so an unimplemented
negative condition cannot accidentally enable a rule. Rules run in bounded
slices instead of scanning the complete personality every frame.

The first economy slice supports goals, strategic numbers, Tech Level and age
time, difficulty, population and housing, resource amounts, unit/building
counts, technology completion/availability, affordability, and Boolean and
numeric comparisons. Its actions set goals and strategic numbers, disable
rules, build, train, and research through the same placement, resource,
population, production, and research systems used by the player. Gather
percentages retask real idle workers to compatible original resource nodes.
Original script symbols resolve against both DAT unit names and the secondary
AI names stored in `name2`.

Engine contract:

- AI construction uses normal placement validation, creates a real foundation,
  charges normal DAT costs, and assigns an available worker.
- Training and research use normal building queues and population/resource
  checks.
- Gather allocations preserve builders, repairers, and garrisoned workers and
  are rebalanced at a bounded cadence.
- The compact opponent starts in the personality's original opening state
  without a prebuilt Troop Center. Five nodes of each resource are guaranteed
  beside its base, so its opening 100%-carbon rule can assign every worker
  without depending on random map generation. Both compact-map players begin
  with 3,000 food, carbon, ore, and nova; scenario resources remain unchanged.
- Unsupported facts block a rule and unsupported actions are reported once;
  neither is silently treated as success.
- Vita loads player 2's `Computer Expanded.per` from
  `ux0:data/swgb/AI`; deployment copies the original `.per` directory only
  when the user explicitly selects `-AiData`.
- Scenario personality references, timers, escrow, strategic build-forward
  placement, military managers, and the remaining facts/actions are still
  open.

## Production exits

The completion activity at `0x56e390` asks `0x558810` for an exit before it
creates a unit. If no position is returned, the activity reports failure and
does not remove the completed queue item. A later update retries it.

`0x558810` derives its search from the producer's rectangular X/Y collision
half-size and the produced unit's X/Y collision half-size. Candidate spacing is
the produced unit's full collision diameter plus `0.1` tile. It searches the
immediate perimeter; a gather point changes the preferred side and position.
Every candidate is checked through the produced unit's placement/collision
method. The search is bounded rather than expanding outward until some distant
position succeeds.

Engine contract:

- Produced units occupy distinct valid positions around the building.
- Existing units, static obstructions, terrain, map edges, and same-update
  production reservations can make a position unavailable.
- A completed item stays at the front of the queue with zero time remaining
  when no immediate position is available.
- Freeing one position allows exactly the waiting item to complete on a later
  update.
- Rally orders are issued only after the unit is successfully created.

## Building placement

The preview routine at `0x5fc7b0` and execution routine at `0x618e70` both
invoke the unit master's coordinate adjustment before its placement validator.
The adjustment applies to every building, not only walls and gates: a footprint
with a fractional half-size is centred on a tile centre, while an integral
half-size is centred on a tile corner.

Placement uses the rectangular `clearanceSize`, which can differ from
`collisionSize`. The diagonal gate variants 665 and 673 are the decisive case:
their collision is `1 x 1`, but their placement clearance is `2 x 2`.
Every tile covered by the clearance rectangle is checked against the unit's
terrain-restriction row. `placementTerrain` lists alternative required
footprint terrains, while `placementSideTerrain` requires at least one
neighbouring terrain of either listed type. Shipyards use water `1/4` under
their entire footprint and shore `2/35` beside it.

DAT `hillMode` supplies the elevation rule. Mode 0 is unrestricted, modes 1
and 2 currently require a level footprint in the native game. Mode 3 compares
the tile elevations along the original left column and last row with their
shared corner. Each tile along those edges may differ by one level. Ordinary foundations paint
their DAT `foundationTerrainId`; terrain 27 changes to snow foundation 36 over
snow. Farms retain their separate staged terrain, and shore buildings do not
replace their water.

The original preview draws the complete standing silhouette and applies a
valid/invalid color to it. Invalid placement sets the red tint state; valid
placement uses a player-color-derived tint. It does not substitute a
construction sprite or communicate validity solely through a synthetic
outline and cross.

Engine contract:

- Placement preview and execution share identical snapping and validation.
- Map edges and obstructions use rectangular clearance, including gates whose
  clearance is larger than their collision box.
- Every footprint tile must be buildable and satisfy explicit placement
  terrain; side-terrain and elevation rules are checked across the complete
  footprint.
- Mobile units and static obstructions make any overlapping placement invalid.
- Walls show each dragged segment with its own valid or invalid silhouette.
- Farms have no usable standing SLP because their completed presentation is
  terrain. Their preview therefore draws the complete DAT `1.5 x 1.5`
  clearance diamond in the same valid/invalid color instead of disappearing.
- A committed ordinary building paints its foundation terrain immediately.

## Command cursors

`mcursors.shp` resource 51000 contains distinct semantic frames. Named
captures from the original establish frame 0 as the normal pointer used for
ordinary movement; frame 3 as contextual worker build/repair/resource work;
frame 4 as Attack Ground; frame 7 as explicit Build/Repair; frame 8 as Attack;
frame 9 as Guard; frame 11 as Follow; frame 13 as Garrison; and frame 18 as
Patrol and gather-point placement. Frame 2 is a one-pixel invisible frame and
must not be used as an order marker. Every frame is positioned from its SLP
hotspot rather than being manually centered.

The repair and destroy command-panel icons remain frames 28 and 59 of command
sheet 50721, as constructed by the executable with help strings 4927 and
4941. Worker build portraits use the civilization's building sheet
(`53241`-`53248`) and the DAT `iconId` directly; the frame index is not
one-based.
Attack stances are offered only to eligible combat units; workers and
buildings do not show the stance button or stance status.

The executable builds the ordinary mobile-unit commands together at
`0x503aca`: Stop uses command-sheet frame 3, panel action 5, and help string
4905; Patrol uses frame 6, action `0x26`, and help 4938; Guard uses frame 7,
action `0x24`, and help 4936; Follow uses frame 8, action `0x25`, and help
4937. Attack Ground remains frame 60/action `0x17`. The Vita presentation
keeps those original icons and localized strings in one command grid so the
five commands remain accessible without shrinking their touch targets.

Patrol alternates between the unit's order-time position and the selected
point, temporarily engaging enemies permitted by its stance before resuming.
Guard follows a friendly object, acquires threats around that object, and
returns to it after combat. Packet 20 snapshots half the follower's effective
line of sight. Task 612 compares both object footprints at `0x41dfa0` and
requests movement when their separation exceeds that distance. A waiting
follower updates its destination once the leader moves more than one tile on
either axis. A visible leader can enter shelter without breaking the order.
When the leader disappears into fog the follower releases the movement
reference. Guard resumes a 2.5-tile approach beyond a 3.5-tile separation. Stop clears movement,
combat, work, garrison approach, patrol, guard, follow, and pending fire.
Explicit replacement orders clear patrol/guard/follow; automatic stance
attacks do not.

Idle units have no sample or ambient wander order. They move only for a
player, AI, scenario, work, combat, formation, or short friendly
collision-resolution order. Generated sandbox units are placed in distinct
starting slots instead of depending on later wandering to separate them.
While a formation is marching, every member that is following its moving slot
retains the Walk state even when it consumes that frame's short slot path; the
standing graphic is not substituted between frames.

## Combat targeting and building approach

Attack-task validation at `0x5b9930` delegates action 7 to the class filter at
`0x41c530`. The original does not decide air eligibility from `flyMode` or
damage classes alone. Target classes 43, 48, 59, 62, 63, and 64 are aircraft.
Dedicated anti-air source classes 9, 16, 33, 40, and 55 can attack only those
classes. Source classes 48, 57, 62, 63, and 64 can attack either layer; most
other armed source classes have a ground-only entry. Classes absent from the
original table cannot use an ordinary attack task, even when their DAT record
contains an attack animation. Source class 4, target unit 696, and target
classes 21 and 28 are explicitly rejected.

The December 3 comparison covers 1,204 stock faction and shared type-50/70
records. A shared record counts once for each civilization that uses it.
Each record was tested against one visible representative of every target
class present, plus target 696. Base damage was tested between every pair
of records in each civilization using the stock terrain-0 defense value.
The local `unit-roster-2026-12-03` reference folder contains the inputs,
native probes and executable comparisons. Target selection, diplomacy,
stealth, hit probability and weapon release are separate behaviors.

Units 500 and 603 are executable exceptions when player attribute 31 is
positive. DAT technology 164, Walker Research, applies effect 129 command
`type 1, resource 31, +1`, establishing the unlock rather than requiring a
synthetic unit flag. Heavy Assault Mech 603 then uses air projectile 992
(`PROJ-MH3TE-AIR`) instead of its ground projectile 198. Other projectile
changes continue to use researched unit attribute 16. Researched range,
line-of-sight, minimum range, and reload use attributes 12, 1, 20, and 10.

Manual orders, automatic acquisition, retaliation, rally-point dispatch, and
active-order validation all use the same eligibility predicate. An ineligible
member of a mixed selection receives no attack order or attack acknowledgement;
eligible members still do. Attack animation and projectile graphics and sounds
remain DAT-driven, including the alternate Heavy Assault Mech projectile.

Passive `ANIMAL-*` classes 1, 2, 4, and 60 are excluded from proactive
military and building acquisition. An explicit military attack remains valid
and temporarily prevents proximity capture from replacing that order.
Hostile Gaia predators are class 5: they acquire player units, and attacked
player units retaliate against them.

Attackers assigned to a building retain distinct explicit approach points on
its rectangular collision perimeter. A point is reserved against friendly
units already attacking that building, checked for terrain and obstruction,
and replaced when progress stalls. Pathfinding must not collapse the point
back to the building's generic footprint goal, because that makes every unit
converge on the same nearest edge or corner.

Engine contract:

- Ground-only units cannot manually or automatically attack aircraft.
- Dedicated anti-air units cannot attack ground targets.
- Walker Research enables Assault Mechs to target aircraft; Heavy Assault
  Mechs use projectile 992 for air and their ordinary projectile for ground.
- Research-adjusted range, sight, minimum range, reload, and projectile values
  are used by simulation as well as the information panel.
- Crowds attacking large or rectangular buildings occupy distinct passable
  perimeter points and retry blocked points without stacking.
- Passive livestock and harvest animals are manual targets only; hostile
  class-5 Gaia predators participate in automatic attack and retaliation.

## Attack Ground and firing presentation

The executable constructs Attack Ground at `0x503aca` as panel action `0x17`
with command-sheet frame 60, name string 4123, help string 4923, and network
command `0x6b`. Its packet contains the selected object IDs and a world-space
X/Y point. Original named cursor capture identifies `mcursors.shp` frame 4
rather than the ordinary
attack cursor.

Eligibility is data-driven: a mobile combat unit must have a valid projectile
and a non-zero DAT `blastWidth`. This includes bombers, Grenade Troopers,
Assault Mechs, artillery, Air Cruisers, their hero/scenario variants, Ewok
Glider 1273, Ewok Catapult 1275, and cheat units Blockade Runner 1580, Star
Destroyer 1586, and Death Star 1587. Killer Ewok 1204, Bongo Marauder 1314,
Decimator 545, ordinary direct-fire units, and buildings do not qualify.

An Attack Ground order retains the point instead of synthesizing an object
target. The unit enters maximum range, backs out to its researched minimum
range when necessary, faces the point, and repeats its attack until another
order replaces it. Targetless projectiles retain their DAT flight, impact
graphic, impact sound, blast width, and blast level. Selection changes,
explicit cancellation, and replacement commands leave targeting mode
cleanly.

Projectile release waits for `frameDelay * attackGraphic.frameDuration`.
The original mobile and building volley handlers reserve the primary shot,
release the scattered shots, then fire the primary. Heavy Artillery fires
master 369 followed by master 656 on both point and object orders. Ground
fire takes the tile elevation at the requested point. Reaching maximum
travel distance ends the shot without an impact explosion.

Object-targeted primary shots use action 8. At admission, `0x4073a0`
rolls an integer percentage against the shooter's accuracy. A miss takes two
further random draws for a spread proportional to horizontal distance. At
`0x407510` and `0x407840`, 66 of the 69 distinct Clone Campaigns projectile
masters retain their launch direction, two steer toward a live target and
one crosses to its target in a single update. An asset-backed turret test
moves a worker sideways after launch and checks all three behaviors.

The damage calculation uses actor height and directional cliff faces
(`0x55bbc0` and `0x55da10`). A Light Turret deals 6 damage to a worker on
level ground, 7.5 from above and 4.5 from below in the original comparison.
Scenario import preserves each cliff's original facing, including values
above seven. The tests cover fractional health, facing, and the last
matching armor class at `0x4449c0`. The targeted projectile controller also
checks bodies in the original spatial order. A missed bolt can strike an
eligible bystander at half attack strength. Tracking bolts resample their
aim when the target moves. Each bolt advances in its owner's object list
and keeps its slot until the dying sprite and cleanup updates finish.

A ranged volley gives its victim temporary sight around the shooter.
The original creates an invisible master 112 with an ordinary world ID
and a seven-second lifetime. Class 36 doubles that lifetime. Conversion
also creates one on entering each Jedi pulse. On a flat, unobstructed map
the marker reveals 97 tiles. In the 75 ms comparison the marker withdrew
sight on update 96 and released its slot on update 98.

The secondary-shot factory passes its own master to the projectile action.
Its accuracy and damage classes apply at impact. Each admitted blast victim
takes a separate accuracy roll in map-cell order. Units entering a cell
append to its list. When one leaves, the last entry takes its place.

Engine contract:

- Every unit with original blast-projectile eligibility shows command icon 60
  and accepts a ground point with cursor frame 4.
- Ground-point orders do not require or retain a live object target.
- Range, minimum range, reload, projectile substitution, attack graphics,
  launch sounds, impact graphics, impact sounds, and blast behavior remain
  DAT-driven.
- Projectile release occurs at the DAT frame delay for ordinary attacks and
  Attack Ground, and multi-projectile mobile units launch their DAT count.

## Garrison rally targets and interface feedback

Action-3 tasks in the produced unit's own header determine compatible
garrison containers, including ships (class 17), buildings (18), Assault
Mechs (53), and air transports (59). Building `garrisonType` masks retain the
Genie categories: workers 1, infantry (including Grenade Troopers) 2, mounted
troopers 4, Force users 8, and livestock 16. Dedicated garrison targeting and
production rally points both use the same compatibility and capacity
reservation path. A rally target may therefore be a different compatible
building or a mobile transport; incoming units reserve capacity before they
arrive. The original boarding cursor is `mcursors.shp` frame 13.

Animal Nursery unit 319 accepts class-1 livestock through category 16. Each
occupant adds the building's DAT `workRate` to food per second. The selection
panel shows the occupants in the same clickable portrait strip as every other
garrison, allows one animal to be ejected by pressing its portrait, and shows
the current aggregate food-per-second rate. Ejecting an animal immediately
reduces that rate.

The original interface sound table maps `button1.wav`, `button2.wav`, and
`cantdo.wav` to resources 50300, 50301, and 50303. Successful menu choices use
50300, cancel/back uses 50301, and rejected actions such as full queues,
resource shortages, and invalid/full garrison targets use 50303. Resource
shortages use strings 3001-3004 and production queue full uses string 3088.
Proximity capture of livestock by the local player plays `capsheep.wav`
resource 50355 once for that ownership transition.

## Population, attack alerts, and instruction colors

DAT resource-storage type 4 accounts for housing. Units consume space and
completed housing buildings supply it. At the start of training, the producer
checks the scenario limit first and then free housing, including slots already
reserved by other producers. A human player's blocked unit stays paid and
waits with its full training time. A blocked computer producer refunds its
queued units. An admitted unit can finish even if housing is lost during
training. Player rows 80 and 81 track queued and reserved population.

Scenario condition 23 reads the local resource panel after validating the
authored player. Housing and hard-cap warnings use strings 3075 and 3076,
respectively. The first local producer blocked for either reason plays
`needhous.wav` (50354). Each warning clears when its last producer unblocks.

The executable interface table at `0x544ba0` binds `atakwarn.wav` to resource
50315. Hostile damage to a local object emits that warning and a visible
under-attack notice, with a cooldown so repeated damage ticks do not restart
the alert.

The same interface table binds `archupg.wav` to resource 50325. Completing
queued Tech Level technologies 1, 2, or 3 for the local player plays that cue.
Those effects directly replace base Command Center 109 at each level
(`109 -> 71`, `109 -> 141`, and `109 -> 142`), so replacement caching aliases
the previously displayed level to the newest result instead of preserving the
first replacement.

Display Instruction effects retain their source player when supplied.
Campaign dialogue often leaves that field unset, so the speaker prefix before
the colon is matched against scenario player names and active DAT unit display
names. Title variants such as `Lord Vader` and `Darth Vader` match by surname
when unambiguous. The complete instruction is rendered with that player's
in-game color; unmatched narration retains the neutral instruction color.

## Workers

Workers are class 58 units for every player. Worker simulation is not tied to
the local player; local ownership controls command input and UI availability,
not gathering, construction, repair, or job variants.

The base worker changes to task-specific hidden variants from the DAT:

- Variant 2 builds through action 101.
- Variant 3 farms unit 50 through action 5.
- Variants 4/5/6/8/9/11 gather the resource classes listed by their action-5
  or action-110 tasks.
- Variant 7 hunts the live-animal classes listed by action 110.
- Variant 10 repairs through action 106.

Farm collision is `1.5 x 1.5` tiles and has no obstruction. The farmer variant
has zero work range against the farm unit, allowing its activity to occupy and
move between positions on the field instead of remaining parked outside the
farm footprint.

All base and task-specific worker masters expose a five-tile DAT search radius.
Continued-work searches use that value rather than a separate hard-coded
radius. Resource continuation retains the current worker variant: carbon
collectors may continue to any class supported by the carbon variant, hunters
to the live-animal classes supported by the hunter variant, and so on. Merely
sharing a resource type is insufficient (a food gatherer does not
automatically switch from forage to hunting or farming).

Engine contract:

- Every player's class-58 units execute worker jobs.
- An explicit construction assignment clears gathering, resource-work,
  drop-off, combat, garrison, and farm-movement state immediately while
  preserving carried resources.
- Construction, gathering, carrying, and repair graphics come from the
  corresponding DAT worker variant and task.
- A carbon worker plays the task's initial working interval against the
  standing tree before the tree becomes its non-obstructing felled carbon
  pile; carbon collection begins from that pile. The carbon task stores a
  one-second work value, working/carrying graphics 10441/10432, and its
  gathering/deposit sounds in the DAT.
- Class-52 infantry with Trade Federation or Confederacy unit-master
  civilization tags are mechanical droids and can be repaired. The master tag
  is retained after conversion, unlike the owning player's civilization.
- Farmers enter the walkable farm footprint and periodically change working
  position while continuing to gather.
- A partially loaded worker continues onto the nearest compatible resource in
  its five-tile search radius without depositing first. It deposits when full
  or when no compatible resource remains.
- A completed farm is worked immediately by its builder. A prepaid reseed
  returns an exhausted farm to construction, then the same worker rebuilds and
  resumes farming it.
- After another building completes, its builder may chain to the nearest
  friendly foundation inside the five-tile search radius. If none exists, a
  completed drop site may send the builder to the nearest compatible resource
  inside the same radius.
- Clone Campaigns assault mechs (class 53) and air transports (class 59) are
  also repairable.


Original RMS object quantities default to one before attributes are parsed
(`4e3850`, local `rms-object-parser-oracle-2026-11-13.json`). The bounded
Command Center, worker and leading decoration rows accept an omitted
`number_of_objects`; unsupported explicit quantities still fail. CLI regression
checks the complete foundation/decor-cleanup/worker fixture against explicit
counts, including final RNG and rendered output. Packaged shared resource54103
uses this default. Its worker distances6..6 and default group radius3 now use
original comparisons for three and eight owners, two seeds each. The existing
1..3 diagnostic profile remains supported. Candidate generation uses the outer
distance; integer tiles within both coordinate distances of any player start
are excluded before the placement gate. The four stock fixtures reproduce
worker coordinates, variants, animation, terrain and final RNG, then verify
native import and per-owner costs. Six additional original cases cover two-owner
forest with and without decoration cleanup, plus eight-owner 8×8 starts: the
latter correctly place no workers because every candidate is inside another
start's exclusion area. Other distance/radius combinations still
fail; this worker proof does not establish complete packaged-map startup. Local evidence: `rms-worker-packaged54103-stage-oracle-2026-11-14.json`
and the independent `rms-worker-packaged54103-model-2026-11-14.py`.


The bounded RMS startup also accepts the civilization-matched scout550 row
at distances7..9 after packaged workers6..6, for one or two owners. Original
execution covers24 single-owner and24 two-owner grass cases across all eight
civilizations, plus6 two-owner dry-forest cases. Scout type70 construction
uses8 CRT draws; civilization4 uses7 because its sequence6 sprite is static.
The extra military timer draw at41e425 is retained. Population/resource11 and
military count40 are imported separately from worker count37. Animated scout
frames use their actual0.2-second duration and initial hold; pause freezes that
hold and movement clears it. Shared-stage goldens check complete RNG, scenery,
terrain, positions, variants and initial sprites. This does not establish full
packaged maps, arbitrary scout modifiers or later original AI timer behavior.

Near-Nova66 now composes after the verified CC/worker/scout rows for two
civilization1 owners on32×32 grass or dry forest. The supported row creates
one tight group of7 per player, radius3, distances12..16, group spacing7 and
zone distance7. The existing grouped-placement queue is shared across owners;
original temporary queue unlinking and persistent eligibility squares are both
retained. These profiles require uniformly passable restriction8 terrain, so
zone sampling cannot cross a different component. Other row parameters, map
sizes, owner/civilization combinations and preceding573 cleanup reject.

Four original full-stage cases execute real Gaia66 masters, graphics, factory,
registration, collision gates and cache lifecycle after retained starting units;
forest cases additionally execute automatic411 scenery. Golden checks compare
all14 deposits, facets/headings, terrain, final CRT state, native creation IDs
and player resource/population accounting. Twenty additional original overlap
queries confirm Nova rejects workers and scouts without consuming RNG. Native
resources are imported after owned starting units to preserve this order.
Local evidence: `rms-nova-composed-{two-owner,forest}-fullstage-oracle-2026-11-14.json`
and `rms-nova-composed-occupied-oracle-2026-11-14.json`. The four-row fixture
omits packaged54103's intervening holocron/food rows; it is not complete
packaged-map startup or a claim of arbitrary later resource-row equivalence.

A separate, unconnected holocron285 placement helper now matches the original
shared54103 row on64×64 bare grass with two starts after retained owned units:
requested count5, player exclusion25 and temporary group spacing20. Two full
original cases create5 and3 holocrons respectively; exhaustion remains partial
success. All8 positions, static facing and six CRT draws per type70 creation
match; original Gaia class28 list registration executes in the reference probe.
The helper rejects other dimensions, owner counts, terrain and changed prototype
metadata. It is not wired into RMS parsing/import or holocron pickup/gameplay.
Local evidence: `rms-holocron64-composed-fullstage-oracle-2026-11-14.json`.
