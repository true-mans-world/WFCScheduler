#pragma once

#include "wfc_schedule_grid.h"
#include "../wfc_scheduler_database.h"

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot {

class WFCScheduler : public Object {
    GDCLASS(WFCScheduler, Object);

private:
    WFCSchedulerDatabase *database = nullptr;
    int max_attempts = 50;
    bool last_generation_succeeded = false;
    int last_generation_attempts = 0;

    TypedArray<ActionResource> collect_database_actions() const;
    HashSet<int64_t> collect_initial_effects(const Ref<NPCResource> &p_npc) const;
    HashSet<int64_t> calculate_effects_before(
            const WFCScheduleGrid &p_grid,
            const TypedArray<NPCResource> &p_npcs,
            int p_npc_index,
            int p_time_index) const;

    Vector<WFCScheduleOption> generate_options_for_cell(
            const WFCScheduleGrid &p_grid,
            const TypedArray<NPCResource> &p_npcs,
            const TypedArray<ActionResource> &p_actions,
            int p_npc_index,
            int p_time_index) const;

    bool regenerate_domains(
            WFCScheduleGrid &p_grid,
            const TypedArray<NPCResource> &p_npcs,
            const TypedArray<ActionResource> &p_actions) const;

    bool run_attempt(
            WFCScheduleGrid &p_grid,
            const TypedArray<NPCResource> &p_npcs,
            const TypedArray<ActionResource> &p_actions,
            int p_total_slots,
            int p_seed) const;

    Dictionary grid_to_dictionary(const WFCScheduleGrid &p_grid) const;

protected:
    static void _bind_methods();

public:
    void set_database(WFCSchedulerDatabase *p_database);
    WFCSchedulerDatabase *get_database() const;

    void set_max_attempts(int p_max_attempts);
    int get_max_attempts() const;

    WFCScheduleGrid make_schedule(
            const TypedArray<NPCResource> &p_npcs,
            int p_days,
            int p_slots_per_day,
            int p_seed);

    WFCScheduleGrid make_schedule_with_actions(
            const TypedArray<NPCResource> &p_npcs,
            const TypedArray<ActionResource> &p_actions,
            int p_days,
            int p_slots_per_day,
            int p_seed);

    Dictionary make_schedule_dictionary(
            const TypedArray<NPCResource> &p_npcs,
            int p_days,
            int p_slots_per_day,
            int p_seed);

    Dictionary make_schedule_with_actions_dictionary(
            const TypedArray<NPCResource> &p_npcs,
            const TypedArray<ActionResource> &p_actions,
            int p_days,
            int p_slots_per_day,
            int p_seed);

    Dictionary make_schedule_from_database(int p_days, int p_slots_per_day, int p_seed);
};

} // namespace godot
