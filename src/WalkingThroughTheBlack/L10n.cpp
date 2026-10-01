// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "L10n.h"
#include "KeyValues.h"
#include "Log.h"
#include "Text.h"

#include <cstring>

namespace
{
    struct Entry
    {
        const char* key;
        const char* english;
    };

    // The English defaults. Every word the mod ADDS is here; nothing that
    // reaches the player's ears is written at a call site.
    //
    // Note what is NOT in this table: the name of a single Kenshi button. "New
    // Game", "Options", "Exit" are the game's words, read from the caption
    // MyGUI has already rendered, so a player running Kenshi in German hears
    // German. Only the connective tissue is ours -- the word "button", the
    // phrase that turns two numbers into a position.
    const Entry kEnglish[] =
    {
        { "management.join", "{0}. {1}" },
        { "management.name_result", "Faction name: {0}" },
        { "management.cancelled", "Editing cancelled" },
        { "management.closed", "Management closed" },
        { "management.unavailable", "Management access is unavailable" },
        { "management.relations", "Faction relations" },
        { "management.faction_name", "Your faction name" },
        { "management.information", "Active contracts and upcoming events" },
        { "management.ai", "AI settings" },
        { "management.tab", "{0}, tab {1} of {2}" },
        { "management.enter", "Accessible content available" },
        { "management.not_adapted", "The native tab is visible. Its content is not yet accessible" },
        { "management.tabs_guide", "{0} and {1}: switch tabs. {2}: enter the selected tab" },
        { "management.close_guide", "{0} or {1}: close" },
        { "management.back_guide", "{0}: return to tabs" },
        { "management.choice", "{0}, option {1} of {2}" },
        { "management.choice_guide", "{0}: confirm; {1}: cancel" },
        { "management.disabled", "Unavailable" },
        { "management.rows", "{0} entries" },
        { "management.ai_scope", "These are your faction's general AI settings. The game saves them with the campaign" },
        { "management.content_guide", "{0}: browse entries. {1}: edit or activate. {2}: description" },
        { "management.sections_guide", "{0} and {1}: switch sections" },
        { "management.editing", "Editing faction name: {0}. Type a name; Enter confirms; Escape cancels" },
        { "management.changed", "The entry has changed. Review it and try again" },
        { "management.empty_choice", "No options available" },
        { "management.contract_requested", "Manage Contract requested from the game. No renewal confirmed" },
        { "management.rejected", "The game did not confirm the change" },
        { "management.no_description", "No description available" },
        { "build.join", "{0}. {1}" },
        { "build.cancel", "Cancel all and close" },
        { "build.closed", "Construction closed. Pending plans cancelled" },
        { "build.unavailable", "Construction access is unavailable" },
        { "build.variants", "Building variants" },
        { "build.details", "Details and materials" },
        { "build.actions", "Actions" },
        { "build.floor_commands", "Floor and commands" },
        { "build.empty", "Empty" },
        { "build.disabled", "Unavailable" },
        { "build.choose", "Select a building first" },
        { "build.spatial", "Placement. Arrows move the preview. {0} places one provisional plan; {1} returns to the menu" },
        { "build.undo", "Undo requested" },
        { "build.confirm", "Construction confirmation requested" },
        { "build.position_unavailable", "Preview position is unavailable. No plan placed. Return to the menu or try another building" },
        { "build.offscreen", "That position is outside the camera view" },
        { "build.cursor_offscreen", "The requested cursor point is outside the camera view. The preview has not been moved" },
        { "build.projection_unavailable", "The cursor position could not be projected through the camera. The preview has not been moved" },
        { "build.help.title", "Construction controls" },
        { "build.wall.help", "Walls: {0} fixes the start, then adds the pending wall sections. {1} ends the trace, discarding the unaccepted section and keeping previous plans. Confirm submits those plans" },
        { "build.wall.unavailable", "The wall state could not be verified. No success has been confirmed" },
        { "build.wall.started", "Wall start fixed. Move the endpoint with the arrows, then press the placement key to add the sections" },
        { "build.wall.added", "{0} provisional wall pieces added. {1} plans pending confirmation" },
        { "build.wall.finished", "Wall trace ended. The unaccepted section was discarded. Previous plans remain pending confirmation" },
        { "build.wall.choose_start", "Choose the wall start. The placement key fixes this point" },
        { "build.wall.extending", "Extending wall. The placement key adds these sections" },
        { "build.wall.length", "{0} preview pieces. Endpoint distance from the start: {1} metres" },
        { "build.wall.blocked", "The native wall checks do not pass. The specific reason is unavailable" },
        { "build.help.panels", "{0}: previous panel; {1}: next panel" },
        { "build.help.select", "{0} and {1}: select categories and buildings" },
        { "build.help.variants", "{0} and {1}: previous and next building variant" },
        { "build.help.activate", "Selecting a building starts its preview. {0}: enter placement; press again to request one plan. In Actions, activate Confirm to submit the plans" },
        { "build.help.describe", "{0}: details and materials; {1}: read these controls" },
        { "build.help.nearby", "{0}: describe useful buildings within {1} metres of the preview" },
        { "build.help.move", "In placement, the four navigation keys move the preview. {0}: return to the character. {1} or {2}: return to the menu" },
        { "build.help.rotate", "{0} and {1}: rotate left and right" },
        { "build.help.height", "{0} and {1}: lower and raise height" },
        { "build.help.tilt", "{0} and {1}: decrease and increase slope" },
        { "build.help.floor", "{0}: floor up; {1}: floor down" },
        { "build.help.close", "{0}: undo. {1} or {2}: cancel pending plans and close" },
        { "build.unchanged", "Variant unchanged" },
        { "build.placed", "Provisional plan placed. Use Confirm to commit construction" },
        { "build.rejected", "No plan placed. {0}" },
        { "build.position", "{0} o'clock, {1} metres. Floor {2}" },
        { "build.orientation", "Rotation {0} degrees. World height {1}" },
        { "build.checks_pass", "Preview checks pass. Kenshi checks further requirements when placing" },
        { "build.reason.preview", "The building preview model is not ready; its placement cannot be validated yet" },
        { "build.reason.collision", "The preview overlaps an obstacle" },
        { "build.reason.characters", "A character is obstructing the preview" },
        { "build.reason.floor", "The selected floor is not valid for this building" },
        { "build.reason.indoors", "The indoor or outdoor requirement is not met" },
        { "build.reason.slope", "The ground slope is not suitable" },
        { "build.reason.ground", "This ground does not support the building" },
        { "build.reason.nodes", "The building's access or use points are obstructed" },
        { "build.reason.blocked", "The preview blocks another building's access or use points" },
        { "build.reason.clearance", "There is not enough clearance above or below the preview" },
        { "build.reason.unknown", "Kenshi did not provide a specific reason for the rejection" },
        { "build.cursor_position", "Requested cursor: {0} o'clock, {1} metres. The preview has not reached that position" },
        { "build.nearby_unavailable", "Nearby buildings are available while placing a valid preview" },
        { "build.nearby_empty", "No useful buildings within {0} metres of the preview" },
        { "build.nearby_count", "Nearby buildings within {1} metres: {0}" },
        { "build.nearby_row", "{0}. {1}" },
        { "build.nearby_partial", "Showing the nearest {0}; more buildings are in range" },
        { "squad.join", "{0}. {1}" },
        { "squad.guide", "Squads. {0} or {1} closes the window" },
        { "squad.navigation", "{0}: navigate. {1} or left/right: change section. {2}: select or activate" },
        { "squad.squads", "Squads" },
        { "squad.current", "Squad: {0}. Members: {1}" },
        { "squad.selected_all", "All {0} characters in {1} selected" },
        { "squad.selected_count", "Selected {0} of {1} characters in {2}" },
        { "squad.member_selected", "{0} selected. Total: {1}" },
        { "squad.member_deselected", "{0} deselected. Total: {1}" },
        { "squad.selection_empty", "No characters in {0}" },
        { "squad.selection_unavailable", "Squad selection is not available" },
        { "squad.members", "Members" },
        { "squad.actions", "Actions" },
        { "squad.count", "Members: {0}" },
        { "squad.new", "New squad" },
        { "squad.rename", "Rename squad" },
        { "squad.delete", "Delete empty squad" },
        { "squad.up", "Move squad up" },
        { "squad.down", "Move squad down" },
        { "squad.member_up", "Move member up" },
        { "squad.member_down", "Move member down" },
        { "squad.move", "Move member to a squad" },
        { "squad.move_menu", "Move {0}. Choose a destination squad with up/down and press {1}. {2} cancels" },
        { "squad.move_choice", "Move {0} to {1}" },
        { "squad.no_destination", "There is only one squad. Create another squad before moving a member" },
        { "squad.move_end", "Move {0} to the end of {1}. Press {2} to confirm, or choose a member to insert before" },
        { "squad.exchange_target", "Exchange {0} with a member of {1}. Choose that member and press {2}" },
        { "squad.exchange_empty", "This squad is empty. Choose another squad to exchange members, or cancel and use Move member" },
        { "squad.exchange", "Exchange with another member" },
        { "squad.dismiss", "Dismiss member" },
        { "squad.select_squad", "Select a squad first" },
        { "squad.select_member", "Select a member first" },
        { "squad.destination", "Choose a destination squad, then a member and activate. The Members guide moves to the end. Exchange requires a member. Back cancels" },
        { "squad.editing", "Editing squad name: {0}. Enter applies; Escape cancels" },
        { "squad.closed", "Squads closed" },
        { "squad.unavailable", "Squad management is not available" },
        { "squad.done", "Squad action completed" },
        { "squad.rejected", "Kenshi did not confirm the action. Check the selected squad and member" },
        { "squad.edge", "Already at the end of the list" },
        { "squad.changed", "The squad or its members changed. Review the selection before trying again" },
        { "squad.cancelled", "Move cancelled" },
        { "squad.panels_unavailable", "The two native squad panels are not available together. Place the squads next to each other and try again" },
        { "research.join", "{0}. {1}" },
        { "research.section", "{0}: {1}" },
        { "research.empty", "Empty" },
        { "research.progress", "Progress: {0} percent" },
        { "research.closed", "Research closed" },
        { "research.unavailable", "Research is not available" },
        { "research.no_description", "No description available" },
        { "research.changed", "The research queue changed. Review it before trying again" },
        { "research.already_queued", "Already in the research queue" },
        { "research.edge", "Already at the end of the queue" },
        { "research.order_rejected", "Kenshi does not allow that research order" },
        { "research.added", "Added to research queue: {0}" },
        { "research.removed", "Removed from research queue: {0}" },
        { "research.moved", "Moved in research queue: {0}" },
        { "research.rejected", "Research action was not confirmed. Press the description key for requirements" },
        { "environment.time", "Time: {0}" },
        { "environment.morning", "It is 6 AM" },
        { "environment.noon", "It is 12 PM" },
        { "environment.evening", "It is 6 PM" },
        { "environment.midnight", "It is 12 AM" },
        { "environment.weather", "Weather: {0}" },
        { "environment.normal", "normal" },
        { "environment.sandstorm", "sandstorm" },
        { "environment.rain", "rain" },
        { "environment.acid_rain", "acid rain" },
        { "environment.acid", "acidic weather" },
        { "environment.burning", "burning weather" },
        { "environment.gas", "gas" },
        { "environment.unavailable", "Weather unavailable" },
        { "screen.pause", "Pause menu" },
        { "screen.prospecting", "Prospecting" },
        { "prospect.requested", "Prospecting requested." },
        { "prospect.guide", "{0} read controls; {1} change sections; {2} activates. The resource map is not yet described." },
        { "screen.saveload", "Save and load games" },
        { "role.save", "saved game" },
        { "saveload.games", "Saved games" },
        { "saveload.controls", "Controls" },
        { "saveload.details", "Game details" },
        { "saveload.empty", "No saved games" },
        { "saveload.name", "Save name" },
        { "saveload.no_details", "No details available. Select a saved game first" },
        { "saveload.help", "Up and down select a game. Enter goes to controls. {0} and {1} change sections. {2} reads game details. Enter on the name edits it; Enter finishes editing. Use the Save or Load button to confirm" },
        { "screen.options", "Options" },
        { "pause.not_supported", "{0}. This section is not accessible yet" },
        { "options.help", "{0} and {1} change tabs. Left and right adjust values. {2} reads the description" },
        { "advanced_options.help", "{0} reads the description" },
        { "options.binding_slot", "{0}, binding {1}" },
        { "options.unbound", "unassigned" },
        { "options.release_key", "Release the key to start rebinding" },
        { "options.press_key", "Press the new key or key combination. Escape cancels" },
        { "options.binding_unchanged", "Key binding unchanged" },
        { "options.binding_changed", "Key bindings changed: {0}" },
        { "options.no_description", "No description" },
        { "character.dying", "dying" },
        { "character.fighting", "fighting" },
        { "character.details", "{1}, faction, {0}" },
        { "character.faction", "faction, {0}" },
        { "target.partial", "Some visible data could not be read." },
        { "target.production_progress", "Production progress" },
        { "target.title", "{0}, statistics" },
        { "target.building_title", "{0}, building information" },
        { "target.no_object", "No character or building targeted" },
        { "target.attack", "Attack" },
        { "target.defense", "Defense" },
        { "target.combat_value", "{0}, modifier {1}" },
        { "target.status", "Status" },
        { "target.health", "Health" },
        { "target.blood", "Blood" },
        { "target.faction", "Faction" },
        { "target.percent", "{0}%" },
        { "target.health_value", "{0} of {1}" },
        { "target.part", "Part {0}" },
        { "target.missing", "missing" },
        { "target.crushed", "crushed" },
        { "target.prosthetic", "{0}, prosthetic" },
        { "target.unknown", "unavailable" },
        { "target.no_character", "No character target" },
        { "target.unavailable", "Statistics unavailable" },
        { "target.closed", "Statistics closed" },
        { "combat_feedback.on", "Combat on" },
        { "combat_feedback.off", "Combat off" },
        { "combat_feedback.dealt", "Hit {0}" },
        { "combat_feedback.taken", "Took {0}" },
        { "combat_feedback.ranged_shot", "Shot" },
        { "combat_feedback.ranged_dealt", "Ranged hit {0}" },
        { "combat_feedback.ranged_taken", "Took shot {0}" },
        { "combat_feedback.ranged_miss", "Ranged miss" },
        { "combat_feedback.miss", "Miss" },
        { "combat_feedback.blocked", "Blocked" },
        { "combat_feedback.block", "Block" },
        { "markers.focus1", "Focus 1" },
        { "markers.focus2", "Focus 2" },
        { "markers.focus3", "Focus 3" },
        { "markers.focus4", "Focus 4" },
        { "markers.focus5", "Focus 5" },
        { "markers.focus6", "Focus 6" },
        { "markers.focus7", "Focus 7" },
        { "markers.remove", "Disable marker" },
        { "markers.current_tag", "{0}, selected" },
        { "markers.menu", "Sound tag for {0}. {1} to choose, {2} to return" },
        { "markers.no_target", "Select a world object or character first" },
        { "markers.empty", "No markers" },
        { "markers.unavailable", "{0}, unavailable" },
        { "markers.assigned", "{0}, marked with {1}" },
        { "markers.removed", "Marker disabled for {0}" },
        { "markers.closed", "Sound tags closed" },
        { "markers.failed", "Markers unavailable" },
        { "markers.audio_failed", "Sound could not be loaded. Marker unchanged" },
        { "markers.sound_unavailable", "Marker sound unavailable for {0}. Choose its sound tag again to retry" },
        { "markers.save_pending", "Markers will be stored when you save this game" },
        { "markers.save_failed", "Markers could not be saved. Changes apply only to this session" },
        { "markers.load_failed", "Saved markers could not be read" },
        { "sonar.category.allies", "Allies" },
        { "sonar.category.neutrals", "Neutrals" },
        { "sonar.category.hostiles", "Hostiles" },
        { "sonar.category.buildings", "Buildings" },
        { "sonar.category.navigation", "Navigation structures" },
        { "sonar.category.environmental", "Environmental objects" },
        { "sonar.category.interactables", "Interactable objects" },
        { "sonar.category.resources", "Resources" },
        { "sonar.category.containers", "Containers" },
        { "sonar.category.trading", "Trading objects" },
        { "sonar.category.stationary_weapons", "Stationary weapons" },
        { "sonar.category.items", "Pickup items" },
        { "sonar.category.misc", "Misc" },
        { "sonar.count.misc_one", "{0} miscellaneous object" },
        { "sonar.count.misc_many", "{0} miscellaneous objects" },
        { "sonar.partial", "Partial list: more objects may be present" },
        { "explorer.nearby_partial", "Nearby staircase information is incomplete" },
        { "sonar.category.towns", "Settlements" },
        { "sonar.settings_guide", "Sonar settings, {0} categories. Up and down browse. Space or {1} toggles details. Checked categories read object names in the view; unchecked categories read counts. {2} closes" },
        { "sonar.settings_state", "{0}, checkbox, {1}" },
        { "sonar.settings_checked", "checked, names" },
        { "sonar.settings_unchecked", "unchecked, count only" },
        { "sonar.settings_closed", "Sonar settings closed" },
        { "sonar.settings_unavailable", "Sonar settings unavailable" },
        { "sonar.settings_save_failed", "Could not save these settings. They apply for this session only" },
        { "settings.title", "Walking Through the Black settings" },
        { "settings.guide.categories", "Walking Through the Black settings, {0} categories. Up and down browse. Enter opens a category. Save and close writes every change. Backspace discards and closes" },
        { "settings.guide.category", "{0}, {1} settings. Up and down browse. Left and right adjust. Enter toggles checkboxes, edits text or previews live audio. D gives limits and application. Backspace returns to categories" },
        { "settings.category.general", "General, interface and timing" },
        { "settings.category.sonar", "Sonar" },
        { "settings.category.classification", "Sonar classification lists" },
        { "settings.category.audio", "Positional and regional audio" },
        { "settings.category.building", "Construction" },
        { "settings.category.speech", "Speech, journal and environment" },
        { "settings.category.hostile", "Hostile radar" },
        { "settings.category.combat", "Casualty radar: dead and unconscious" },
        { "settings.category.fighting", "Fighting radar" },
        { "settings.radar.radius_metres", "Detection radius" },
        { "settings.radar.group_metres", "Group radius" },
        { "settings.radar.near_metres", "Near sound boundary" },
        { "settings.radar.near_ms", "Near sound interval" },
        { "settings.radar.far_ms", "Far sound interval" },
        { "settings.radar.stagger_ms", "Minimum separation between sounds" },
        { "settings.radar.scan_seconds", "Scan interval" },
        { "settings.radar.panning_strength", "Stereo panning strength" },
        { "settings.radar.pitch_scale", "Base pitch" },
        { "settings.radar.pitch_distance_metres", "Pitch distance" },
        { "settings.radar.fade_metres", "Fade distance" },
        { "settings.radar.other_floor_lowpass_hz", "Other-floor low-pass cutoff" },
        { "settings.category.neutral", "Neutral radar" },
        { "settings.category.animal", "Animal radar" },
        { "settings.category.ally", "Allied radar" },
        { "settings.category.explorer", "World explorer" },
        { "settings.category.movement", "Movement" },
        { "settings.category.camera", "Camera" },
        { "settings.categories.back", "Back to categories" },
        { "settings.on", "on" },
        { "settings.off", "off" },
        { "settings.restart", "Applies after restarting Kenshi" },
        { "settings.applies.live", "Applies immediately" },
        { "settings.saved.restart", "Settings saved. Some changes apply after restarting Kenshi" },
        { "settings.relationship.invalid", "These values conflict. View bands must increase, the hostile medium distance cannot be below near distance, and maximum camera zoom cannot be below minimum zoom" },
        { "settings.text", "{0}, editable text. Enter starts editing" },
        { "settings.checkbox", "{0}, checkbox. Enter toggles" },
        { "settings.edit.started", "Editing {0}. The current text is selected: {1}. Type a replacement or paste it. Enter confirms; Escape cancels" },
        { "settings.edit.cancelled", "Editing cancelled. {0}: {1}" },
        { "settings.escape", "Mod settings. Backspace goes back; Control comma closes without saving" },
        { "settings.edit.changed", "Text: {0}" },
        { "settings.edit.finished", "Finished editing {0}: {1}" },
        { "settings.description", "{0}. CFG name {1}. {2}" },
        { "settings.range", "Minimum {0}, maximum {1}" },
        { "settings.value_plain", "{0}" },
        { "settings.value_seconds", "{0} seconds" },
        { "settings.value_degrees", "{0} degrees" },
        { "settings.value_hertz", "{0} hertz" },
        { "settings.value_entries", "{0} entries" },
        { "settings.value_text_entries", "text with {0} entries" },
        { "settings.guide", "Walking Through the Black settings. Positional audio, 8 settings. Up and down browse. Left and right adjust. Enter previews the current values. D explains a setting. Start preview repeats near and far examples. Save and close applies the changes. Backspace discards them" },
        { "settings.row", "{0}: {1}" },
        { "settings.slider", "{0}, adjustable" },
        { "settings.value_percent", "{0} percent" },
        { "settings.value_multiplier", "{0} times" },
        { "settings.value_metres", "{0} metres" },
        { "settings.value_ms", "{0} milliseconds" },
        { "settings.audio.panning", "Stereo panning strength" },
        { "settings.audio.pitch_scale", "Base pitch" },
        { "settings.audio.pitch_distance", "Pitch distance" },
        { "settings.audio.fade_distance", "Fade distance" },
        { "settings.audio.near_distance", "Near sound boundary" },
        { "settings.audio.near_interval", "Near sound interval" },
        { "settings.audio.far_interval", "Far sound interval" },
        { "settings.audio.stagger", "Minimum separation between sounds" },
        { "settings.audio.panning.description", "Controls the left and right separation of positional sounds. Zero centres every sound. One uses the full stereo cue" },
        { "settings.audio.pitch_scale.description", "Changes the base playback pitch of positional sounds before their front and rear distance cue is added" },
        { "settings.audio.pitch_distance.description", "The forward or rear distance needed to change the pitch by one octave. A larger distance makes pitch changes gentler" },
        { "settings.audio.fade_distance.description", "Controls attenuation over distance. The sound reaches its quietest level at ten times this distance" },
        { "settings.audio.near_distance.description", "Chooses whether a positional sound uses the near or far repetition interval" },
        { "settings.audio.near_interval.description", "How long a nearby marker waits before repeating" },
        { "settings.audio.far_interval.description", "How long a distant marker waits before repeating" },
        { "settings.audio.stagger.description", "The minimum time between the starts of different positional sounds, preventing many groups from sounding together" },
        { "settings.preview.start", "Start continuous preview" },
        { "settings.preview.stop", "Stop continuous preview" },
        { "settings.preview.started", "Continuous preview started. Near sounds come from the front left and far sounds from the rear right" },
        { "settings.preview.stopped", "Continuous preview stopped" },
        { "settings.preview.failed", "The positional audio preview is unavailable" },
        { "settings.save", "Save and close" },
        { "settings.discard", "Discard changes and close" },
        { "settings.saved", "Settings saved and applied" },
        { "settings.discarded", "Changes discarded" },
        { "settings.closed", "Settings closed" },
        { "settings.save.failed", "The settings could not be saved. The menu remains open and the game settings were not changed" },
        { "settings.unavailable", "Walking Through the Black settings are unavailable" },
        { "explorer.view_named_count", "{0} {1}" },
        { "trade.opened", "Trading with {0}" },
        { "exchange.opening", "Opening exchange with {0}" },
        { "exchange.opened", "Exchanging items with {0}" },
        { "exchange.guide", "Up and down browse. Left and right switch their items and yours. {0} transfers one unit to the other character. {1} describes. {2} closes the exchange" },
        { "exchange.closed", "Exchange closed" },
        { "exchange.range", "Too far away to exchange items. Close this inventory and move the characters closer together" },
        { "loot.opening", "Opening loot: {0}" },
        { "order.resource_inventory", "Open inventory" },
        { "resource.opening", "Opening inventory: {0}" },
        { "resource.opened", "Inventory of {0}" },
        { "resource.target_list", "{0}, {1} item stacks" },
        { "resource.empty", "No items in this inventory" },
        { "resource.guide", "Up and down browse. Left and right switch the target and your inventory. {0} takes one unit from the target or deposits one unit from your main inventory. {1} describes. {2} closes" },
        { "resource.own_readonly", "Your inventory. Switch to the target to collect an item" },
        { "resource.deposited", "Placed one {0} in {1}, {2}" },
        { "resource.deposit_unconfirmed", "Could not confirm the deposit. Check the refreshed inventories" },
        { "resource.deposit_main_only", "Only items in your main inventory can be placed in the building" },
        { "resource.deposit_range", "Move closer to the building before placing an item" },
        { "resource.closed", "Building inventory closed" },
        { "resource.unavailable", "Building inventory unavailable" },
        { "resource.open_failed", "The building and character inventories did not open" },
        { "resource.bag_unavailable", "The backpack could not be opened" },
        { "resource.range", "Too far to collect. Close this inventory and use the explorer's ground cursor to move closer" },
        { "resource.gone", "The building is no longer available" },
        { "resource.selection_changed", "Selected character changed. Building inventory closed" },
        { "resource.busy", "A building inventory request is already active" },
        { "loot.opened", "Looting {0}" },
        { "loot.target_list", "{0}, {1} items to inspect" },
        { "loot.own_list", "{0}, {1} items carried" },
        { "loot.guide", "Up and down browse. Left and right switch their items and yours. {0} takes one unit from them. {1} describes. {2} closes looting" },
        { "loot.own_readonly", "Your items. Switch to their items to take something" },
        { "loot.closed", "Looting closed" },
        { "loot.taken", "Took one {0}. {1}" },
        { "loot.unconfirmed", "Could not confirm the pickup. Check the refreshed inventories" },
        { "loot.deposited", "Placed one {0} in {1}, {2}" },
        { "loot.deposit_unconfirmed", "Could not confirm the deposit. Check the refreshed inventories" },
        { "loot.deposit_main_only", "Only items in your main inventory can be placed in the building" },
        { "loot.deposit_range", "Move closer to the building before placing an item" },
        { "loot.unavailable", "Looting is unavailable" },
        { "loot.open_failed", "The loot inventories did not open" },
        { "loot.bag_unavailable", "The backpack could not be opened for looting" },
        { "loot.range", "Too far away to loot. Close this inventory and use the explorer's ground cursor to move closer" },
        { "loot.pickup_range", "Too far to take an item. Maximum {0} metres. Close this inventory and use the explorer's ground cursor to move closer" },
        { "loot.pickup_distance_unavailable", "Cannot check pickup distance. Nothing taken" },
        { "loot.gone", "The loot target is no longer available" },
        { "loot.selection_changed", "Selected character changed. Looting cancelled" },
        { "loot.awake", "The target is no longer down. Looting cancelled" },
        { "loot.busy", "A loot request is already active" },
        { "loot.container", "The game cannot transfer this non-empty container" },
        { "trade.buy_list", "Buy, {0} items" },
        { "trade.sell_list", "Sell, {0} items" },
        { "trade.balances", "You have {0} cats. {1} has {2} cats" },
        { "trade.guide", "Up and down browse items. Left and right switch buying and selling. {0} trades one unit. {1} describes. {2} closes trading" },
        { "trade.buy_one", "Buy one" },
        { "trade.sell_one", "Sell one" },
        { "trade.in_bag", "In backpack" },
        { "trade.price_unavailable", "Price unavailable" },
        { "trade.closed", "Trading closed" },
        { "trade.changed", "The item has changed. List refreshed" },
        { "trade.bought", "Bought one {0} for {1} cats" },
        { "trade.sold", "Sold one {0} for {1} cats" },
        { "trade.unconfirmed", "The game returned success, but the item and money changes could not be confirmed. Check the refreshed inventory and balances" },
        { "trade.unavailable", "Trading is unavailable" },
        { "trade.no_description", "No description available" },
        { "trade.range", "Too far away to trade" },
        { "trade.room", "No room in the receiving inventory" },
        { "trade.cash", "You cannot afford this item" },
        { "trade.shop_cash", "The trader cannot afford this item" },
        { "trade.wear", "This character cannot wear this item" },
        { "trade.incompatible", "The item is incompatible with the receiving inventory" },
        { "trade.locked", "This item is locked" },
        { "trade.thief", "Theft detected" },
        { "trade.stolen", "The trader detected the stolen item" },
        { "trade.mine", "The trader recognises this item as their own" },
        { "trade.conscious", "The target must be unconscious" },
        { "trade.smuggling", "This trader only accepts smuggled goods" },
        { "trade.illegal", "The trader rejects these illegal goods" },
        { "trade.uniforms", "The trader rejects this uniform" },
        { "trade.container", "Empty the container before selling it" },
        { "plugin.loaded",     "{0}, version {1}" },

        // Screens, by the name the mod gives them. Kenshi's main menu has no
        // title of its own on screen, so this one is ours to write.
        { "screen.mainmenu",   "Main menu" },
        { "screen.character",  "Character creation" },
        { "screen.character_file", "Character file" },

        // What kind of thing the cursor has landed on. The vocabulary is the
        // same closed list the offline UI map uses.
        { "role.button",       "button" },
        { "role.edit",         "edit box" },
        { "role.combo",        "combo box" },
        { "role.list",         "list" },
        { "role.table",        "table" },
        { "role.tabbar",       "tab bar" },
        { "role.tab",          "tab" },
        { "role.grid",         "item grid" },
        { "role.scrollarea",   "scroll area" },
        { "role.scrollbar",    "scroll bar" },
        { "role.slider",       "slider" },
        { "role.menuitem",     "menu item" },
        { "role.progress",     "progress bar" },

        // Empty, and deliberately so. Plain text is the default kind of thing
        // on a screen: naming it adds a word to every single line the player
        // hears -- "CHOOSE YOUR BEGINNING, text, 1 of 14" -- and tells them
        // nothing, because they can already tell text from a control by the
        // absence of a role. Screen readers make the same choice. A translation
        // that sets this to something non-empty gets it spoken again.
        { "role.text",         "" },

        { "role.image",        "image" },
        { "role.window",       "window" },
        { "role.panel",        "panel" },

        // Where the cursor is, and what is in its way.
        { "ui.position",       "{0} of {1}" },

        // Which panel of the screen the cursor is standing in. Said on arrival,
        // when the player jumps panel, and when they ask where they are --
        // never on an ordinary step, which stays inside one panel anyway.
        { "ui.section",        "section {0} of {1}" },
        { "ui.unavailable",    "unavailable" },
        { "ui.empty",          "Nothing to read on this screen" },
        { "ui.editing",        "Editing {0}. Press Tab to finish" },

        // Some Kenshi windows have no exit control at all -- advanced options
        // is a Window skinned without a close button, closed by clicking the
        // button that opened it. A sighted player can see that; this is how a
        // blind player is told. {0} is the key currently bound to going back.
        { "ui.back_hint",      "Press {0} to go back" },

        { "ui.option_position", "option {0} of {1}" },
        { "ui.no_selection",   "no selection" },

        // State which MyGUI conveys visually and never puts in the caption.
        { "state.checked",     "checked" },
        { "state.unchecked",   "unchecked" },
        { "state.selected",    "selected" },
        { "state.not_selected", "not selected" },

        // Icon-only controls in the new-game flow. The current value beside
        // each arrow is still read from MyGUI and appended at runtime.
        { "control.previous_beginning", "Previous beginning" },
        { "control.next_beginning",     "Next beginning" },
        { "control.previous_race",      "Previous race" },
        { "control.next_race",          "Next race" },
        { "control.previous_subrace",   "Previous subrace" },
        { "control.next_subrace",       "Next subrace" },
        { "control.previous_gender",    "Previous gender" },
        { "control.next_gender",        "Next gender" },
        { "control.previous_character", "Previous character" },
        { "control.next_character",     "Next character" },
        { "field.name",                 "Name" },
        { "character_file.files", "Files" },
        { "character_file.folder", "Current folder" },
        { "character_file.up", "Parent folder" },
        { "character_file.name", "File name" },
        { "character_file.empty", "No files or folders" },
        { "character_file.no_selection", "{0} entries, none selected" },

        // The in-game HUD is queried without focus. Game-owned values are
        // interpolated exactly as they are rendered; only this connective
        // wording belongs to the mod.
        { "hud.no_character",           "No player character selected" },
        { "hud.character_name",         "{0}" },
        { "hud.character_status",       "{0}. {1}" },
        { "hud.move_one",               "Going: {0} metre {1}" },
        { "hud.move_many",              "Going: {0} metres {1}" },
        { "hud.move_here",              "Going: here" },
        { "hud.health",                 "Health summary. {0}" },
        { "hud.health_partial",         "Some health values are unavailable" },
        { "hud.health_unavailable",     "Hunger and health are unavailable" },
        { "hud.time_unavailable",       "Day, time and money are unavailable" },
        { "game.paused",                "Paused" },
        { "game.unpaused",              "Unpaused" },
        { "game.speed_normal",          "Normal speed" },
        { "game.speed_fast",            "Fast speed" },
        { "game.speed_fastest",         "Fastest speed" },

        // The world sonar. The guide is item zero, and it counts the list --
        // which is also how the list names its current filter,
        // since "three allies" needs no label on top of it.
        { "sonar.count.ally",          "{0} ally" },
        { "sonar.count.allies",        "{0} allies" },
        { "sonar.count.building",      "{0} building" },
        { "sonar.count.buildings",     "{0} buildings" },
        { "sonar.count.navigation",    "{0} navigation structure" },
        { "sonar.count.navigations",   "{0} navigation structures" },
        { "sonar.count.environmental", "{0} environmental object" },
        { "sonar.count.environmentals", "{0} environmental objects" },
        { "sonar.count.interactable",  "{0} interactable object" },
        { "sonar.count.interactables", "{0} interactable objects" },
        { "sonar.count.resource",     "{0} resource" },
        { "sonar.count.resources",    "{0} resources" },
        { "sonar.count.container",     "{0} container" },
        { "sonar.count.containers",    "{0} containers" },
        { "sonar.count.trading",       "{0} trading object" },
        { "sonar.count.tradings",      "{0} trading objects" },
        { "sonar.count.stationary_weapon", "{0} stationary weapon" },
        { "sonar.count.stationary_weapons", "{0} stationary weapons" },
        { "sonar.count.item",          "{0} pickup item" },
        { "sonar.count.items",         "{0} pickup items" },
        { "sonar.count.hostile",       "{0} hostile" },
        { "sonar.count.hostiles",      "{0} hostiles" },
        { "sonar.count.neutral",       "{0} neutral" },
        { "sonar.count.neutrals",      "{0} neutrals" },
        { "sonar.count.dialogue",      "Dialogue available: {0}" },
        { "sonar.count.fallen",        "Fallen units, dead or unconscious: {0}" },
        { "sonar.count.fighting",      "Units in combat: {0}" },
        { "settings.sonar_double_tap_ms", "Sonar double-tap interval" },
        { "settings.sonar_location_before", "Speak location and access before the character" },
        { "sonar.location.roof",       "On the roof of {0}" },
        { "sonar.location.roof_unknown", "On a roof" },
        { "sonar.location.wall",       "On {0}" },
        { "sonar.location.wall_unknown", "On a wall" },
        { "sonar.location.inside",     "Inside {0}" },
        { "sonar.location.inside_unknown", "Indoors, building unknown" },
        { "sonar.location.outside",    "Outdoors" },
        { "sonar.access.public",       "Public access" },
        { "sonar.access.private",      "No public access" },
        { "sonar.door.open",           "Door open" },
        { "sonar.doors.open",          "An entrance is open" },
        { "sonar.door.closed",         "Door closed" },
        { "sonar.doors.closed",        "All entrances closed" },
        { "sonar.door.locked",         "Door closed and locked" },
        { "sonar.doors.locked",        "All entrances closed and locked" },
        { "sonar.door.closing",        "Door closing" },
        { "sonar.doors.closing",       "Entrances closing" },

        // Where the player is. Said before the totals, because every clock
        // position on the list is measured from the heading and there is no
        // other way to learn it without eyes. The eight points are spelt out
        // rather than abbreviated: a reader says "N" as a letter.
        { "sonar.facing",              "Camera facing {0}" },
        { "sonar.facing_unknown",      "Camera heading unavailable" },
        { "sonar.in_town",             "In {0}" },
        { "explorer.character_no_town", "Outside a settlement" },
        { "explorer.character_town_unavailable", "Settlement unavailable" },
        { "sonar.region",              "Region {0}" },
        { "sonar.biome",               "Biome {0}" },
        { "regions.biome_unknown",     "Biome unavailable" },
        { "regions.region_unknown",    "Region unavailable" },
        { "regions.guide",             "Regions adjacent to {0} at the explorer cursor. {1} regions. Up and down to browse, {2} to close. Directions point from the cursor towards the nearest shared border" },
        { "regions.sections",          "{0} to change section" },
        { "regions.row",               "{0} at {1}, approximately {2}" },
        { "regions.closed",            "Geography menu closed" },
        { "regions.empty",             "No adjacent regions found" },
        { "regions.partial",           "Partial list: some regional data is unavailable" },
        { "regions.unavailable",       "Adjacent regions unavailable at the explorer cursor" },
        { "settlements.guide",         "Discovered settlements. {0} settlements. Up and down to browse, {1} for the complete tooltip, {2} to close. Clock position, distance and sound are relative to the camera" },
        { "settlements.empty",         "No discovered settlements found" },
        { "settlements.unavailable",   "Discovered settlements unavailable" },
        { "settlements.tooltip_guide", "Complete tooltip for {0}. {1} rows. Up and down to browse, {2} to return to settlements" },
        { "settlements.tooltip_unavailable", "Settlement tooltip unavailable" },
        { "settlements.travel_guide",  "{0} to travel" },
        { "settlements.travel",        "Selected characters set off towards {0}" },
        { "settlements.travel_no_selection", "No player characters selected" },
        { "settlements.travel_unavailable", "Settlement travel unavailable" },
        { "sonar.floor",               "Floor {0}" },
        { "sonar.floor_below_ground",  "Basement level {0}" },
        // Only a row says this one. The guide line stays silent at ground
        // level; a row that has already said "two floors down" has to name
        // where down IS.
        { "sonar.floor_ground",        "Ground floor" },
        { "sonar.height_above_one",    "{0} metre above" },
        { "sonar.height_above_many",   "{0} metres above" },
        { "sonar.height_below_one",    "{0} metre below" },
        { "sonar.height_below_many",   "{0} metres below" },
        { "compass.north",             "north" },
        { "compass.northeast",         "north-east" },
        { "compass.east",              "east" },
        { "compass.southeast",         "south-east" },
        { "compass.south",             "south" },
        { "compass.southwest",         "south-west" },
        { "compass.west",              "west" },
        { "compass.northwest",         "north-west" },

        // How far up or down a row is. Ground level is silent.
        { "sonar.floors_up_one",       "{0} floor up" },
        { "sonar.floors_up_many",      "{0} floors up" },
        { "sonar.floors_down_one",     "{0} floor down" },
        { "sonar.floors_down_many",    "{0} floors down" },
        { "sonar.append",              "{0}. {1}" },
        { "sonar.clock",               "{0} o'clock" },
        { "sonar.distance_none",       "right beside you" },
        { "sonar.distance_one",        "{0} metre" },
        { "sonar.distance_many",       "{0} metres" },
        { "sonar.unnamed",             "unnamed object" },
        { "character.description",    "{0}, {1}" },
        { "character.description_state", "{0}, {1}, {2}" },
        { "character.ally",           "ally" },
        { "character.neutral",        "neutral" },
        { "character.hostile",        "hostile" },
        { "character.dead",           "dead" },
        { "character.unconscious",    "unconscious" },
        { "character.down",           "down" },
        { "character.faction",        "Faction: {0}" },
        { "character.activity",       "Activity: {0}" },
        { "world.door_open",           "door open, {0}" },
        { "world.stairs",              "stairs, {0}" },
        { "world.stairs_close",        "very close" },
        { "world.stairs_no_access",    "Stair access has not been located. Use the world explorer to choose a walking destination." },
        { "explorer.view_stair",       "{0} staircase" },
        { "explorer.view_stairs",      "{0} staircases" },
        { "world.door_closed",         "door closed, {0}" },
        { "world.door_opening",        "door opening, {0}" },
        { "world.door_closing",        "door closing, {0}" },
        { "world.door_broken",         "door broken, {0}" },
        { "world.door_unknown",        "door state unknown, {0}" },
        { "sonar.closed",              "Nearby objects closed" },
        { "sonar.unavailable",         "Nearby objects are unavailable" },
        { "sonar.live_gone",           "{0} is no longer in this sonar category. Choose another target" },
        { "sonar.live_needs_target",   "Choose a sonar target first" },
        { "sonar.live_empty",          "No sonar targets available" },
        { "sonar.live_no_other_categories", "No targets available in the other sonar categories" },
        { "sonar.type.character",      "character" },
        { "sonar.type.building",       "building" },
        { "sonar.type.item",           "item" },
        { "sonar.type.weapon",         "weapon" },
        { "sonar.type.crossbow",       "crossbow" },
        { "sonar.type.armour",         "armour" },
        { "sonar.type.container",      "container" },
        { "sonar.type.town",           "town" },
        { "sonar.type.location",       "location" },
        { "sonar.type.road",           "road" },
        { "sonar.type.nest",           "nest" },
        { "sonar.type.object",         "object" },

        // Giving an order from the list. The wording says who, where and what,
        // in that order, because who is selected is the one thing the player
        // cannot see and the one thing that changes what the order does.
        { "sonar.order_needs_row",     "Choose something on the list first" },
        { "default.requested", "{0} requested: {1}" },
        { "default.job_added", "Permanent job added, {0}: {1}" },
        { "default.unnamed", "Order {0} (name unavailable)" },
        { "default.no_order", "Kenshi issued no default order for {0}" },
        { "default.unavailable", "The default action for {0} is unavailable" },
        { "sonar.order_gone",          "{0} is no longer there" },
        { "sonar.order_move",          "{0} moves to {1}" },
        { "sonar.order_action",        "{0} moves to {1} and {2}" },
        { "sonar.order_action_anonymous", "Moving to {0} to {1}" },
        { "context.unavailable", "The native context menu has no available options for {0}" },
        { "context.disabled", "Unavailable" },
        { "context.requested", "Requested {0} for {1}" },
        { "sonar.actions_open",        "{0}. {1} orders" },
        { "sonar.actions_none",        "No orders available for {0}" },
        { "sonar.talk_unavailable",    "Talk to is no longer available for {0}" },
        { "screen.conversation",      "Conversation" },
        { "conversation.help",        "Choose a response" },
        { "conversation.waiting",     "Waiting for responses" },
        { "conversation.disabled",    "Unavailable" },
        { "conversation.chosen",      "Selected: {0}" },
        { "sonar.actions_closed",      "Orders for {0} closed" },
        { "sonar.actions_gone",        "That list is no longer there" },
        { "sonar.chance",              "{0} per cent" },

        // The orders the list can offer, and the one place in the mod where
        // wording of our own stands in for Kenshi's. Kenshi has these words
        // and will not render them without a mouse over the object, so there
        // is nothing on screen to read: this is the exception the convention
        // names, not a shortcut past it.
        { "order.move",                    "Go to" },
        { "order.follow",                  "Follow" },
        { "order.bodyguard",               "Bodyguard" },
        { "order.talk",                    "Talk to" },
        { "order.pick_up",                 "Pick up" },
        { "order.loot",                    "Loot" },
        { "order.shop",                    "Shop here" },
        { "order.attack",                  "Attack" },
        { "order.first_aid",               "First aid" },
        { "order.carry",                   "Carry" },
        { "order.put_down",                "Put down" },
        { "order.put_down_requested",      "{0}: put down {1} requested" },
        { "order.carry_changed",           "Carrying state changed. Reopen the actions menu" },
        { "order.disarm",                  "Take their weapons" },
        { "order.open_door",               "Open" },
        { "order.close_door",              "Close" },
        { "order.lock_door",               "Lock" },
        { "order.unlock_door",             "Unlock" },
        { "order.pick_lock",               "Pick the lock" },
        { "order.bash_door",               "Break down" },
        { "order.enter",                   "Go inside" },
        { "order.repair",                  "Repair" },
        { "order.dismantle",               "Dismantle" },
        { "order.dismantled",              "{0} has dismantled {1}." },
        { "order.knockout",                "Knock out quietly" },
        { "order.kidnap",                  "Kidnap" },
        { "order.use",                     "Use" },

        // The world explorer. It borrows the sonar's clock, distance and
        // floor wording on purpose -- the two are one vocabulary, and a player
        // should not have to learn a second one to use the cursor -- so what
        // is new here is only what the list never had to say.
        { "explorer.open",             "World explorer" },
        { "explorer.closed",           "World explorer closed" },
        { "explorer.unavailable",      "The world explorer is unavailable" },
        // Keep these short: neighbours and position share the same utterance.
        // Ground describes a detected surface, not a clear or reachable path.
        { "explorer.empty",            "Ground, level {0}" },
        { "explorer.empty_surface",    "{0}, level {1}" },
        { "explorer.unknown",          "Point unknown" },
        { "explorer.obscured",         "Obscured" },
        { "explorer.outside_view",     "Offscreen" },
        { "explorer.reading_unavailable", "Unavailable" },
        { "explorer.surface_unconfirmed", "Unconfirmed" },
        { "explorer.floor_unconfirmed", "Floor unconfirmed" },
        { "explorer.reading_disabled", "Detection off" },
        { "explorer.help_camera",      "Adjust the camera or return the cursor to your character" },
        { "explorer.help_floor",       "Check the selected floor or return the cursor to your character" },
        { "explorer.help_surface",     "Try a nearby point or adjust the camera" },
        { "explorer.help_repeat",      "Repeat the reading or try a nearby point" },
        { "explorer.help_disabled",    "Nearby objects can still be read; enable point detection in the configuration to restore the ray" },
        { "explorer.cursor_from_character", "Cursor: {0}" },
        { "direction.ahead",          "ahead" },
        { "direction.ahead_right",    "ahead right" },
        { "direction.right",          "right" },
        { "direction.behind_right",   "behind right" },
        { "direction.behind",         "behind" },
        { "direction.behind_left",    "behind left" },
        { "direction.left",           "left" },
        { "direction.ahead_left",     "ahead left" },
        { "direction.unknown",        "direction unavailable" },
        { "explorer.at_cursor",        "at cursor" },
        { "explorer.floor_unavailable", "Floor unavailable" },
        // The location key's answer when there is nothing to answer with.
        // A reading that knows no place simply says less; a key pressed to ask
        // where you are has to say something, because silence from a key is
        // indistinguishable from a key that never registered.
        { "explorer.location_unknown", "Can't tell where this is" },
        // Leaving a settlement, which needs saying as much as arriving at one
        // and cannot be said by falling silent: silence is what an unchanged
        // reading sounds like. It names the place being left rather than the
        // nothing being entered, because that is the half of the crossing the
        // player can act on.
        { "explorer.out_of_town",      "Out of {0}" },
        { "explorer.recentred",        "Back to {0}" },
        { "explorer.floor_ground",     "Ground floor" },
        { "explorer.view_very_near",   "Very near: {0}" },
        { "explorer.view_near",        "Near: {0}" },
        { "explorer.view_medium",      "Medium: {0}" },
        { "explorer.view_far",         "Far: {0}" },
        { "explorer.view_very_far",    "Very far: {0}" },
        { "explorer.view_left",        "left, {0}" },
        { "explorer.view_centre",      "centre, {0}" },
        { "explorer.view_right",       "right, {0}" },
        { "explorer.view_person",      "{0} person" },
        { "explorer.view_people",      "{0} people" },
        { "explorer.view_animal",      "{0} animal" },
        { "explorer.view_animals",     "{0} animals" },
        { "explorer.view_object",      "{0} object" },
        { "explorer.view_objects",     "{0} objects" },
        { "explorer.view_town",        "{0} settlement" },
        { "explorer.view_towns",       "{0} settlements" },
        { "explorer.view_list",        "{0}, {1}" },
        { "explorer.view_join",        "{0} and {1}" },
        { "explorer.view_separator",   "{0}; {1}" },
        { "explorer.view_partial",     "Partial count" },
        { "explorer.view_empty",       "Nothing detected" },
        { "explorer.view_unavailable", "The camera cannot be read" },
        { "explorer.order_point",      "{0} sets off towards {1}" },

        // Said as its own clause, never folded into the line above it. The
        // ray states what IS at the cursor because it touched it; this states
        // what is near the cursor, which is a weaker claim from a query that
        // ignores line of sight -- and the discarded proximity search proved
        // what happens when the two are spoken in the same breath.
        { "explorer.nearby",           "Nearby: {0}" },
        { "explorer.nearby_join",      "{0}, {1}" },
        { "explorer.items_empty",      "No cursor objects" },
        { "explorer.items_pending",    "Reading cursor" },
        { "explorer.item_gone",        "{0}, unavailable" },
        { "explorer.items_changed_character", "Move the cursor to refresh objects" },
        { "explorer.items_changed_camera", "The camera changed. Move the cursor to refresh objects" },

        // What the ground is made of, from Kenshi's own footstep classes --
        // the same reading that decides which sound a boot makes on it.
        //
        // Its own prefix and not the explorer's, because the surface under a
        // point belongs to the world rather than to the cursor that asked, and
        // the nearby list will want the same nine words the day it says what
        // somebody is standing on.
        //
        // Water is the reason these are worth saying out loud at all. The
        // other eight refine "open ground"; water contradicts it, and it is
        // the one surface where walking to the point named is a different kind
        // of decision.
        { "ground.sand",               "sand" },
        { "ground.grass",              "grass" },
        // Kenshi's own word for it, kept even though its world has no concrete
        // and the floor a player is standing on is almost always stone. The
        // enum is the measurement; "stone" would be our reading of it, and a
        // translator can make that call in their own file where it is visible
        // as a choice.
        { "ground.concrete",           "concrete" },
        { "ground.wood",               "wood" },
        { "ground.metal",              "metal" },
        { "ground.water",              "water" },
        { "ground.mud",                "mud" },
        { "ground.snow",               "snow" },
        { "ground.dirt",               "dirt" },

        // The camera. It borrows the compass points it is turned through, so
        // the heading it announces and the heading the sonar measures its
        // clock from are said in the same eight words -- which is the whole
        // reason the camera was given keys.
        //
        // The elevations are named and not numeric because degrees are exact
        // and mean nothing out loud, and because these five are the rungs the
        // elevation keys climb rather than an arbitrary angle.
        { "camera.facing",             "Camera facing {0}" },
        { "camera.facing_unknown",     "The camera heading is unavailable" },
        { "camera.angle",              "Camera {0}" },
        { "camera.elevation.level",    "level" },
        { "camera.elevation.low",      "low" },
        { "camera.elevation.oblique",  "oblique" },
        { "camera.elevation.high",     "high" },
        { "camera.elevation.overhead", "overhead" },
        { "camera.zoom_one",           "Camera {0} metre out" },
        { "camera.zoom_many",          "Camera {0} metres out" },
        { "camera.unavailable",        "The camera cannot be reached" },
        { "camera.following",          "Camera following {0}" },
        { "camera.free",               "Free camera" },
        { "camera.preset_unset",       "No camera preset on that key" },

        // Movement feedback remains available after either world list closes.
        // These are events, so they use the queued speech channel.
        { "movement.unreachable",      "No reachable route to {0}" },
        { "movement.arrived",          "{0} arrived at {1}" },
        { "movement.remaining_one",    "{0} metre left" },
        { "movement.remaining_many",   "{0} metres left" },
        { "movement.walk",             "Walk" },
        { "movement.jog",              "Jog" },
        { "movement.run",              "Run" },
        { "movement.grouped",          "Match squad speed" },
        { "behaviour.guide",           "Behaviour modes for {0}, 6 modes. Up and down to browse, {1} to toggle for the selection, {2} to close" },
        { "behaviour.state",           "{0}, {1}" },
        { "behaviour.on",              "on" },
        { "behaviour.off",             "off" },
        { "behaviour.passive",         "Passive" },
        { "behaviour.hold",            "Hold position" },
        { "behaviour.ranged",          "Ranged" },
        { "behaviour.block",           "Block" },
        { "behaviour.jobs",            "Jobs" },
        { "jobs.position", "{0} of {1}" },
        { "jobs.count", "Jobs: {0}" },
        { "jobs.empty", "No jobs" },
        { "jobs.off", "Off" },
        { "jobs.enabled", "Jobs on" },
        { "jobs.disabled", "Jobs off" },
        { "jobs.changed", "List changed" },
        { "jobs.unavailable", "Jobs unavailable" },
        { "jobs.closed", "Closed" },
        { "jobs.rejected", "No change" },
        { "jobs.removed", "Removed" },
        { "jobs.up", "Moved up" },
        { "jobs.down", "Moved down" },
        { "jobs.top", "Already at top" },
        { "jobs.bottom", "Already at bottom" },
        { "behaviour.taunt",           "Taunt" },
        { "behaviour.sneak",           "Sneak" },
        { "behaviour.unavailable",     "Control unavailable" },
        { "behaviour.closed",          "Behaviour modes closed" },
        { "stealth.hidden",            "{0}: unseen" },
        { "stealth.almost_seen",       "{0}: exposed" },
        { "stealth.seen",              "{0}: spotted" },
        { "stealth.off",               "{0}: sneak off" },
        { "stealth.unavailable",       "Stealth unknown" },
        { "stealth.dark",              "Dark" },
        { "stealth.dim",               "Dim" },
        { "stealth.light",             "Light" },
        { "stealth.light_unknown",     "Light unknown" },
        { "stealth.at",                "at {0}" },
        { "movement.blocked",          "{0}'s route to {1} is blocked" },
        { "movement.cancelled",        "Movement cancelled" },
        { "movement.locked_access",    "Movement cancelled. {0} cannot reach {1}: every entrance to {2} is locked" },
        { "movement.forced_door_stopped", "{0} stopped moving to {1}: continuing would force a locked door" },
        { "movement.unknown_actor",     "Character" },

        // Kenshi's own message log, said as it arrives and read back on
        // request. The speaker goes first because in a crowd it is the thing
        // that decides whether the rest matters, and the log is heard while
        // the player is doing something else.
        { "journal.line",              "{0}: {1}" },
        { "journal.append",            "{0}. {1}" },
        { "journal.count_one",         "Message log, {0} message" },
        { "journal.count_many",        "Message log, {0} messages" },
        { "journal.empty",             "The message log is empty" },
        { "journal.closed",            "Message log closed" },
        { "journal.unavailable",       "The message log is unavailable" },
        { "notices.guide",             "Notice history, {0} messages. Newest first. Up and down browse, Home returns to this guide, End goes to the oldest message. Backspace or {1} closes" },
        { "notices.empty",             "The notice history is empty" },
        { "notices.closed",            "Notice history closed" },
        { "notices.unavailable",       "The notice history is unavailable" },
        { "settings.notices_speak",    "Speak new screen and crime notices" },
        { "settings.notices_history",  "Notice history size" },
        { "settings.notices_repeat_ms", "Repeated screen notice interval" },
        { "settings.notices_ping_volume", "Notice ping volume" },

        // The character sheet. "append" is the same joiner the other lists
        // use, so a row, a count and a position are punctuated identically
        // wherever they are heard.
        { "sheet.append",              "{0}. {1}" },
        { "sheet.row",                 "{0}, {1}" },
        { "sheet.subject",             "{0}, average skill {1}" },
        { "sheet.group_attributes",    "Attributes" },
        { "sheet.group_weapons",       "Weapons" },
        { "sheet.group_combat",        "Combat" },
        { "sheet.group_ranged",        "Ranged" },
        { "sheet.group_thievery",      "Thievery" },
        { "sheet.group_athletics",     "Athletics" },
        { "sheet.group_sciences",      "Sciences" },
        { "sheet.group_trades",        "Trades" },
        { "sheet.group_derived",       "Modifiers" },
        { "sheet.group_current",       "Current attributes and encumbrance" },
        { "self.guide",                "Character actions for {0}, {1} actions" },
        { "self.controls",             "Up and down to browse, {0} to request the action for this character only, {1} for details, left and right to change section, {2} to close" },
        { "self.empty",                "No self actions are available in the character's current state" },
        { "self.unavailable",          "The character's native actions could not be read" },
        { "self.changed",              "The character or action has changed. Select the character and choose the action again" },
        { "self.requested",            "{0}: requested {1}" },
        { "self.first_aid",            "First aid" },
        { "self.first_aid.description", "Treat this character's organic wounds. Requires a first aid kit and the ability to use it" },
        { "self.repairs",              "Repairs" },
        { "self.repairs.description",  "Repair this character's robotic damage, including artificial limbs. Requires a skeleton repair kit; wear damage needs a repair bed" },
        { "self.splint",               "Splint injuries" },
        { "self.splint.description",   "Splint this character's injured limbs. Requires a splint kit; the improvement depends on the kit and medical skill" },
        { "self.pick_shackles",        "Pick the lock on my shackles" },
        { "self.pick_shackles.description", "Attempt to pick the lock on this character's equipped shackles. Kenshi checks the lock and lockpicking skill" },
        { "self.cut_shackles",         "Use tools on my shackles" },
        { "self.cut_shackles.description", "Attempt to cut this character's equipped shackles. Requires suitable tools, which the native task consumes" },
        { "self.break_shackles",       "Use strength on my shackles" },
        { "self.break_shackles.description", "Attempt to break this character's equipped shackles. Kenshi checks the strength required by the lock" },
        { "self.put_down",            "Put down" },
        { "self.put_down_person",     "Put down {0}" },
        { "self.put_down.description", "Put down the person this character is carrying. Other selected carriers keep their passengers" },
        { "self.stand_up",            "Stand up" },
        { "self.stand_up.description", "Ask this character to stand up from staying low, when the native context menu permits it" },
        { "self.escape",              "Escape from my cage" },
        { "self.escape.description",  "Ask this character to escape their current cage. Kenshi handles the lock and escape task; requesting it does not mean the character is already free" },
        { "sheet.modifiers_closed",    "Modifiers closed" },
        { "sheet.described",           "{0}. {1}" },
        { "sheet.no_description",      "No description" },
        { "sheet.no_derived",          "Kenshi is not showing any modifiers" },
        { "tooltip.guide",             "{0}. Tooltip, {1} parts. {2}" },
        { "tooltip.controls",          "{0} and {1}: browse. {2}: return" },
        { "tooltip.closed",            "Tooltip closed" },

        // The inventory. Section names are Kenshi's own internal identifiers,
        // so anything not listed here is spoken as the game spells it -- which
        // is a poor word but a true one, and better than inventing a slot the
        // game does not have.
        { "pack.append",               "{0}. {1}" },
        { "pack.subject",              "{0}, carrying {1}" },
        { "pack.join",                 "{0}, {1}" },
        { "pack.stack",                "{0} of them" },
        { "pack.weight",               "weighs {0}" },
        { "pack.weight_unavailable",   "Weight information unavailable" },
        { "pack.equipped",             "equipped" },
        { "pack.unnamed",              "Unnamed item" },
        { "pack.section_unnamed",      "Unnamed slot" },
        { "pack.count_none",           "{0}, empty" },
        { "pack.count_one",            "{0}, {1} item" },
        { "pack.count_many",           "{0}, {1} items" },
        { "pack.closed",               "Inventory closed" },
        { "pack.contents",             "{0}, contents, {1}" },
        { "pack.actions",              "Actions for {0}. Choose an action" },
        { "pack.select_item",          "Select an item first" },
        { "pack.changed",              "The item or character has changed. Reopen the inventory" },
        { "pack.unequip_to",           "Unequip to {0}" },
        { "pack.move_to",              "Move to {0}" },
        { "pack.equip_to",             "Equip in {0}" },
        { "pack.equipped_to",          "Equipped {0} in {1}" },
        { "pack.slot_occupied",        "That equipment slot is occupied. Unequip its item first" },
        { "pack.equip_stack",          "Only a single item can be equipped at a time" },
        { "pack.drop",                 "Drop on the ground, whole stack" },
        { "pack.locked",               "Use the game's unlock orders to remove shackles" },
        { "pack.no_room",              "The item does not fit there" },
        { "pack.dropped",              "Dropped {0}" },
        { "pack.unconfirmed",          "Could not confirm dropping {0}. Check your inventory and sonar" },
        { "pack.partial",              "Moved {0} to {1}. The rest stays in the original slot" },
        { "pack.moved",                "Moved {0} to {1}" },
        { "pack.unavailable",          "The inventory is unavailable" },

        // The ten slots Kenshi reported for a human character, by the
        // identifiers it uses for them. A slot not listed here is spoken as
        // the game spells it, which is a poor word but a true one.
        { "pack.section.main",         "Inventory" },
        { "pack.section.hip",          "Weapon" },
        { "pack.section.back",         "Back" },
        { "pack.section.head",         "Head" },
        { "pack.section.shirt",        "Shirt" },
        { "pack.section.armour",       "Armour" },
        { "pack.section.legs",         "Legs" },
        { "pack.section.boots",        "Boots" },
        { "pack.section.belt",         "Belt" },
        { "pack.section.backpack_attach", "Backpack" },
        { "sheet.count_one",           "{0}, {1} entry" },
        { "sheet.count_many",          "{0}, {1} entries" },
        { "sheet.closed",              "Character sheet closed" },
        { "sheet.unavailable",         "The character sheet is unavailable" },

        // Stat names, and every one of them is a FALLBACK. Kenshi is asked
        // first and answers in whatever language it is running in; these are
        // only reached when it answers with nothing, and the log says when
        // that happened. They are the game's own enumerators tidied up rather
        // than names invented here, so a wrong one can be traced back.
        { "stat.strength",             "Strength" },
        { "stat.toughness",            "Toughness" },
        { "stat.dexterity",            "Dexterity" },
        { "stat.perception",           "Perception" },
        { "stat.melee_attack",         "Melee attack" },
        { "stat.melee_defence",        "Melee defence" },
        { "stat.dodge",                "Dodge" },
        { "stat.martialarts",          "Martial arts" },
        { "stat.katanas",              "Katanas" },
        { "stat.sabres",               "Sabres" },
        { "stat.hackers",              "Hackers" },
        { "stat.heavyweapons",         "Heavy weapons" },
        { "stat.blunt",                "Blunt" },
        { "stat.polearms",             "Polearms" },
        { "stat.crossbows",            "Crossbows" },
        { "stat.turrets",              "Turrets" },
        { "stat.friendly_fire",        "Precision shooting" },
        { "stat.assassination",        "Assassination" },
        { "stat.stealth",              "Stealth" },
        { "stat.thieving",             "Thievery" },
        { "stat.lockpicking",          "Lockpicking" },
        { "stat.athletics",            "Athletics" },
        { "stat.swimming",             "Swimming" },
        { "stat.labouring",            "Labouring" },
        { "stat.farming",              "Farming" },
        { "stat.cooking",              "Cooking" },
        { "stat.science",              "Science" },
        { "stat.engineering",          "Engineer" },
        { "stat.robotics",             "Robotics" },
        { "stat.smithing_weapon",      "Weapon smith" },
        { "stat.smithing_armour",      "Armour smith" },
        { "stat.smithing_bow",         "Crossbow smith" },
        { "stat.medic",                "Field medic" },

        // The watcher. Everything here is spoken on the queued channel and is
        // also written into the journal history, so the wording has to work
        // twice: once arriving in the middle of something else, and once being
        // read back in a list of its neighbours. That is why every line names
        // the person first -- in a squad, who it happened to is what decides
        // whether the rest of the sentence matters.
        { "watch.goal",                "{0}: {1}" },
        { "hostile_watch.on",          "Enemy watcher on" },
        { "hostile_watch.off",         "Enemy watcher off" },
        { "hostile_watch.empty",       "No enemies detected on your floor" },
        { "hostile_watch.partial_empty", "Partial scan. No enemies detected on your floor in the returned results" },
        { "hostile_watch.unavailable", "Enemy scan unavailable" },
        { "hostile_watch.audio_failed", "Enemy alert sound unavailable. Press the scan key to retry" },
        { "hostile_watch.save_failed", "Enemy watcher preference could not be saved" },
        { "hostile_watch.named_count", "{0} {1}" },
        { "hostile_watch.list",        "{0}, {1}" },
        { "hostile_watch.partial",     "Partial scan. {0}" },
        { "neutral_watch.on",          "Neutral radar on" },
        { "neutral_watch.off",         "Neutral radar off" },
        { "neutral_watch.empty",       "No neutral units detected on your floor" },
        { "neutral_watch.partial_empty", "Partial scan. No neutral units detected on your floor in the returned results" },
        { "neutral_watch.unavailable", "Neutral scan unavailable" },
        { "neutral_watch.audio_failed", "Neutral radar sound unavailable. Press the scan key to retry" },
        { "neutral_watch.save_failed", "Neutral radar preference could not be saved" },
        { "neutral_watch.named_count", "{0} {1}" },
        { "neutral_watch.list",        "{0}, {1}" },
        { "neutral_watch.partial",     "Partial scan. {0}" },
        { "animal_watch.on",           "Animal radar on" },
        { "animal_watch.off",          "Animal radar off" },
        { "animal_watch.empty",        "No animals detected on your floor" },
        { "animal_watch.partial_empty", "Partial scan. No animals detected on your floor in the returned results" },
        { "animal_watch.unavailable",  "Animal scan unavailable" },
        { "animal_watch.audio_failed", "Animal radar sound unavailable. Press the scan key to retry" },
        { "animal_watch.save_failed",  "Animal radar preference could not be saved" },
        { "animal_watch.named_count",  "{0} {1}" },
        { "animal_watch.list",         "{0}, {1}" },
        { "animal_watch.partial",      "Partial scan. {0}" },
        { "ally_watch.on",             "Allied-character radar on" },
        { "ally_watch.off",            "Allied-character radar off" },
        { "ally_watch.empty",          "No allied characters detected on your floor" },
        { "ally_watch.partial_empty",  "Partial scan. No allied characters detected on your floor in the returned results" },
        { "ally_watch.unavailable",    "Allied-character scan unavailable" },
        { "ally_watch.audio_failed",   "Allied-character radar sound unavailable. Press the scan key to retry" },
        { "ally_watch.save_failed",    "Allied-character radar preference could not be saved" },
        { "ally_watch.named_count",    "{0} {1}" },
        { "ally_watch.list",           "{0}, {1}" },
        { "ally_watch.partial",        "Partial scan. {0}" },
        { "combat_watch.on",          "Casualty radar on" },
        { "combat_watch.off",         "Casualty radar off" },
        { "combat_watch.empty",       "No dead, unconscious or dying units detected on your floor" },
        { "combat_watch.partial_empty", "Partial scan. No dead, unconscious or dying units detected on your floor in the returned results" },
        { "combat_fighting.empty",    "No fighting units detected on your floor" },
        { "combat_fighting.partial_empty", "Partial scan. No fighting units detected on your floor in the returned results" },
        { "combat_fighting.on",       "Fighting radar on" },
        { "combat_fighting.off",      "Fighting radar off" },
        { "combat_fighting.audio_failed", "Fighting radar sound unavailable. Press the scan key to retry" },
        { "combat_fighting.unavailable", "Fighting scan unavailable" },
        { "combat_fighting.save_failed", "Fighting radar preference could not be saved" },
        { "combat_watch.unavailable", "Casualty scan unavailable" },
        { "combat_watch.audio_failed", "Casualty radar sound unavailable. Press the scan key to retry" },
        { "combat_watch.save_failed", "Casualty radar preference could not be saved" },
        { "combat_watch.named_count", "{0} {1}, {2}" },
        { "combat_watch.list",        "{0}; {1}" },
        { "combat_watch.partial",     "Partial scan. {0}" },
        { "watch.combat_entered",      "{0} is in combat" },
        { "watch.combat_left",         "{0} is out of combat" },
        { "watch.unconscious",         "{0} is unconscious" },
        { "watch.recovered",           "{0} is conscious again" },
        { "watch.down",                "{0} is down" },
        { "watch.up",                  "{0} is back on their feet" },
        { "watch.dying",               "{0} is dying" },
        { "watch.bloodloss",           "{0} is bleeding badly" },
        { "watch.hungry",              "{0} is starving" },
        { "watch.fed",                 "{0} is no longer starving" },
        { "watch.crippled",            "{0} is crippled" },
        { "watch.died",                "{0} has died" },
        { "watch.blood",               "{0} at {1} per cent blood" },
        { "watch.hostile_one",         "1 hostile approaching" },
        { "watch.hostile_many",        "{0} hostiles approaching" },

        // Said after a burst that did not fit in the frame's speech budget.
        // Not politeness: without it, an event held back is indistinguishable
        // from an event that never happened.
        { "watch.more_one",            "1 more alert was not spoken" },
        { "watch.more_many",           "{0} more alerts were not spoken" }
    };

