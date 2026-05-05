#pragma once

#include "../resources/action_resource.h"
#include "../resources/location_resource.h"
#include "../resources/npc_resource.h"
#include "../resources/wfc_effect_resource.h"

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/templates/hash_set.hpp>
#include <godot_cpp/templates/vector.hpp>

#include <cstdint>

namespace godot {

int64_t get_effect_id(const Ref<WFCEffectResource> &p_effect);

bool are_required_effects_satisfied(
        Ref<ActionResource> p_action,
        const HashSet<int64_t> &p_local_effects,
        const HashSet<int64_t> &p_global_effects);

HashSet<int64_t> apply_local_effects(
        const HashSet<int64_t> &p_before,
        Ref<ActionResource> p_action);

struct WFCScheduledAction {
    Ref<NPCResource> npc;
    Ref<ActionResource> action;
    Ref<LocationResource> location;
    int time_slot = 0;
};

struct WFCScheduleOption {
    int64_t action_id = 0;
    int64_t location_id = 0;

    Ref<ActionResource> action;
    Ref<LocationResource> location;
};

struct WFCScheduleCell {
    int npc_index = 0;
    int time_index = 0;

    bool collapsed = false;

    Ref<ActionResource> collapsed_action;
    Ref<LocationResource> collapsed_location;
    WFCScheduleOption collapsed_option;

    Vector<Ref<ActionResource>> possible_actions;
    Vector<WFCScheduleOption> possible_options;

    // NPC_LOCAL effects belong to one NPC and propagate through that NPC's timeline.
    HashSet<int64_t> local_effects_before;

    bool is_collapsed() const;
    void collapse_to(Ref<ActionResource> p_action);
    void collapse_to_option(const WFCScheduleOption &p_option);

    // state_after is derived instead of stored to avoid duplicated state.
    HashSet<int64_t> compute_local_effects_after() const;
};

class WFCScheduleGrid {
private:
    int npc_count = 0;
    int time_count = 0;
    Vector<WFCScheduleCell> cells;

public:
    // GLOBAL effects are shared world constraints, not per-cell state.
    HashSet<int64_t> global_effects;

    void initialize(int p_npc_count, int p_time_count);

    // Grid is flattened as: index = time_index * npc_count + npc_index.
    int get_index(int p_npc_index, int p_time_index) const;

    WFCScheduleCell &get_cell(int p_npc_index, int p_time_index);
    const WFCScheduleCell &get_cell(int p_npc_index, int p_time_index) const;

    int get_npc_count() const;
    int get_time_count() const;

    // Simple placeholder propagation: cell[npc, t].state_after becomes cell[npc, t + 1].state_before.
    void propagate_effects_forward(int p_npc_index, int p_time_index);
};

} // namespace godot
