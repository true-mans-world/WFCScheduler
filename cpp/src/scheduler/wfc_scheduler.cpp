#include "wfc_scheduler.h"

#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/resource_uid.hpp>
#include <godot_cpp/core/property_info.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <limits>
#include <random>

namespace godot {

namespace {

template <typename T>
int64_t get_resource_identifier(const Ref<T> &p_resource) {
    if (p_resource.is_null()) {
        return 0;
    }

    const String path = p_resource->get_path();
    if (!path.is_empty()) {
        ResourceLoader *resource_loader = ResourceLoader::get_singleton();
        if (resource_loader != nullptr) {
            const int64_t uid = resource_loader->get_resource_uid(path);
            if (uid != ResourceUID::INVALID_ID) {
                return uid;
            }
        }
    }

    return static_cast<int64_t>(p_resource->get_instance_id());
}

bool action_allows_role(const Ref<ActionResource> &p_action, int p_role) {
    if (p_action.is_null()) {
        return false;
    }

    const TypedArray<int64_t> allowed_roles = p_action->get_allowed_roles();
    if (allowed_roles.is_empty()) {
        return true;
    }

    for (int64_t i = 0; i < allowed_roles.size(); i++) {
        const int64_t role = allowed_roles[i];
        if (role == p_role) {
            return true;
        }
    }

    return false;
}

int count_location_usage(const WFCScheduleGrid &p_grid, int p_time_index, int64_t p_location_id) {
    int usage = 0;
    for (int npc_index = 0; npc_index < p_grid.get_npc_count(); npc_index++) {
        const WFCScheduleCell &cell = p_grid.get_cell(npc_index, p_time_index);
        if (cell.is_collapsed() && cell.collapsed_option.location_id == p_location_id) {
            usage++;
        }
    }

    return usage;
}

String resource_display_name(const Ref<Resource> &p_resource) {
    if (p_resource.is_null()) {
        return String();
    }

    if (p_resource->has_method("get_display_name")) {
        return p_resource->call("get_display_name");
    }

    return p_resource->get_path();
}

} // namespace

void WFCScheduler::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_database", "database"), &WFCScheduler::set_database);
    ClassDB::bind_method(D_METHOD("get_database"), &WFCScheduler::get_database);
    ClassDB::bind_method(D_METHOD("set_max_attempts", "max_attempts"), &WFCScheduler::set_max_attempts);
    ClassDB::bind_method(D_METHOD("get_max_attempts"), &WFCScheduler::get_max_attempts);

    ClassDB::bind_method(D_METHOD("make_schedule_dictionary", "npcs", "days", "slots_per_day", "seed"), &WFCScheduler::make_schedule_dictionary, DEFVAL(0));
    ClassDB::bind_method(D_METHOD("make_schedule_with_actions_dictionary", "npcs", "actions", "days", "slots_per_day", "seed"), &WFCScheduler::make_schedule_with_actions_dictionary, DEFVAL(0));
    ClassDB::bind_method(D_METHOD("make_schedule_from_database", "days", "slots_per_day", "seed"), &WFCScheduler::make_schedule_from_database, DEFVAL(0));

    ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "database"), "set_database", "get_database");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "max_attempts"), "set_max_attempts", "get_max_attempts");
}

void WFCScheduler::set_database(WFCSchedulerDatabase *p_database) {
    database = p_database;
}

WFCSchedulerDatabase *WFCScheduler::get_database() const {
    return database;
}

void WFCScheduler::set_max_attempts(int p_max_attempts) {
    max_attempts = p_max_attempts < 1 ? 1 : p_max_attempts;
}

int WFCScheduler::get_max_attempts() const {
    return max_attempts;
}

TypedArray<ActionResource> WFCScheduler::collect_database_actions() const {
    TypedArray<ActionResource> actions;
    if (database == nullptr) {
        return actions;
    }

    const TypedDictionary<int64_t, ActionResource> actions_by_id = database->get_actions_by_id();
    const Array keys = actions_by_id.keys();
    for (int64_t i = 0; i < keys.size(); i++) {
        Ref<ActionResource> action = actions_by_id[keys[i]];
        if (action.is_valid()) {
            actions.append(action);
        }
    }

    return actions;
}

HashSet<int64_t> WFCScheduler::collect_initial_effects(const Ref<NPCResource> &p_npc) const {
    HashSet<int64_t> effects;
    if (p_npc.is_null()) {
        return effects;
    }

    const TypedArray<WFCEffectResource> current_effects = p_npc->get_current_effects();
    for (int64_t i = 0; i < current_effects.size(); i++) {
        Ref<WFCEffectResource> effect = current_effects[i];
        if (effect.is_null() || effect->get_scope() != WFCEffectResource::NPC_LOCAL) {
            continue;
        }

        const int64_t effect_id = get_effect_id(effect);
        if (effect_id != ResourceUID::INVALID_ID) {
            effects.insert(effect_id);
        }
    }

    return effects;
}