    KeyValues::Map g_overrides;
    bool g_hasOverrides = false;

    const char* EnglishFor(const char* key)
    {
        for (size_t i = 0; i < sizeof(kEnglish) / sizeof(kEnglish[0]); ++i)
        {
            if (std::strcmp(kEnglish[i].key, key) == 0)
            {
                return kEnglish[i].english;
            }
        }
        return NULL;
    }

    // Every occurrence, not just the first: a translation is free to repeat a
    // placeholder, and word order is exactly what a translator needs to move.
    // The search resumes past the inserted text, so a value that itself
    // contains "{0}" cannot loop.
    void Substitute(std::string& text, const char* placeholder, const std::string& value)
    {
        const size_t width = std::strlen(placeholder);
        std::string::size_type at = text.find(placeholder);
        while (at != std::string::npos)
        {
            text.replace(at, width, value);
            at = text.find(placeholder, at + value.size());
        }
    }
}

namespace L10n
{
    void Init(const std::wstring& folder, const std::string& languageCode)
    {
        g_overrides.clear();
        g_hasOverrides = false;

        if (folder.empty() || languageCode.empty() || languageCode == "en")
        {
            return;
        }

        try
        {
            const std::wstring path =
                folder + L"\\lang\\" + Text::ToWide(languageCode) + L".lang";

            if (!KeyValues::Read(path, g_overrides))
            {
                Log::Write("L10n: no translation for '" + languageCode + "'; speaking English.");
                g_overrides.clear();
                return;
            }

            g_hasOverrides = !g_overrides.empty();
            Log::Write("L10n: loaded " + Text::Number(g_overrides.size()) +
                       " strings for '" + languageCode + "'.");
        }
        catch (...)
        {
            g_overrides.clear();
            g_hasOverrides = false;
            Log::Write("L10n: could not load '" + languageCode + "'; speaking English.");
        }
    }

