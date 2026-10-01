// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "SettingsCatalog.h"

namespace
{
    using namespace SettingsCatalog;
#define B(key, cat) { key, cat, Boolean, Plain, 0, 1, 1, false }
#define BL(key, cat) { key, cat, Boolean, Plain, 0, 1, 1, true }
#define I(key, cat, unit, low, high, step) { key, cat, Integer, unit, low, high, step, false }
#define R(key, cat, unit, low, high, step, live) { key, cat, Decimal, unit, low, high, step, live }
#define T(key, cat) { key, cat, Text, Plain, 0, 0, 0, false }

    const Spec kSpecs[] = {
        T("language", "general"),
        I("announce_delay_ms", "general", Milliseconds, 0, 60000, 250),
        I("dedupe_ms", "general", Milliseconds, 0, 5000, 25),
        I("speech_queue_max", "general", Entries, 1, 1024, 1),
        B("log_screens", "general"),
        I("section_panel_percent", "general", Percent, 1, 100, 1),
        I("pause_settle_ms", "general", Milliseconds, 0, 5000, 50),
        I("loot_wait_ms", "general", Milliseconds, 250, 15000, 250),
        I("loot_pickup_metres", "general", Metres, 1, 1000, 1),
        I("sneak_status_settle_ms", "general", Milliseconds, 0, 5000, 50),

        I("sonar_radius_metres", "sonar", Metres, 1, 1000, 5),
        I("sonar_max_results", "sonar", Entries, 1, 1000, 10),
        I("sonar_double_tap_ms", "sonar", Milliseconds, 100, 1500, 50),
        BL("sonar_location_before", "sonar"),
        I("sonar_misc_max_results", "sonar", Entries, 1, 500, 10),
        I("sonar_units_per_metre", "sonar", Plain, 1, 1000, 1),
        I("sonar_north_offset_degrees", "sonar", Degrees, 0, 359, 1),
        B("sonar_buildings_interactable_only", "sonar"),
        B("sonar_probe_all_orders", "sonar"),
        I("stair_owner_radius_metres", "sonar", Metres, 1, 1000, 5),

        T("sonar_navigation_structures", "classification"),
        T("sonar_environmental_objects", "classification"),
        T("sonar_interactable_objects", "classification"),
        T("sonar_containers", "classification"),
        T("sonar_trading", "classification"),
        T("sonar_stationary_weapons", "classification"),
        T("sonar_buildings", "classification"),
        T("sonar_misc", "classification"),
        T("stair_models", "classification"),
        T("sonar_excluded_buildings", "classification"),

        R("marker_panning_strength", "audio", Percent, 0, 1, 0.1, true),
        R("marker_pitch_scale", "audio", Multiplier, 0.5, 2, 0.1, true),
        I("marker_pitch_distance_metres", "audio", Metres, 1, 10000, 25),
        I("marker_fade_metres", "audio", Metres, 1, 10000, 10),
        I("marker_near_metres", "audio", Metres, 1, 10000, 25),
        I("marker_near_ms", "audio", Milliseconds, 100, 60000, 250),
        I("marker_far_ms", "audio", Milliseconds, 100, 60000, 250),
        I("marker_stagger_ms", "audio", Milliseconds, 1, 10000, 100),
        I("region_pitch_distance_metres", "audio", Metres, 1, 100000, 100),
        I("region_fade_metres", "audio", Metres, 1, 100000, 100),
        I("radar_other_floor_lowpass_hz", "audio", Hertz, 20, 20000, 100),
        I("marker_selection_other_floor_lowpass_hz", "audio", Hertz, 20, 20000, 100),

        I("build_step_metres", "building", Metres, 1, 10, 1),
        I("build_wait_ms", "building", Milliseconds, 250, 10000, 250),
        I("build_nearby_radius_metres", "building", Metres, 1, 100, 1),
        I("build_nearby_max", "building", Entries, 1, 50, 1),
        R("build_rotation_degrees", "building", Degrees, 1, 90, 1, false),
        R("build_height_step", "building", Metres, 0.01, 1, 0.01, false),
        R("build_tilt_degrees", "building", Degrees, 0.1, 15, 0.1, false),

        B("sheet_show_window", "speech"),
        B("journal_speak", "speech"),
        I("journal_history", "speech", Entries, 1, 1000, 10),
        B("notices_speak", "speech"),
        I("notices_history", "speech", Entries, 1, 1000, 10),
        I("notices_repeat_ms", "speech", Milliseconds, 0, 60000, 250),
        I("notices_ping_volume", "speech", Percent, 0, 100, 10),
        B("watch_speak", "speech"),
        B("time_speak", "speech"),
        B("weather_speak", "speech"),
        I("environment_poll_ms", "speech", Milliseconds, 100, 5000, 100),
        I("weather_settle_ms", "speech", Milliseconds, 0, 10000, 100),
        I("watch_settle_ms", "speech", Milliseconds, 0, 10000, 100),
        I("watch_max_spoken", "speech", Entries, 1, 20, 1),
        I("watch_scan_seconds", "speech", Seconds, 1, 60, 1),
        T("watch_blood_percents", "speech"),
        I("watch_vitals_log_seconds", "speech", Seconds, 0, 3600, 5),

        I("hostile_watch_radius_metres", "hostile", Metres, 1, 1000, 5),
        I("hostile_watch_group_metres", "hostile", Metres, 1, 1000, 5),
        I("hostile_watch_near_metres", "hostile", Metres, 1, 1000, 5),
        I("hostile_watch_medium_metres", "hostile", Metres, 1, 1000, 5),
        I("hostile_watch_stagger_ms", "hostile", Milliseconds, 1, 10000, 100),

        I("combat_watch_radius_metres", "combat", Metres, 1, 1000, 5),
        I("combat_watch_group_metres", "combat", Metres, 1, 1000, 5),
        I("combat_watch_near_metres", "combat", Metres, 1, 10000, 5),
        I("combat_watch_near_ms", "combat", Milliseconds, 100, 60000, 250),
        I("combat_watch_far_ms", "combat", Milliseconds, 100, 60000, 250),
        I("combat_watch_stagger_ms", "combat", Milliseconds, 1, 10000, 100),
        I("combat_watch_scan_seconds", "combat", Seconds, 1, 60, 1),
        R("combat_watch_panning_strength", "combat", Percent, 0, 1, 0.05, false),
        R("combat_watch_pitch_scale", "combat", Multiplier, 0.5, 2, 0.05, false),
        I("combat_watch_pitch_distance_metres", "combat", Metres, 1, 10000, 10),
        I("combat_watch_fade_metres", "combat", Metres, 1, 10000, 10),
        I("combat_watch_other_floor_lowpass_hz", "combat", Hertz, 20, 20000, 100),

        I("combat_fighting_radius_metres", "fighting", Metres, 1, 1000, 5),
        I("combat_fighting_group_metres", "fighting", Metres, 1, 1000, 5),
        I("combat_fighting_near_metres", "fighting", Metres, 1, 10000, 5),
        I("combat_fighting_near_ms", "fighting", Milliseconds, 100, 60000, 250),
        I("combat_fighting_far_ms", "fighting", Milliseconds, 100, 60000, 250),
        I("combat_fighting_stagger_ms", "fighting", Milliseconds, 1, 10000, 100),
        I("combat_fighting_scan_seconds", "fighting", Seconds, 1, 60, 1),
        R("combat_fighting_panning_strength", "fighting", Percent, 0, 1, 0.05, false),
        R("combat_fighting_pitch_scale", "fighting", Multiplier, 0.5, 2, 0.05, false),
        I("combat_fighting_pitch_distance_metres", "fighting", Metres, 1, 10000, 10),
        I("combat_fighting_fade_metres", "fighting", Metres, 1, 10000, 10),
        I("combat_fighting_other_floor_lowpass_hz", "fighting", Hertz, 20, 20000, 100),

        I("neutral_watch_radius_metres", "neutral", Metres, 1, 1000, 5),
        I("neutral_watch_group_metres", "neutral", Metres, 1, 1000, 5),
        I("neutral_watch_stagger_ms", "neutral", Milliseconds, 1, 10000, 100),
        I("neutral_watch_scan_seconds", "neutral", Seconds, 1, 60, 1),
        I("animal_watch_radius_metres", "animal", Metres, 1, 1000, 5),
        I("animal_watch_group_metres", "animal", Metres, 1, 1000, 5),
        I("animal_watch_stagger_ms", "animal", Milliseconds, 1, 10000, 100),
        I("animal_watch_scan_seconds", "animal", Seconds, 1, 60, 1),
        I("ally_watch_radius_metres", "ally", Metres, 1, 1000, 5),
        I("ally_watch_group_metres", "ally", Metres, 1, 1000, 5),
        I("ally_watch_stagger_ms", "ally", Milliseconds, 1, 10000, 100),
        I("ally_watch_scan_seconds", "ally", Seconds, 1, 60, 1),

        I("explorer_step_metres", "explorer", Metres, 1, 500, 1),
        I("explorer_long_step_metres", "explorer", Metres, 1, 1000, 5),
        I("explorer_view_max", "explorer", Entries, 1, 100, 1),
        I("explorer_view_very_near_metres", "explorer", Metres, 0, 20000, 5),
        I("explorer_view_near_metres", "explorer", Metres, 1, 20000, 5),
        I("explorer_view_medium_metres", "explorer", Metres, 1, 20000, 25),
        I("explorer_view_far_metres", "explorer", Metres, 1, 20000, 25),
        I("explorer_landmark_radius_metres", "explorer", Metres, 0, 20000, 100),
        I("explorer_landmark_max", "explorer", Entries, 1, 20, 1),
        I("explorer_focus_tolerance_metres", "explorer", Metres, 1, 50, 1),
        B("explorer_mouse_pointer", "explorer"),
        I("explorer_nearby_radius_metres", "explorer", Metres, 0, 20, 1),
        I("explorer_nearby_height_metres", "explorer", Metres, 0, 20, 1),
        I("explorer_nearby_max", "explorer", Entries, 0, 20, 1),
        B("explorer_repeat_location", "explorer"),
        I("explorer_town_borders_percent", "explorer", Percent, 1, 400, 5),
        B("movement_check_path", "movement"),
        I("movement_arrival_metres", "movement", Metres, 1, 20, 1),
        I("movement_failure_seconds", "movement", Seconds, 1, 60, 1),

        T("camera_presets", "camera"),
        I("camera_fine_yaw_degrees", "camera", Degrees, 1, 45, 1),
        I("camera_fine_pitch_degrees", "camera", Degrees, 1, 45, 1),
        I("camera_zoom_min_metres", "camera", Metres, 1, 500, 1),
        I("camera_zoom_max_metres", "camera", Metres, 1, 1000, 5)
    };

#undef B
#undef BL
#undef I
#undef R
#undef T
}

namespace SettingsCatalog
{
    const Spec* All(size_t& count)
    {
        count = sizeof(kSpecs) / sizeof(kSpecs[0]);
        return kSpecs;
    }
}