HashSet<int64_t> WFCScheduler::calculate_effects_before(
        const WFCScheduleGrid &p_grid,
        const TypedArray<NPCResource> &p_npcs,
        int p_npc_index,
        int p_time_index) const {
    Ref<NPCResource> npc = p_npcs[p_npc_index];
    HashSet<int64_t> effects = collect_initial_effects(npc);

    for (int time_index = 0; time_index < p_time_index; time_index++) {
        const WFCScheduleCell &cell = p_grid.get_cell(p_npc_index, time_index);
        if (!cell.is_collapsed()) {
            break;
        }

        effects = apply_local_effects(effects, cell.collapsed_action);
    }

    return effects;
}

Vector<WFCScheduleOption> WFCScheduler::generate_options_for_cell(
        const WFCScheduleGrid &p_grid,
        const TypedArray<NPCResource> &p_npcs,
        const TypedArray<ActionResource> &p_actions,
        int p_npc_index,
        int p_time_index) const {
    Vector<WFCScheduleOption> options;

    Ref<NPCResource> npc = p_npcs[p_npc_index];
    if (npc.is_null()) {
        return options;
    }

    const HashSet<int64_t> local_effects_before = calculate_effects_before(p_grid, p_npcs, p_npc_index, p_time_index);
    const int npc_role = npc->get_role();

    for (int64_t action_index = 0; action_index < p_actions.size(); action_index++) {
        Ref<ActionResource> action = p_actions[action_index];
        if (action.is_null()) {
            continue;
        }

        if (!action_allows_role(action, npc_role)) {
            continue;
        }

        if (!are_required_effects_satisfied(action, local_effects_before, p_grid.global_effects)) {
            continue;
        }

        const TypedArray<LocationResource> locations = action->get_possible_locations();
        for (int64_t location_index = 0; location_index < locations.size(); location_index++) {
            Ref<LocationResource> location = locations[location_index];
            if (location.is_null()) {
                continue;
            }

            const int64_t location_id = get_resource_identifier(location);
            if (count_location_usage(p_grid, p_time_index, location_id) >= location->get_max_people()) {
                continue;
            }

            WFCScheduleOption option;
            option.action = action;
            option.location = location;
            option.action_id = get_resource_identifier(action);
            option.location_id = location_id;
            options.push_back(option);
        }
    }

    return options;
}

bool WFCScheduler::regenerate_domains(
        WFCScheduleGrid &p_grid,
        const TypedArray<NPCResource> &p_npcs,
        const TypedArray<ActionResource> &p_actions) const {
    for (int time_index = 0; time_index < p_grid.get_time_count(); time_index++) {
        for (int npc_index = 0; npc_index < p_grid.get_npc_count(); npc_index++) {
            WFCScheduleCell &cell = p_grid.get_cell(npc_index, time_index);
            cell.local_effects_before = calculate_effects_before(p_grid, p_npcs, npc_index, time_index);

            if (cell.is_collapsed()) {
                continue;
            }

            cell.possible_options = generate_options_for_cell(p_grid, p_npcs, p_actions, npc_index, time_index);
            cell.possible_actions.clear();
            for (int option_index = 0; option_index < cell.possible_options.size(); option_index++) {
                cell.possible_actions.push_back(cell.possible_options[option_index].action);
            }

            if (cell.possible_options.is_empty()) {
                UtilityFunctions::print("WFC scheduler attempt failed: zero valid options at npc ", npc_index, ", time slot ", time_index);
                return false;
            }
        }
    }

    return true;
}

bool WFCScheduler::run_attempt(
        WFCScheduleGrid &p_grid,
        const TypedArray<NPCResource> &p_npcs,
        const TypedArray<ActionResource> &p_actions,
        int p_total_slots,
        int p_seed) const {
    p_grid.initialize(static_cast<int>(p_npcs.size()), p_total_slots);

    std::mt19937 rng(static_cast<uint32_t>(p_seed));

    while (true) {
        if (!regenerate_domains(p_grid, p_npcs, p_actions)) {
            return false;
        }

        int best_entropy = std::numeric_limits<int>::max();
        int best_time_index = std::numeric_limits<int>::max();
        Vector<int> candidate_indices;

        for (int time_index = 0; time_index < p_grid.get_time_count(); time_index++) {
            for (int npc_index = 0; npc_index < p_grid.get_npc_count(); npc_index++) {
                const WFCScheduleCell &cell = p_grid.get_cell(npc_index, time_index);
                if (cell.is_collapsed()) {
                    continue;
                }

                const int entropy = cell.possible_options.size();
                if (entropy < best_entropy || (entropy == best_entropy && time_index < best_time_index)) {
                    best_entropy = entropy;
                    best_time_index = time_index;
                    candidate_indices.clear();
                    candidate_indices.push_back(p_grid.get_index(npc_index, time_index));
                } else if (entropy == best_entropy && time_index == best_time_index) {
                    candidate_indices.push_back(p_grid.get_index(npc_index, time_index));
                }
            }
        }

        if (candidate_indices.is_empty()) {
            return true;
        }

        std::uniform_int_distribution<int> cell_distribution(0, candidate_indices.size() - 1);
        const int selected_flat_index = candidate_indices[cell_distribution(rng)];
        const int selected_time_index = selected_flat_index / p_grid.get_npc_count();
        const int selected_npc_index = selected_flat_index % p_grid.get_npc_count();

        WFCScheduleCell &cell = p_grid.get_cell(selected_npc_index, selected_time_index);
        if (cell.possible_options.is_empty()) {
            return false;
        }

        std::uniform_int_distribution<int> option_distribution(0, cell.possible_options.size() - 1);
        const WFCScheduleOption selected_option = cell.possible_options[option_distribution(rng)];
        cell.collapse_to_option(selected_option);
        p_grid.propagate_effects_forward(selected_npc_index, selected_time_index);
    }
}

