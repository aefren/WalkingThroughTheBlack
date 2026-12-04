# Walking Through the Black

**An accessibility mod for blind players of *Kenshi*.**

**Version 0.2.0**

*Kenshi* is an open-ended squad-based RPG set in a vast sandbox: you start as
nobody, and everything from limbs to reputations can be lost. Its interface is
drawn with MyGUI inside the game's own renderer, and a screen reader cannot see
any of it.

This mod runs **inside the game process** and speaks through your screen reader
(NVDA, or a SAPI voice if none is running). There is no companion app and
nothing extra to launch: you start Kenshi from Steam exactly as always.

It is the fourth mod in an accessibility series, after *Fear & Hunger 1*,
*Graveyard Keeper* and *The Unseen Banner* (Battle Brothers), from which it
inherits its speech and localization patterns.

---

## What it does today, honestly

Character import: Up/Down move between controls; on Files, Left/Right select
an entry and announce its name and position. Enter accepts the selected entry
through Kenshi (including folders). Parent folder goes up one directory;
Import accepts the selection, and Backspace or Cancel returns to the editor.
The file list remains accessible with no selection or no entries. This correction
is player-confirmed with NVDA; Nikki import was checked against the body file and screenshot. [Details](docs/importar-personaje.md).

**It makes the complete new-game flow keyboard-navigable and spoken, gives you
spoken access to the essential status HUD, and lists nearby world objects.**

It reads the text Kenshi has already rendered, so game captions stay in the
language you selected in Kenshi. It follows the main menu, the choice of
beginning, advanced new-game options, character creation, character import and
export dialogs, and confirmation messages. Icon-only arrows are named and say
the value they change; checkboxes, lists, tabs and sliders report their state.

The world is **only partly accessible**. You can inspect your selected character,
health, hunger, time and money, control pause and game speed, hear what is around
you, walk to objects or arbitrary ground, and choose a deliberately small set of
contextual orders. This is still an early gameplay layer, not yet a playable
campaign.

### Construction (Torch Post confirmed in game)

**B** opens native construction and spoken navigation together. **Page Down/Page Up**
cycle its visual panels; **Up/Down** apply categories and building selections.
**Left/Right** change variants; **D** reads native details and materials.
Opening construction and **F1/numpad 5** read the configured mod controls.
**Enter** on a selected building enters placement. Arrows move the preview;
comma/period rotate, minus/equals change height, brackets tilt, and Alt+Page Up/Down
change floor. **Enter** requests one provisional plan. **Page Up/Down** returns to the menu;
**Shift+D** lists useful buildings near the preview, with distance and clock position.
**Backspace** undoes, and the native **Confirm** action submits construction.
**B/Escape** cancels pending plans and closes. Space is not menu activation here.

Normal previews have a keyboard placement path; chained walls are not supported
yet. The player confirmed building a Torch Post; other building types and the full
control set still need in-game verification. Controls and limitations:
[Construction](docs/construccion-accesibilidad.md).

### Management window (M)

**M** opens Kenshi's original management window together with an accessible tab
selector. Left/right or Page Up/Down selects the visible tab; Enter opens its
accessible content. Faction offers relations, your faction name, and active
contracts/upcoming events. AI offers the nine native checkboxes and Follow
Formation: up/down browses, Enter changes, D reads the native description.
Backspace returns to tabs; M closes. In the faction name editor, Enter confirms,
Escape cancels, and Backspace deletes text. Research and Squads are available
inside this window as well as through their existing shortcuts. Their top-level
Backspace returns to tabs when entered from M. Map geography, Crafting and
Dialogue content are not adapted yet. The player confirms the menu works; the
reviewed log shows no errors or speech failures. Scope and remaining checks:
[Management, Faction and AI](docs/map-faccion-ia.md).

### Prospecting

**P** requests prospecting through Kenshi's original HUD button. The native
results window stays visible and receives the spoken cursor when it appears.
Up/down read rows; Page Up/Page Down switch between Overview and Resources.
Each resource includes its value and selection state. Enter presses its native
button and refreshes the selection; Backspace closes through the game's own
close event. Opening, row grouping, resource selection, closing and reopening
are player-confirmed with NVDA and the reviewed log shows no related errors or
speech failures. The resource map is not yet described spatially. The shortcut
is configurable as `key_prospect`.

### Research

**T** opens the native Research window and its spoken menu together. Left/right
or Page Up/Down switch Types, Blueprints and Queue; up/down select entries.
Enter on a category opens its blueprints; Enter on a blueprint requests native
research. **D** reads the description and requirements. In Queue, **Delete**
removes an entry and **Ctrl+Up/Down** requests a change of order through Kenshi's
own validation. Names, times and progress come from the game.
**T or Backspace** closes both interfaces and restores the previous pause state.
Shift+T keeps the time/weather report. The new construction path for reaching
a research bench still needs in-game verification.
Opening, category navigation, descriptions and closing are player-confirmed with NVDA. Successful queue operations still need in-game verification. Evidence and remaining checks: [Research](docs/research-accesibilidad.md).

### Squads