    std::string T(const char* key)
    {
        if (key == NULL || *key == '\0')
        {
            return std::string();
        }
        try
        {
            if (g_hasOverrides)
            {
                const KeyValues::Map::const_iterator found = g_overrides.find(key);
                // An empty value means the translator left the line blank. That
                // is a missing translation, not a request for silence.
                if (found != g_overrides.end() && !found->second.empty())
                {
                    return found->second;
                }
            }

            const char* english = EnglishFor(key);
            return english != NULL ? std::string(english) : std::string(key);
        }
        catch (...)
        {
            return std::string(key);
        }
    }

    std::string Format(const char* key, const std::string& first)
    {
        try
        {
            std::string text = T(key);
            Substitute(text, "{0}", first);
            return text;
        }
        catch (...)
        {
            return first;
        }
    }

    std::string Format(const char* key, const std::string& first, const std::string& second)
    {
        try
        {
            std::string text = T(key);
            Substitute(text, "{0}", first);
            Substitute(text, "{1}", second);
            return text;
        }
        catch (...)
        {
            return first + " " + second;
        }
    }

    std::string Format(const char* key, const std::string& first,
                       const std::string& second, const std::string& third)
    {
        try
        {
            std::string text = T(key);
            Substitute(text, "{0}", first);
            Substitute(text, "{1}", second);
            Substitute(text, "{2}", third);
            return text;
        }
        catch (...)
        {
            return first + " " + second + " " + third;
        }
    }
}