WFCScheduleGrid WFCScheduler::make_schedule(
        const TypedArray<NPCResource> &p_npcs,
        int p_days,
        int p_slots_per_day,
        int p_seed) {
    return make_schedule_with_actions(p_npcs, collect_database_actions(), p_days, p_slots_per_day, p_seed);
}

WFCScheduleGrid WFCScheduler::make_schedule_with_actions(
        const TypedArray<NPCResource> &p_npcs,
        const TypedArray<ActionResource> &p_actions,
        int p_days,
        int p_slots_per_day,
        int p_seed) {
    last_generation_succeeded = false;
    last_generation_attempts = 0;

    WFCScheduleGrid grid;
    const int total_slots = p_days * p_slots_per_day;
    if (p_npcs.is_empty() || p_actions.is_empty() || p_days < 1 || p_slots_per_day < 1) {
        UtilityFunctions::print("WFC scheduler failed: missing NPCs, actions, days, or slots.");
        grid.initialize(0, 0);
        return grid;
    }

    for (int attempt = 0; attempt < max_attempts; attempt++) {
        last_generation_attempts = attempt + 1;
        const int attempt_seed = p_seed + attempt * 7919;

        if (run_attempt(grid, p_npcs, p_actions, total_slots, attempt_seed)) {
            last_generation_succeeded = true;
            return grid;
        }
    }

    UtilityFunctions::print("WFC scheduler failed after ", max_attempts, " attempts.");
    grid.initialize(0, 0);
    return grid;
}

Dictionary WFCScheduler::grid_to_dictionary(const WFCScheduleGrid &p_grid) const {
    Dictionary result;
    result["success"] = last_generation_succeeded;
    result["attempts"] = last_generation_attempts;
    result["npc_count"] = p_grid.get_npc_count();
    result["time_count"] = p_grid.get_time_count();

    Array rows;
    for (int npc_index = 0; npc_index < p_grid.get_npc_count(); npc_index++) {
        Array row;
        for (int time_index = 0; time_index < p_grid.get_time_count(); time_index++) {
            const WFCScheduleCell &cell = p_grid.get_cell(npc_index, time_index);

            Dictionary cell_data;
            cell_data["npc_index"] = npc_index;
            cell_data["time_slot"] = time_index;
            cell_data["collapsed"] = cell.is_collapsed();
            cell_data["action_id"] = cell.collapsed_option.action_id;
            cell_data["location_id"] = cell.collapsed_option.location_id;
            cell_data["action"] = cell.collapsed_action;
            cell_data["location"] = cell.collapsed_location;
            cell_data["action_name"] = resource_display_name(cell.collapsed_action);
            cell_data["location_name"] = resource_display_name(cell.collapsed_location);
            row.append(cell_data);
        }
        rows.append(row);
    }

    result["grid"] = rows;
    return result;
}

Dictionary WFCScheduler::make_schedule_dictionary(
        const TypedArray<NPCResource> &p_npcs,
        int p_days,
        int p_slots_per_day,
        int p_seed) {
    return grid_to_dictionary(make_schedule(p_npcs, p_days, p_slots_per_day, p_seed));
}

Dictionary WFCScheduler::make_schedule_with_actions_dictionary(
        const TypedArray<NPCResource> &p_npcs,
        const TypedArray<ActionResource> &p_actions,
        int p_days,
        int p_slots_per_day,
        int p_seed) {
    return grid_to_dictionary(make_schedule_with_actions(p_npcs, p_actions, p_days, p_slots_per_day, p_seed));
}

Dictionary WFCScheduler::make_schedule_from_database(int p_days, int p_slots_per_day, int p_seed) {
    TypedArray<NPCResource> npcs;
    if (database == nullptr) {
        UtilityFunctions::print("WFC scheduler failed: database is not set.");
        last_generation_succeeded = false;
        last_generation_attempts = 0;
        WFCScheduleGrid empty_grid;
        empty_grid.initialize(0, 0);
        return grid_to_dictionary(empty_grid);
    }

    const TypedDictionary<int64_t, NPCResource> npcs_by_id = database->get_npcs_by_id();
    const Array keys = npcs_by_id.keys();
    for (int64_t i = 0; i < keys.size(); i++) {
        Ref<NPCResource> npc = npcs_by_id[keys[i]];
        if (npc.is_valid()) {
            npcs.append(npc);
        }
    }

    return make_schedule_dictionary(npcs, p_days, p_slots_per_day, p_seed);
}

} // namespace godot