In the world, **Tab** announces the active squad and its member count after
Kenshi switches squads. **Grave** (`` ` ``) announces the selection of all characters
in the current squad, reporting the actual count if selection is partial.
These announcements follow the native command bindings and stay silent in menus.

**Shift+S** opens the native Squads tab and its spoken menu together.
Up/down browse; left/right or Page Up/Down switch Squads, Members and Actions.
Enter on a squad opens its members. Enter on a member opens the other squads;
choose one with up/down and press Enter to move there through Kenshi's native
drag-and-drop callbacks. With only one squad, the mod explains that another is
needed. After a successful move, Members refreshes and focuses the moved
character in the destination squad. Backspace cancels the destination submenu. Actions remain accessible
by changing section and include creating,
renaming, deleting empty squads, reordering, moving/exchanging members and the
native dismissal confirmation. Rename uses the native text field: Enter applies,
Escape cancels. **Shift+S or Backspace** closes; during destination selection,
Backspace first cancels the move. S alone still reports character status.

The player has confirmed transfers, immediate Members refresh, squad-change
announcements and select-all announcements with NVDA. Transfers require both native squad panels to remain
available together; if the game recycles one, move the squads next to each other
and retry. Controls, evidence and limitations: [Squads](docs/squad-accesibilidad.md).

Automatic task and state announcements follow only the **primary selected
character**, including when several portraits are selected. Other squadmates'
changes remain available in **Alt+D**, without spoken summaries. Switching
characters does not replay their earlier tasks. The player has confirmed normal operation; [details](docs/navegacion-avisos.md).

In the world, **{ and }** move directly through the Allies sonar category,
including player characters in every squad and without a distance limit. The
same spatial pulse, spoken position and target actions as Page Up/Page Down are
available. The shortcuts are configurable as `key_sonar_ally_previous` and
`key_sonar_ally_next`. Plain **[ and ]** continue to browse favourites.

### Allied-character radar

Sonar, all five radars and favourites now listen from the **camera centre**.
Press **1–0** once to select a character, twice to focus and follow through
Kenshi's native controls. Arrow keys release following and move the camera and
listening position. Target actions still use the selected character. This behavior
is player-confirmed in game with NVDA; see [camera sonar](docs/sonar-camara.md).

**Alt+A** scans living, conscious player-owned characters and animals within
150 metres of the camera centre, across every squad. It speaks totals by
native name and plays **ally1.wav** from the nearest valid member of each
25-metre-radius group. The selected character is excluded only while the camera
follows that character; otherwise it is eligible like any other ally. A manual scan
plays one round even while automatic scanning is off.

**Alt+Shift+A** toggles automatic scans, initially off and remembered in
`ally-watch.cfg`. Scans repeat every two real seconds and group sounds begin at
least 500 ms apart. This radar has an independent audio channel, so enemies,
neutrals, casualties, fighting characters and favourites do not stop it.
Menus, loading and loss of foreground suspend it; manual pause does not.
Keys, range, grouping and timing are configurable. The player confirmed the
radar in Kenshi with NVDA; individual scenarios and the session log have not yet
been reviewed separately.

### Enemy alerts

Enemy alerts are available in the world with **Alt+Shift+W** to toggle automatic
watching and **Alt+W** to scan immediately and hear totals per native enemy name.
The toggle starts off and is remembered in `hostile-watch.cfg` inside the mod.
Every two real seconds, by default, enemies within 150 metres of the camera
centre are grouped by greedy coverage with **40-metre-radius circles**.
Each group plays one sound from its nearest live enemy: Alert 3 at 50 metres
or less, Alert 2 farther away, with the same camera-relative panning, pitch and
volume as favourites. Each enemy belongs to one group; lone enemies also sound.
Rounds use staggered turns and repeat while enemies remain detected. Manual
pause keeps the audio; menus and loss of foreground suspend it. Other squad
health, combat and task announcements remain available. Range, circle radius,
interval, threshold and keys are configurable. Player-confirmed in Kenshi
with NVDA; evidence and limitations: [enemy watcher](docs/vigia-enemigos.md).

### Neutral radar

**Alt+U** scans nearby neutral units, reads counts by name and plays a sound
per group, even with automatic scanning off. **Alt+Shift+U** toggles automatic
scanning, initially off and remembered in `neutral-watch.cfg` inside the mod.
Neutrals are characters and animals which are neither yours nor enemies,
including traders, townsfolk and friendly factions. Like the enemy watcher,
dead and unconscious units are excluded. Becoming hostile or joining your
roster removes a unit from the neutral radar during playback.

Defaults match the enemy watcher: 150 metres around the camera centre,
40-metre group radius, scans every 2 real seconds and sound starts at least
500 ms apart. Groups use **unit1.wav**, from their nearest valid member, with
the same panning, pitch and volume controls as favourites. Audio is independent
of enemies, combat and favourites. Menus and loading suspend the radar;
manual pause keeps it running. Keys, range, grouping and timing are configurable.
Partial scans are announced. Player-confirmed in Kenshi with NVDA;
details: [neutral radar](docs/radar-neutrales.md).

### Casualty and fighting radars

**Alt+C** scans nearby characters of any faction and speaks casualty totals by
name and state: dead, unconscious or dying. **Alt+F** performs a separate manual
scan which reports only conscious characters currently fighting. **Alt+Shift+C**
toggles automatic casualty scanning, initially off and remembered in
`combat-watch.cfg`; **Alt+Shift+F** independently toggles automatic fighting
scans and is remembered in the same file. The selected character is excluded
only when the camera follows that character. Overlapping casualty
states count once, with death, dying and unconsciousness in that order.
Casualties already present when loading a save are included when detected by
Kenshi.

Defaults: 150 metres from the camera centre, 40-metre-radius groups, scans every two real seconds and
sound starts at least 500 ms apart within each radar. Both radars can start a
sound simultaneously. Casualty groups use **dead1.wav** and fighting
groups use **combat1.wav**, positioned at their nearest qualifying member, with
the same camera-relative panning, pitch and volume as favourites. Manual scans
play one round even with automatic scanning off. Menus, loading and loss of
foreground suspend them; manual pause keeps the radars available. They have
separate audio voices and independent toggles from each other and from Alt+W.
An earlier in-game NVDA log confirms manual and automatic scans of unconscious
and dying units, spatial audio and coexistence with favourites. The separate
radars still need in-game verification, including active combat and dead units.
The player confirmed that Alt+M opens the marker menu on 21 September.
[Details](docs/radar-combates.md).

### Menu controls

- Down arrow or Tab: next item. Up arrow or Shift+Tab: previous item.
- Home and End: first and last item.
- Page Down and Page Up: next and previous panel. The arrows stay inside the
  panel you are in; these move between them.
- Left and Right arrows: change a list, slider or similar value.
- Enter, numpad Enter or Space: press the current control.
- Backspace: close an auxiliary window and go back.
- Numpad 5 or F1: repeat the screen, the panel and the current item.

Big screens are read one panel at a time. Character creation is the character on
the left and thirty appearance sliders on the right; read as one list those two
columns arrive shuffled together, so the arrows walk one panel and Page Up and
Page Down change which. Small screens are a single list and the arrows walk all
of it.

The character editor shown after recruiting someone uses these same controls.
Move between panels with Page Up/Page Down, find Confirm, and press Enter to
finish editing and return to the game.

Going back is Backspace rather than Escape, which looks like the obvious choice
and is not: Kenshi handles Escape itself, so binding it here would take you two
steps back instead of one. Escape still does whatever Kenshi does with it.

Activate an edit box to type in it. Enter finishes editing; Tab finishes it and
continues to the next item. Every binding can be changed or given several keys
in the settings file.

### Pause menu and Options

Escape opens Kenshi's pause menu. Up/Down or Tab/Shift+Tab read its six
buttons. Enter opens **Save Game**, **Load Game**, **Options**, or activates
**Resume**; Backspace resumes. New Game and Exit are readable, but announce that their
sections are not accessible yet when activated from this menu.

Options is also available from the title screen. All five native tabs are
covered: General, Gameplay, Graphics, Audio and Controls.

- Up/Down: browse the current tab, including Close and reset buttons.
- Page Up/Page Down: previous/next tab. Left/Right also change tabs when
  the tab selector is focused; elsewhere they adjust the current value.
- Enter/Space: toggle a checkbox or activate a button. Enter on the tab
  selector enters its settings.
- Numeric settings expose both a slider and an edit field. Enter on the
  field selects its value for replacement. Enter or Tab validates the complete
  number; Escape, an empty entry or losing foreground restores the previous value.
- D: native description. F1/numpad 5: repeat. Home/End: first/last item.
- Backspace or Close: use Kenshi's normal close-and-save action.

Each control action has two separate key-binding slots. Activate a slot,
release the activation key, then press the new key or combination. During
capture **Escape cancels**; other keys belong to Kenshi's binding editor.
The result also names any other binding displaced by Kenshi. Losing foreground
cancels pending capture. Labels, values, restart notices and descriptions use
Kenshi's own text. These controls change **Kenshi's settings**; the mod's own
keyboard configuration remains in its CFG file.

### Save and load games (awaiting in-game screen-reader verification)

Open Save Game or Load Game from Escape; Load Game also works from the title.

- Up/Down: select a saved game and hear its name and date. Home/End jump to
  the first/last entry. Enter selects the game and moves to the controls.
- Page Up/Page Down: move between saved games, controls and available details.
- In Save Game, Enter on **Save name** selects the whole name for editing.
  Type the name, press Enter to finish, then move to **Save** and press Enter.
  Escape while editing or losing foreground restores the previous name.
- In Load Game, the controls include **Reset squad positions**, **Load** and
  **Cancel**, with their native states. Enter activates the focused control.
- D reads details of the selected game. F1/numpad 5 repeats the current item.
- Backspace closes the menu. In the name field, it deletes text normally.

Overwrite and other native messages read their text and buttons. Use Up/Down
to choose a response and Enter to activate it; Backspace takes the native
cancel response. Release Enter between actions. Finishing a name does not
save until you activate **Save**. The mod does not expose save deletion here.

### Conversations (awaiting in-game screen-reader verification)

When a conversation opens, the mod reads the speaker, their message and the first
response. Up and Down move between responses; Enter chooses the current response.
Home and End jump to the first and last response. F1 or numpad 5 repeats the message
and the current response. Holding Enter does not choose successive responses.
The same keys do not operate the world while the conversation owns the cursor.
Choose the game's goodbye response to leave.

### Trading

Choose the merchant's trade response to open the spoken trading list. It starts
on buying. Left/Right or Page Up/Page Down switch
between buying and selling; Up/Down browse, Home returns to the guide, and End
goes to the last item. Each row reads the game's price information. D opens the
item's tooltip as a list, with its description first and every native field
available separately.
Enter trades **one unit**, using Kenshi's own payment and inventory checks, then
reads the result. Shift+T reads both balances on demand. Backspace
closes the native merchant window and restores the previous pause state.

Selling includes equipment and the equipped backpack's contents when its native
trade window is available. Contents of other carried containers can first be
moved to the main inventory with I outside trading. Bulk transactions are not
implemented. Stable opening, purchases and the revised spoken information have
been verified with NVDA. Selling, rejection messages, backpack trading and closing
still need specific verification.

### Looting (opening and pickup verified with NVDA)

Provisional pickup limit: **15 metres**, including height, for downed characters
and resources (`loot_pickup_metres`). You can inspect their inventories remotely.
Trying to take an item too far away announces the limit and keeps the list open.
Close with Backspace and move closer before trying again. Native restrictions
still apply. The player confirmed the combined build works on September 9.

Choose Loot from a downed character's contextual orders to open a spoken list
of their items, including equipment and the equipped backpack's contents.
Up/Down browse, Left/Right or Page Up/Page Down switch their items and yours,
Home returns to the guide, and End goes to the last item. D describes an item;
Enter attempts to take one unit using the game's theft and space checks.
Your own side is read-only. F1 or numpad 5 repeats; Backspace closes and restores
the previous pause state. If too far away, use Go to and choose Loot again.

A successful pickup is announced only after checking both inventories, with its
actual destination section. Rejections and uncertain results are spoken and saved
in the message log (Alt+D after closing). Split and merged stacks are supported.
Opening Loot itself does not take any items. Opening, equipment pickup and subsequent
inventory inspection were verified by the player on September 8. Stacks, backpacks,
rejections, Alt+D and pause restoration still need specific in-game verification.

### Resource inventories (opening and pickup verified with NVDA)

Select an ore resource in either sonar, the world explorer, or your favourites.
Press Ctrl+Enter to open the game's visible context menu and choose its inventory
option when offered. The wording and position now come from Kenshi. The native
command runs first, then the accessible inventory reader opens. Up/Down browse the product and its actual quantity;
Enter collects **one unit**. Left/Right switch the resource and your own inventory,
D describes, and F1 or numpad 5 repeats. Home returns to the guide; End goes to the
last item. An empty resource is announced explicitly.

Backspace closes and restores the previous pause state. If too far away, use
the explorer's ground cursor and Enter to walk closer, then choose the inventory option again. Transfers use Kenshi's space and theft
checks; success requires the item to leave the resource and arrive in your
inventory or equipped backpack. Results are also kept in Alt+D. After closing,
check the ore with I, then use the existing merchant dialogue and selling list.
The player verified opening Iron Resource from the explorer, describing Raw Iron,
collecting one unit and closing on September 9. The log confirms its arrival and
restored controls. Selling, backpacks, larger stacks, rejections and both pause
states still need specific in-game verification.

### In-game controls

- Alt+M on an object or character selected in either sonar or the explorer opens
  its favourite sound tags: Focus 1, Focus 2, Focus 3, Focus 4, Focus 5, Focus 6, Focus 7. Up/Down browse;
  Enter/Space choose; Backspace cancels. An existing favourite also offers
  Disable marker. Changing its sound keeps a single marker for that object.
- `[` / `]` cycle favourites and announce current name, direction, distance and
  sound. Each selection also plays the same positional item1 cue as Page Up/Down,
  before the spoken reading; a new selection cuts off the previous cue.
  Enter requests its native default action, Ctrl+Enter opens its orders, D describes and F1 or
  numpad 5 repeats. An unavailable target remains listed and removable with Alt+M.
- All available markers take turns, with at least 500 ms between starts. Their
  targets must appear in their current sonar category: leaving its results
  stops the sound immediately and cancels the pending turn, even if the object
  is still loaded. The favourite remains saved and resumes when detected again.
  Browsing a different category does not silence it. Their
  base repeat interval is one second through 200 m and two seconds beyond;
  waiting markers can extend that interval. Angular stereo panning places
  12/6 o'clock in the centre and 9/3 at the left/right extremes, with strength
  1.0. Pitch rises ahead and falls behind, reaching one octave at 100 m in
  either direction, with base pitch scale 1.0. Other floors use a 100 Hz low-pass
  filter for Focus pulses and 500 Hz for selection with [ and ].
  Volume decreases continuously by 0.1 per 20 m, staying at a minimum of 0.1
  from 180 m onwards. The camera centre is the origin; camera heading sets the
  horizontal axes and the camera's current floor is the floor reference.
  Manual pause keeps the sounds; menus, dialogues and loss of foreground suspend
  them. Saves made within the same campaign share its latest favourites,
  including tag changes and removals, inside the mod's `markers` folder.
  Quicksave, autosave and Save As join that shared list. Save a new game once
  to store its favourites. Rebuilding the HUD retains them; a new game or
  import starts a separate list. Older unlinked saves migrate individually
  until explicitly linked or saved again from a linked session.
  The player has confirmed the spatial audio;
  specific in-game verification of the new staggered timing remains pending.

- 1–9: select that squad character and announce name and status. 0 selects the
  tenth. Press the same number twice to retain Kenshi's camera-focus behaviour.
- Shift+1–0: toggle that character in the native selection. Briefly announces
  their name, selected/deselected state and total selected. Kenshi retains the last
  selected character if you try to remove them.
- S: selected character name, current status and goal.
- H: hunger and health by body part.
- Shift+T: day, time, money and the weather at your selected character's location.
  Time is also announced automatically at 6 AM, 12 PM, 6 PM and 12 AM.
  Weather is announced when it changes, after a short settling delay. Initial
  readings introduce the current time and weather. Automatic speech pauses
  with the game, in menus and when Kenshi loses focus. These notices are not
  added to Alt+D; use Shift+T to check them again, including while paused.
  `time_speak` and `weather_speak` independently disable automatic speech.
  A crash in the first weather query after loading has been corrected;
  in-game screen-reader verification of the fix is pending. Weather currently
  requires the verified Steam 1.0.65 executable; other builds retain the clock.
- Space: pause or unpause, announcing the resulting state.
- F2, F3 and F4: normal, fast and fastest game speed.
- Home / End: previous / next sonar category directly during play. Categories
  wrap through neutrals, hostiles, buildings, navigation structures,
  environmental objects, interactable objects, resources, containers, trading,
  stationary weapons and items,
  skipping allies and empty categories and announcing the current count. Allies
  use { / } instead. Each press checks current results; if every remaining
  category is empty, it announces that none are available.
- Alt+1 through Alt+8 jump directly to neutrals, hostiles, resources,
  interactable objects, containers, pickup items, buildings and navigation
  structures (ramps and doors), respectively. An empty destination announces
  its category-specific count, such as "0 buildings" or "0 hostiles", and
  remains selected. Plain 1 through 8 keep Kenshi's character selection. All
  eight chords are configurable as
  `key_sonar_category_neutrals`, `key_sonar_category_hostiles`,
  `key_sonar_category_resources`, `key_sonar_category_interactables`,
  `key_sonar_category_containers`, `key_sonar_category_items`,
  `key_sonar_category_buildings` and `key_sonar_category_navigation`.
- Press Alt+1 twice within 400 ms to filter neutrals by native dialogue
  availability. Page Up/Down reads each matching character and plays spatial
  `ping1` instead of `item1`. A single press selects eligible neutrals immediately;
  Home/End or another category clears the filter. Rebinding the neutral shortcut
  also rebinds its double tap. `sonar_double_tap_ms` (100–1500 ms) is available
  in the Sonar settings and takes effect after restart. This includes any neutral
  with dialogue, not only a recent caller. Both the ordinary Alt+1 category and
  its dialogue filter exclude dead, unconscious and currently fighting units.
  The player confirmed the latest double-tap implementation on October 1. See
  [dialogue sonar](docs/sonar-dialogo.md).
- Press Alt+2 twice within the same interval for dead or unconscious units of
  any faction, including your own squad and animals. Page Up/Down reads current
  results with the ordinary spatial selection cue. A single Alt+2 restores
  Hostiles. A conscious unit lying down does not qualify. The two presses must
  use the same category shortcut; Alt+1 followed by Alt+2 is not a double tap.
  Included in the player's October 1 confirmation of the double-tap shortcuts.
- Press Alt+3 twice for living, conscious units in native melee or ranged combat,
  regardless of faction or species. Page Up/Down uses the ordinary positional
  `item1` cue. A single Alt+3 restores Resources. Fallen units do not remain in
  this filter even if Kenshi temporarily retains their combat flag. Alt+4–0 have
  no double-tap assignment. The player confirmed the latest implementation on
  October 1; individual edge cases were not reported separately.
- Page Up / Page Down: previous / next target in that category, wrapping at
  both ends. Each press refreshes the list, distances, directions and door
  states. The initial category is allies; after changing category, Page Down
  reads its first target and Page Up its last. No menu opens and pause stays
  as you set it. Each target selection plays `item1.wav` once before requesting
  speech, using the same stereo direction, pitch and distance volume as favourites
  and the neutral/enemy radars. A new selection replaces the previous selection
  sound; it does not stop favourites or radars. The shared `marker_*` audio settings
  apply here too.

  Enter requests the native default right-click action on the target just read
  (for example mining a resource or picking up a ground item) and announces the
  native task name. Shift+Enter gives that same native action with Shift held,
  which adds supported actions to Kenshi's permanent Jobs list. Alt+Enter requests
  Go to that target. Ctrl+Enter opens its orders, with the
  usual temporary pause and Backspace to return. D reads its description;
  F1 or numpad 5 repeats its current position. Using the world explorer's
  arrows or Alt+Home/End/Page Up/Page Down returns focus to the world cursor,
  so Enter once again goes to the cursor's ground point. Camera shortcuts
  remain available. Changing the selected character starts fresh within the
  current category on the next sonar query. This integration is awaiting
  in-game screen-reader verification.

- Alt+Shift+E: open the nearby-object list. Up and Down move, Home and End jump to its
  first and last entries, Left and Right change what the list is a list of, and
  Backspace closes it.

  It opens on your allies. Left/Right here cycles allies, neutral characters,
  hostiles, buildings, navigation structures, environmental objects,
  interactable objects, resources, containers, trading,
  stationary weapons, items, and Misc. Neutral characters are everybody who is
  neither yours nor hostile, including shopkeepers and townsfolk. Alt+Shift+E includes
  all categories, even those with zero targets. Home/End during play skips empty
  categories and Allies; { / } is the direct route to allies.

  Buildings includes Small Shack, Storm House, Old Storm House, L House,
  Bughouse and Residential Small. Other functional buildings use the same
  category unless assigned to one of the following categories.
  Navigation structures contains walls, gates, doors in every
  state, ramps and recognized staircases. Environmental objects contains Small
  Barrel, Rum Barrels, Large Basket, Wooden Barrel, Table, Torch Post, Ceiling
  Lamp and Holy Street Torch. Interactable objects contains Camp Bed, Bench,
  Sitting Pillow, Campfire, Stool, Outhouse and Bed. Resources contains ore
  deposits in its own category. Containers contains Safe
  and Weapon Cabinet; Trading contains Shop Counter; Stationary weapons contains
  Mounted Crossbow and Mounted Crossbow mkII. Items retains the existing loose
  objects. Misc follows Items and includes other physical buildings and signs
  awaiting classification, with up to 500 results (`sonar_misc_max_results`, 1-500).
  Each target belongs to one category. Add a reviewed object's FCS id to the
  appropriate `sonar_*` list to move it out of Misc. Explicit invisible-marker
  exclusions still apply. Incomplete lists announce that more objects may be present.

  Doors report whether they are open, closed, opening, closing or broken.
  Doors attached to scanned buildings are included as separate targets.
  Recognized loaded staircase parts appear as separate entries, with direction,
  distance and height. Their location describes the staircase, not a verified
  entrance: Enter and Ctrl+Enter explain that you should choose a walking point
  in the world explorer. Staircase detection is awaiting in-game verification.
  The `sonar_*` category settings accept exact names or FCS ids, ignoring case
  and whitespace. Defaults use stable FCS ids and native building functions,
  so changing the game language does not change categories. Custom name rules
  remain optional. The old `sonar_resource_names` setting is no longer used.
  Mines, storage, beds, chairs, counters, lights and turrets are recognized by
  native function. Physical buildings with an inventory offer Open inventory,
  including empty inventories. Use requests the building's native default action.
  `sonar_buildings_interactable_only` is retained as a legacy setting; unassigned
  physical objects now go to Misc with either value. The explorer's Nearby list
  uses the same eligibility, including resources and Misc. Category changes log
  classification decisions and FCS ids for later review.
  The first entry counts and names the category, then says where you are:
  the way the camera is facing, the
  town and region around you, and the floor when you are not on the ground one.
  Each row after it names one thing, where it is on a clock face relative to the
  camera heading, how far away it is, and -- when it is not on your floor --
  both how many floors up or down it is and which floor that is. The first is
  the instruction; the second is the answer to "up to where", which stops being
  obvious the moment you are not standing on the ground floor.

- Enter, on a row of that list: request Kenshi's default right-click action.
  The game chooses the action and recipients from the actual target and state:
  picking up items, using resources/furniture, interacting with doors or characters.
  Speech names the requested native task and its actual target. Alt+Enter sends
  the same Alt+right-click as the game, allowing the explicit theft pickup of
  protected ground items. G moves to the selected target without performing its
  default interaction. These work in the live sonar, Alt+Shift+E, explorer objects and
  favourites; Enter and Alt+Enter include numpad Enter. Theft and Go to are
  configurable with `key_sonar_steal` and `key_sonar_go_to`.
  A target with no default action does not receive an invented movement order.
  Non-interactive buildings and landmarks retain native movement. The explorer's
  bare ground cursor still requests walking. See [native default actions](docs/accion-predeterminada.md).
  Shift+Enter requests the same native action with Shift held. Kenshi decides
  whether it becomes a permanent Job, a queued movement order, or is unavailable.
  Ctrl+Enter opens the same visible context menu as holding right click.
  Up/Down highlight and speak its actual options, including displayed percentages.
  Enter requests the highlighted native action; Shift+Enter requests that action
  with Shift held, allowing non-default actions to become permanent Jobs.
  Backspace closes both views.
  A second native panel is included with its own target. Moving the mouse onto
  another option updates the spoken focus. Available actions follow Kenshi's
  current selection and rules. This integration awaits in-game NVDA verification.
  Completing a Dismantle order announces “Alffredin has dismantled Torch Post.”
  with the actual character and target names, once, interrupting speech. This
  completion is not stored in Alt+D. Confirmed in game by the player with Torch Post.

- Pick up and Put down now follow the native context menu's availability,
  wording and selected-group behavior. V's own-character actions still apply
  only to the principal selected character.

- R: cancel the selected characters' movement and confirm it aloud. Arrival, or
  a route that turns out to be blocked, is announced after the list closes.
  While walking, the mod says the metres left when 75%, 50% and 25% of the
  initial distance remain. Each threshold is announced once per movement order,
  using the straight-line distance to the destination, as in the sonar.
- W / Shift+W: cycle walking speed forward / backward through Kenshi's modes
  (walk, jog, run and matching squad speed), announcing the resulting mode.
- E: toggle sneak for the selection and announce its resulting state.
- Alt+E: read the selected character's stealth state. Exposed and spotted add
  the clock directions from the matching native arrows. Stable state changes
  are spoken automatically.
- Alt+L: read the selected character's light: dark, dim or light.
- Alt+Shift+E: open the nearby-object list.
  [Details and verification](docs/sigilo-deteccion.md).
- J: toggle the native Jobs button for the selection; announce Jobs on/off.
- Shift+J: edit the primary character's permanent jobs. Up/Down browse;
  Ctrl+Up/Down move the focused job; Delete removes it; Enter repeats.
  Shift+J or Backspace closes and restores the prior pause state. The native
  panel stays visible and scrolls to the focused row. Changes affect only this
  character. Short messages report the verified result. Configurable through
  `key_jobs`, `key_jobs_toggle`, `key_jobs_remove`, `key_jobs_up`, `key_jobs_down`.
  Player-confirmed; the reviewed log verifies reading, both removals and closing.
  Reordering and J are not recorded in that session; [details](docs/tareas-permanentes.md).
- Shift+A: open behaviour modes. Up/Down browse passive, hold, ranged, block,
  jobs and taunt; Enter toggles the current mode for the selection. Backspace
  closes the menu and restores the previous pause state. The read state belongs
  to the primary selected character, as in Kenshi's HUD.
- In the Alt+Shift+E sonar, Ctrl+Enter opens the target's native context menu.
  D outside that menu reads the game's description of the current building,
  resource, item or character, if available; items use the same tooltips as I.

  Orders are no longer refused ahead of time for want of a route. Kenshi is
  still asked, and its answer still goes in the log, but it is not allowed to
  say no: in one recorded session the first order was granted, the character
  walked and arrived, and every order after that was refused -- including one to
  a point three metres away across open dirt. A blocked route is now reported
  from what your character actually does instead, which is a measurement rather
  than a prediction. `movement_check_path = true` in the settings file brings
  the old refusal back.

- World exploration is available directly during play; no activation key is
  needed. The cursor follows the camera centre, including native character
  following. Arrows release following and move from that current centre.
  The arrows follow the screen -- up goes where the camera faces,
  down goes back, and left and right follow its sides. A normal step is three
  metres -- short enough to land on a person or a barrel rather than stride
  over them, long enough that empty ground does not cost twenty presses; shift
  takes a ten-metre step. It names the object hit by Kenshi's
  real 3D picking ray, the same one a mouse click uses, and only when that hit
  lands on the spot you are pointing at. A confirmed ground surface is named
  with its elevation level, for example "sand, level 15". An unavailable or
  obstructed reading never establishes ground. Material comes from Kenshi's own footstep classification,
  the reading that decides which sound a boot makes, and there are nine of them:
  sand, grass, concrete, wood, metal, water, mud, snow and dirt. Water is the
  one worth listening for. The other eight tell you more about open ground;
  water contradicts it. If the ray
  itself does not answer in time it tries again rather than guess, and only
  says it cannot tell after a few more attempts. No object is ever named as
  being AT the cursor merely because it is nearby.
  A door hit by the ray reports its state, using the same words as the sonar.
  Recognized staircases are announced under Nearby using distance to their
  surrounding volume, and Alt+End counts them as navigation structures in its screen sectors.
  Proximity does not turn a staircase into a ray hit or establish whether it
  leads up or down. Initial coverage includes loaded Storm House, bravo tower
  and Ash Dome stair models; `stair_models` accepts exact model filenames or FCS
  part IDs. `stair_owner_radius_metres` controls the search for their buildings.
  Doors in the Nearby report also include their state; an open doorway does
  not have to block the ray to appear there.

  It also tells you what is around the cursor, which is a different question
  and is said in its own phrase -- "Nearby: ...". A ray stops at the first
  solid thing between the camera and the point, so a fallen beam laid across a
  shack hides everyone behind it, and no amount of aiming fixes that. So the
  explorer also asks the game what occupies a box around the cursor, three
  metres in radius and two metres up and down, which has no notion of what is in
  the way. Each thing comes with a direction (ahead, behind, left, right or a
  diagonal) and significant height difference, both FROM THE CURSOR.
  Directions follow the camera just like the arrows; no direction is invented
  when the camera heading is unavailable. For example, "Pacifier, neutral, left".
  A target directly above or below needs only height. Per-object distances are
  omitted because the search radius is small. Every
  detected object is spoken, nearest first, including people and objects that
  share a name. Each keeps its own direction and height; none are replaced by
  a count of unnamed objects.

  Things are said before the ground: somebody two metres away matters more than
  which patch of dirt the cursor is on. The ground's elevation, the clock
  position and the distance come last. After a nearby list, "Cursor" introduces
  its clock position and distance FROM YOUR CHARACTER. Without nearby objects,
  that label is omitted. Nearby directions and heights are FROM THE CURSOR.
  `explorer_nearby_max = 0` in the settings file switches the box off and
  leaves the ray on its own. Any positive value reads the full Nearby list;
  this legacy setting no longer limits how many objects are named.

  Each cursor reading also keeps a temporary list: the focused object first,
  then every nearby object in spoken order, including separate objects with
  the same name. Ctrl+Page Down selects the next item; Ctrl+Page Up selects
  the previous one. They wrap around; the first press selects the first or
  last item respectively. Each selection reads one item and its current position,
  without the "Nearby" introduction. Repeating the selected item also omits it.
  Enter requests that item's native default action, and Ctrl+Enter opens its available orders, just
  like the sonar. Backspace closes the orders and returns to the selected item,
  restoring your previous pause state. F1 or numpad 5 repeats its current
  position and state; D reads its game description when available.

  With the arrows, character and animal names add only ally, neutral or hostile,
  followed by at most one relevant state: dead, unconscious or down. Selecting
  one with Ctrl+Page Up/Down also reads its faction and current activity, when
  the game provides them. F1 or numpad 5 repeats these details for the selected
  item. Dead or unconscious characters have no activity announced; unavailable
  details are omitted. No normal-health message is added.
  The list keeps the same objects until another
  cursor reading; it does not scan automatically. If an object disappears,
  it is reported as unavailable. A change of camera follow target requires a new
  cursor reading. Using sonar navigation transfers the target focus to the sonar.
  Moving the cursor, recentering or changing floors clears the item selection
  and prepares a new list; Enter then goes to the ground point until you select
  an item again. Ctrl+Page Up/Down pressed while a reading finishes is applied
  to that new list. Listed staircases retain the sonar's limitation: an entrance
  is not yet known, so choose a ground point with the arrows to walk there.
  The player tested the item selection and the added faction and activity
  details in-game with NVDA.

  The explorer also reads the cursor's settlement, terrain biome and geographic
  region, using the same labels as Alt+Shift+E. Each is repeated only when its identity
  changes, so a terrain change is distinguishable from a regional border.
  Leaving a town is announced too: "Out of The Hub". Set
  `explorer_repeat_location = true` to hear all available fields on every reading.

  A town counts as beginning well inside the land it claims, not at the edge of
  it. Kenshi's own answer to "which town is this point in" is the whole
  territory, which for the Hub is two hundred and fifty metres and would have
  you told you are in the Hub from far outside its walls;
  `explorer_town_borders_percent` is how much of that claim counts, and its
  default of a quarter was measured against where the Hub's walls actually
  stand.

  Z reads the settlement, terrain biome and geographic region at the retained
  explorer cursor: for example, "Biome The Rift. Region Venge." An unavailable
  biome or region is reported explicitly. Moving the arrows changes this point;
  walking or selecting another character does not automatically recenter it.
  Alt+Home returns it to the selected character. Z fires no ray and moves nothing.
  Menus and text fields take priority. Alt+Z retains its camera report.

  Shift+Z opens the adjacent-regions menu (`key_adjacent_regions = shift+z`).
  Up/down browse rows such as "Grey Desert at north"; Enter or the repeat key
  reads the current row again. Backspace or Shift+Z closes and restores the
  previous pause. Directions point from the retained cursor towards the nearest
  shared frontier, using the sonar's compass calibration. Regions touching only
  at a corner are excluded. Unknown regional data produces a partial-list notice.
  These directions describe geography and do not establish a walkable route.
  This addition is pending in-game verification with NVDA.

  Alt+Home brings the cursor back to your character. Alt+End reads five distance
  bands, nearest first: Very near (0-20 metres, inclusive), Near (21-49),
  Medium (50-299), Far (300-499),
  Very far (500 or more). Each band reads screen left, centre, right. It counts
  each occupied sonar category, in the same order: allies, neutrals, hostiles,
  buildings, navigation structures, environmental objects, interactable objects,
  resources, containers, trading objects, stationary weapons, pickup items and Misc. Animals use
  their ally, neutral or hostile category too. Discovered settlements follow the
  categories in each sector. Empty bands, categories, columns and your selected
  character are omitted. Each occupied band is named only once. Groups read only
  counts and names/categories; no individual metres or distance ranges:
  "Very near: centre, 1 hostile. Right, 5 hostiles. Medium: right, 1 resource."
  Band distances are horizontal from your selected character, rounded to whole
  metres; camera zoom and tilt do not change them. Town distances
  refer to their centres and stair distances to
  the nearest point of their volume, not the walking route or entrance.
  `explorer_view_near_metres`, `explorer_view_medium_metres` and
  `explorer_view_far_metres` set the exclusive upper bounds; they must increase.
  Invalid combinations restore all three defaults (50, 300, 500).
  `explorer_view_very_near_metres` sets the inclusive Very near limit (20).
  If it reaches or exceeds the Near boundary, only this new limit is reduced
  to Near minus one; existing custom boundaries are preserved.
  Doors and recognized staircases count as navigation structures. The same
  configurable category rules and exclusions apply as in the sonar.
  Left and right here are screen regions. The sonar's clock measures from the
  camera centre using its heading: 3 o'clock is right and 9 o'clock is left.
  Screen projection and horizontal clock bearings can differ.
  Alt+Shift+L opens sonar settings (`key_sonar_settings`) to control this detail.
  Shift+A continues to open behaviour modes; Alt+Shift+E opens the sonar list.
  Up/Down browse thirteen sonar categories and settlements, including Resources
  immediately after Interactable objects; Space or Enter checks
  or unchecks a category, and Backspace closes. Checked categories read the
  number of objects with each name: for example, "1 Small Sack and 1 Table"
  replaces "2 buildings". Unchecked categories retain their counts. All start unchecked;
  empty categories stay silent. Settings apply to the next Alt+End query and
  are saved automatically across restarts. Opening the menu temporarily pauses
  the world; closing it restores your previous pause state.
  The cursor still provides individual detail as you move it.
  The first occupied sector interrupts preceding speech; the following sectors
  are queued in order. Moving the cursor cancels the previous view report.
  Nearby objects and sector counts use the cursor's selected floor; settlements
  are exempt, and staircases use their vertical span instead of their owner's
  floor. Alt+Page Up/Down changes that floor; Alt+Home returns to your character's
  floor. Every uncertain point reading starts with a brief status such as
  "Obscured", "Offscreen" or "Unconfirmed", even after
  another arrow interrupted the previous speech. It distinguishes a point
  outside the view, a blocked view from the camera, an unavailable reading,
  an unconfirmed surface, an unconfirmed surface on the selected floor, and
  disabled point detection. A blocked view does not mean the walking route is
  blocked. Recovery advice is read ONLY with F1 or numpad 5, never automatically
  when starting exploration, recentering or changing floors. Another key cancels
  pending advice. Adjust the
  camera with Alt+arrows or return the cursor to your character with Alt+Home;
  check the viewed floor with Alt+Page Up/Down when the floor is unconfirmed.
  These controls are configurable. The mod does not move the cursor or change
  the camera automatically to recover a failed reading.
  Nearby candidates are searched within the sonar radius of the cursor (80
  metres by default); discovered settlements are counted up to 2 kilometres
  from your character. Hidden entities are excluded from the nearby counts,
  but being inside the view does not guarantee that no wall obscures an entity.
  "Partial count" means a query limit was reached or settlement data was unavailable.
  Alt+Page Up and Alt+Page Down change the floor you are looking at.
  Enter sends whoever is selected to that exact ground position unless you
  have explicitly selected an item with Ctrl+Page Up/Down or the sonar controls.
  Alt+Page Up raises the viewed floor and Alt+Page Down lowers it, as in Kenshi.
  Tab does not move the world cursor; it keeps Kenshi's squad-switching action.
  Space pauses or resumes the game independently. Giving an order retains the
  cursor and never changes the pause you chose. You can keep exploring while
  the character walks; the cursor neither follows them nor speaks automatically.
  A requested cursor reading interrupts the current speech.
  Alt+Shift+E, Alt+D, C and I remain available for the sonar, message log, character
  sheet and inventory. Those lists pause the world temporarily; closing them
  returns to the same cursor and restores the previous pause state. Menus,
  dialogs and text fields take priority over world navigation. Alt+E and
  Backspace no longer open or close an exploration mode.
  Camera movement is requested only by world/camera keys; native character
  selection and camera-follow controls remain available. Camera keys announce
  the camera itself; use a world reading key to describe the cursor again.

- Alt and the arrows: turn the camera and change its angle. Alt and plus or
  minus moves it in and out. Alt+Z says which way it faces, at what angle and
  how far out. Hold shift with any of them for a fine step.

  The camera is not scenery here. Every clock position this mod speaks is
  measured from where the camera is looking, so until it had keys, "three
  o'clock" meant whatever direction the last thing to move the camera had left
  behind, and there was no way to read it or change it. It matters twice over
  inside the explorer, whose ray is fired FROM the camera through the cursor:
  the camera decides what is in the way, how accurate the aim is, and whether
  the point is on screen at all. If the explorer stays quiet about something
  you know is there, turning the camera is the first thing to try.

  Turning moves a whole compass point per press, so eight presses is a full
  turn and the heading always lands on one of the eight directions the mod
  names. These work during world navigation, and do nothing while
  the nearby-object list or the message log is open -- those are snapshots
  taken with the heading the camera had when they opened, and turning the
  camera underneath one would not change what it says, only make it wrong.

- Alt+Shift+1, Alt+Shift+2 and Alt+Shift+3: camera presets, which are three instruments rather
  than three tastes. Overhead puts nothing between the camera and the ground,
  so the explorer's ray is at its most reliable and "open ground" is an answer
  you can trust. Low stops that ray at whatever stands at head height, which is
  the question "what is in my way". Oblique is the ordinary playing angle in
  between. `camera_presets` in the settings file changes all three.

- C opens the character sheet; I opens the spoken inventory together with
  Kenshi's inventory window. Closing the list also closes that window; closing
  the window ends the spoken list. The inventory guide reads the native total
  weight/capacity and burden classification as shown on screen. Up and Down
  move through entries, Left and Right change groups or inventory sections,
  and Backspace closes the list. In the character sheet, 1 through 0 change
  the squad character while the sheet remains open. The character sheet keeps
  the focused stat and reads that stat again
  with the new character's name, for immediate comparison.
  Press D on a stat to hear its description. On an item, D opens its tooltip as
  a list: the authored description comes first, followed by each native field.
  Up/Down browse one field at a time; Home/End jump to the ends and Backspace
  returns to the item. D on the guide or an empty slot says "No description".
  In the inventory, Enter on an item opens its action list: move to the main
  inventory, unequip into it, equip in a compatible slot, move to a carried bag,
  or drop the whole stack. An occupied equipment slot must be emptied first.
  Up and Down choose an action; Enter performs it; Backspace returns to the item.
  Bag contents appear as additional sections, so items can also be moved out.
  A destination that cannot accept the item leaves it in place; if the game
  accepts only part of a stack, the remaining items return to the original slot.
  To pick up a dropped item, open Alt+Shift+E, choose the Objects category, select the
  item and press Enter for its native pickup action. Alt+Enter only approaches it.
  Orders run when the game resumes.
  Moving equipment to the main inventory, dropping it and equipping it have been
  verified with a screen reader. Bag transfers and pickup await verification. Moving bags
  inside bags and removing shackles through this menu are not included yet.

- Shift+V on a character selected with Page Up/Down, Ctrl+Page Up/Down, the favourite
  brackets, or inside Alt+Shift+E selects it in Kenshi as a normal left click and opens
  that character's statistics. This includes
  enemies and animals. The opening line gives their name and faction.
  Up/Down reads one row at a time from Kenshi's HUD: a visible slavery or bounty
  notice first, followed by status, objectives, statistics, blood, hunger and
  body parts. Labels, values and modifiers follow the game's display. D reads
  the current row's native description, including the slavery notice.
  F1 or numpad 5 repeats the row; Home returns to the title and End goes to
  the last row. Shift+V or Backspace closes it, keeping the target. Inside Alt+Shift+E it
  returns to the same sonar row. The game pauses while the snapshot is open
  and restores the previous pause when you return to the world.
  Buildings and resource deposits use the same shortcut: Up/Down reads their
  native information and D reads the current row's tooltip. This includes beds,
  campfires, doors, storage and mines, with fields chosen by Kenshi. Native
  selection can also open a building inventory or select its door. When the
  selected building's own inventory window is visible, its item stacks and
  rendered quantities are included in the spoken list. Closing the
  spoken list leaves the visual target selected. S, health and V return the HUD
  to your controlled character without clearing your selected group.
  Character navigation in all four lists also reads faction and one current
  state, with critical medical states taking priority over combat or activity.
  The player has confirmed native target selection and building information work.
  The log records three building types and Alfredin; it does not separately
  verify every building type or entry point.
  The player has confirmed the earlier character menu works with a screen reader. The recorded
  test covers a favourite character, all rows and return to the world;
  other entry points, critical states and different anatomies still need
  specific in-game verification.

- V opens your own character's modifiers, current attributes and actions.
  The opening line begins with the character's name and faction.
  Left and Right cycle through three sections. The second contains
  visible state, objective, attributes and encumbrance: State, Objective,
  Encumbrance, Attack, Defense, Strength,
  Dexterity, Toughness and Dodge, using the values shown by Kenshi.
  The player has confirmed the new section works with a screen reader.
  Up and Down move through the entries,
  Home and End jump to its ends, and D reads the current modifier's tooltip.
  V or Backspace closes it. The game is paused while reading. The list and
  tooltip reading have been verified in game with a screen reader.

  The third section, Character actions, offers First aid, Repairs, Splint
  injuries, picking/cutting/forcing your shackles, Put down, Stand up and
  Escape from your cage when Kenshi offers them in the current state.
  From the opening section, press Left once or Right twice to reach it.
  Up and Down choose an action; D explains its requirements. Enter requests
  it for the main selected character only and closes V. Supplies and skill
  requirements still apply. The spoken response confirms the request, not
  completion. Actions are checked again when confirmed; changing the selected
  character closes V. The player has reviewed the update and approved it;
  individual tests of all nine actions have not been documented.

- Alt+D: open Kenshi's own message log -- the DIALOGUE tab of the window M
  opens. Up and Down move through it, Home and End jump to its ends, and
  Backspace or Alt+D again closes it. The game is paused while it is open.

  You do not have to open it to hear it: every line the game writes there is
  spoken as it happens, so a conversation, an arrival or an attack reaches you
  without a window. The list is for going back over what went past. It holds
  the last hundred lines of the game you are playing and starts empty each time
  you load. `journal_speak`, `journal_history` and `key_journal` in the
  settings file change all of this.

- Alt+H: open the separate notice history, newest first. It stores screen
  notifications and the selected player's native crime warnings. Arrows browse,
  Home returns to the guide, End reaches the oldest notice, and Backspace or
  Alt+H closes and restores the previous pause state. New notices play `ping1`
  independently of speech, so interrupting NVDA does not stop the cue. Crime
  warnings interrupt speech; ordinary notices queue. The changing crime timer
  does not repeat the announcement. `key_notices` changes the shortcut; the
  `notices_*` options control voice, history size, repetition and ping volume.
  Confirmed by the player in game on October 1. The log records general notices,
  history browsing, a trespassing crime and two settlement discoveries.

Q, W, E, A, S and D are removed from Kenshi's camera controls while the in-game
HUD is active, because this accessibility scheme reserves them for keyboard
commands. H is also removed from its original editor-gizmo command. This only
changes the live command map: the mod never rewrites Kenshi's controls file.

A key with Alt or Control held only ever does what is bound to that exact
combination, so Windows shortcuts such as Alt+F4 never also announce a game
speed. Shift is the exception: it falls through to the unshifted binding, which
is what lets it mean "a fine step" on the camera keys and "previous" in a list
without every binding needing to be written twice. All HUD bindings and the
list of blocked keys are configurable in `WalkingThroughTheBlack.cfg`.

---

## Requirements

- Windows, and *Kenshi* on Steam, version **1.0.65** or **1.0.68**.
- A screen reader. NVDA is what this is tested with; without any reader running,
  it falls back to a SAPI voice.
- About 250 MB of free disk space, most of it RE_Kenshi's.

---

## Installing

1. Extract the whole download somewhere -- keep the folders together.
2. Run **`install.bat`**. Windows will ask for administrator permission, because
   Kenshi lives under `Program Files`.
3. Turn your screen reader on and start Kenshi from Steam.

When the main menu appears, you should hear the mod name and version followed by
the menu and the first item. The cursor is ready immediately after that.

The installer also installs **RE_Kenshi**, which is what loads this mod, unless
you already have it. You will see a **SmartScreen warning** when it runs:
RE_Kenshi's installer is not digitally signed, which is normal for a hobby
project. The exact file this release ships is verified by SHA-256 before it is
run, and its licences are in the `rekenshi` folder.

RE_Kenshi is based on Kenshi 1.0.65. On 1.0.68 its installer creates a separate
downgraded executable; **your own `kenshi_x64.exe` is not modified**.

One RE_Kenshi setting is changed: its settings window no longer opens on top of
the game at every launch. That window can only be closed with a mouse, so with a
screen reader it is a panel that never goes away. It is still reachable the
normal way -- OPTIONS, then MODS, then RE_KENSHI SETTINGS -- and uninstalling
turns it back on.

### If you would rather do it by hand

Copy the contents of `mod\` into
`<Kenshi>\mods\WalkingThroughTheBlack\`, then add a line
`WalkingThroughTheBlack.mod` to `<Kenshi>\data\mods.cfg`. RE_Kenshi has to be
installed first, from `rekenshi\`.

---

## Settings

After installing, this file is yours to edit:

```
<Kenshi>\mods\WalkingThroughTheBlack\WalkingThroughTheBlack.cfg
```

It is plain text, one `key = value` per line, and every setting is explained in
place. It contains the language, speech timing and every menu key. English is
built in; Spanish ships as `lang\es.lang`, and any other language is a copy of
that file with the lines translated.

The sonar detail menu saves its checkboxes in `sonar-settings.cfg` beside the
DLL, using stable category keys and 1 (names) or 0 (count). Reinstalling leaves
these choices intact. If saving fails, the menu reports that the changes apply
only for the current session.

**Reinstalling never overwrites this file**, and uninstalling keeps a copy of it
in `%LOCALAPPDATA%\WalkingThroughTheBlack\`.

---

## If you hear nothing

Read the log. It is plain text, next to the mod:

```
<Kenshi>\mods\WalkingThroughTheBlack\WalkingThroughTheBlack.log
```

It records whether the mod loaded, which screen reader was found, and what the
speech library answered for every line. That tells apart "the mod never loaded"
from "the mod spoke and nothing came out", which is most of the diagnosis.

If the log does not exist at all, the mod was never loaded: check that
`Plugins_x64.cfg` in the Kenshi folder has a line `Plugin=RE_Kenshi`, and that
`data\mods.cfg` lists `WalkingThroughTheBlack.mod`.

---

## Uninstalling

Run **`uninstall.bat`**. It removes exactly what the installer recorded and
nothing else: our folder, our line in your mod list, the RE_Kenshi setting we
turned off, and -- only if the installer put it there, and only after asking
you -- RE_Kenshi, through RE_Kenshi's own uninstaller.

**Your saves are never touched.**

---

## Licence

GPL-3.0-or-later. Not a preference: this mod links against KenshiLib, which
requires its plugins to be GPLv3 as well. The full text is in `LICENSE`.

Bundled third-party components, redistributed unmodified:

- **RE_Kenshi** and **KenshiLib** by BFrizzleFoShizzle. GPLv3; its own licence
  files, and those of everything it bundles, are in `rekenshi\Licenses\`.
- **Tolk** by Davy Kager (LGPL-3.0), and **nvdaControllerClient64** by NV
  Access (LGPL-2.1), in `mod\`. Source code:
  <https://github.com/dkager/tolk> and <https://github.com/nvaccess/nvda>.

Details of every third-party component are in `THIRD-PARTY-NOTICES.md`, and
the LGPL texts in `plugin\licenses\`, both in the source repository.
