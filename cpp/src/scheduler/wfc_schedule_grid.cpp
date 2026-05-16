#include "wfc_schedule_grid.h"

#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/resource_uid.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot {
	namespace {
		bool are_effect_sets_equal(const HashSet<int64_t>& p_a, const HashSet<int64_t>& p_b) {
			if (p_a.size() != p_b.size())
				return false;

			for (const int64_t& effect_id : p_a) {
				if (!p_b.has(effect_id)) {
					return false;
				}
			}
			return true;
		}

		HashSet<int64_t> collect_required_effects(const Ref<WFCDatabase>& p_database, Ref<ActionResource> p_action,
												  EffectResource::EffectScope p_scope) {
			HashSet<int64_t> effects;
			if (p_action.is_null())
				return effects;

			const TypedArray<EffectResource> required_effects = p_action->get_required_effects();
			for (int64_t i = 0; i < required_effects.size(); i++) {
				Ref<EffectResource> effect = required_effects[i];
				if (effect.is_null() || effect->get_scope() != p_scope) {
					continue;
				}

				const int64_t effect_id = get_effect_id(p_database, effect);
				if (effect_id != ResourceUID::INVALID_ID) {
					effects.insert(effect_id);
				}
			}
			return effects;
		}

		HashSet<int64_t> collect_removed_effects(const Ref<WFCDatabase>& p_database, Ref<ActionResource> p_action,
												 EffectResource::EffectScope p_scope) {
			HashSet<int64_t> effects;
			if (p_action.is_null())
				return effects;

			const TypedArray<EffectResource> removed_effects = p_action->get_removed_effects();
			for (int64_t i = 0; i < removed_effects.size(); i++) {
				Ref<EffectResource> effect = removed_effects[i];
				if (effect.is_null() || effect->get_scope() != p_scope) {
					continue;
				}

				const int64_t effect_id = get_effect_id(p_database, effect);
				if (effect_id != ResourceUID::INVALID_ID) {
					effects.insert(effect_id);
				}
			}
			return effects;
		}

		HashSet<int64_t> collect_produced_effects(const Ref<WFCDatabase>& p_database, Ref<ActionResource> p_action,
												  EffectResource::EffectScope p_scope) {
			HashSet<int64_t> effects;
			if (p_action.is_null())
				return effects;

			const TypedArray<EffectResource> produced_effects = p_action->get_produced_effects();
			for (int64_t i = 0; i < produced_effects.size(); i++) {
				Ref<EffectResource> effect = produced_effects[i];
				if (effect.is_null() || effect->get_scope() != p_scope) {
					continue;
				}

				const int64_t effect_id = get_effect_id(p_database, effect);
				if (effect_id != ResourceUID::INVALID_ID) {
					effects.insert(effect_id);
				}
			}
			return effects;
		}

		HashSet<int64_t> apply_effects(const Ref<WFCDatabase>& p_database, const HashSet<int64_t>& p_before,
									   Ref<ActionResource> p_action,
									   EffectResource::EffectScope p_scope) {
			HashSet<int64_t> after = p_before;
			if (p_action.is_null()) {
				return after;
			}

			const TypedArray<EffectResource> removed_effects = p_action->get_removed_effects();
			for (int64_t i = 0; i < removed_effects.size(); i++) {
				Ref<EffectResource> effect = removed_effects[i];
				if (effect.is_null() || effect->get_scope() != p_scope) {
					continue;
				}

				const int64_t effect_id = get_effect_id(p_database, effect);
				if (effect_id != ResourceUID::INVALID_ID) {
					after.erase(effect_id);
				}
			}

			const TypedArray<EffectResource> produced_effects = p_action->get_produced_effects();
			for (int64_t i = 0; i < produced_effects.size(); i++) {
				Ref<EffectResource> effect = produced_effects[i];
				if (effect.is_null() || effect->get_scope() != p_scope) {
					continue;
				}

				const int64_t effect_id = get_effect_id(p_database, effect);
				if (effect_id != ResourceUID::INVALID_ID) {
					after.insert(effect_id);
				}
			}

			return after;
		}
	} // namespace

	int64_t get_effect_id(const Ref<WFCDatabase>& p_database, const Ref<EffectResource>& p_effect) {
		if (p_effect.is_null()) {
			return ResourceUID::INVALID_ID;
		}

		if (p_database.is_valid()) {
			const String effect_name = p_effect->get_display_name();
			if (!effect_name.is_empty()) {
				const int64_t effect_id = p_database->get_resource_id_by_name(effect_name);
				if (effect_id != ResourceUID::INVALID_ID) {
					return effect_id;
				}
			}

			const int64_t effect_id = p_database->get_effect_id(p_effect);
			if (effect_id != ResourceUID::INVALID_ID) {
				return effect_id;
			}
		}

		const String path = p_effect->get_path();
		if (path.is_empty()) {
			return ResourceUID::INVALID_ID;
		}

		ResourceLoader* resource_loader = ResourceLoader::get_singleton();
		ERR_FAIL_NULL_V(resource_loader, ResourceUID::INVALID_ID);

		return resource_loader->get_resource_uid(path);
	}

	bool are_required_effects_satisfied(const Ref<WFCDatabase>& p_database, Ref<ActionResource> p_action,
										const HashSet<int64_t>& p_local_effects,
										const HashSet<int64_t>& p_global_effects) {
		if (p_action.is_null())
			return false;

		for (Ref<EffectResource> effect : p_action->get_required_effects()) {
			if (effect.is_null())
				continue;

			const int64_t effect_id = get_effect_id(p_database, effect);
			if (effect_id == ResourceUID::INVALID_ID)
				return false;

			if (effect->get_scope() == EffectResource::NPC_LOCAL && !p_local_effects.has(effect_id))
				return false;

			if (effect->get_scope() == EffectResource::GLOBAL && !p_global_effects.has(effect_id))
				return false;
		}
		return true;
	}

	HashSet<int64_t> collect_required_local_effects(const Ref<WFCDatabase>& p_database, Ref<ActionResource> p_action) {
		return collect_required_effects(p_database, p_action, EffectResource::NPC_LOCAL);
	}

	HashSet<int64_t> collect_required_global_effects(const Ref<WFCDatabase>& p_database, Ref<ActionResource> p_action) {
		return collect_required_effects(p_database, p_action, EffectResource::GLOBAL);
	}

	HashSet<int64_t> apply_local_effects(const Ref<WFCDatabase>& p_database, const HashSet<int64_t>& p_before,
										 Ref<ActionResource> p_action) {
		return apply_effects(p_database, p_before, p_action, EffectResource::NPC_LOCAL);
	}

	HashSet<int64_t> apply_global_effects(const Ref<WFCDatabase>& p_database, const HashSet<int64_t>& p_before,
										  Ref<ActionResource> p_action) {
		return apply_effects(p_database, p_before, p_action, EffectResource::GLOBAL);
	}

	bool are_future_required_effects_preserved(const Ref<WFCDatabase>& p_database, Ref<ActionResource> p_action,
											   const HashSet<int64_t>& p_effects_before,
											   const HashSet<int64_t>& p_required_effects_after,
											   EffectResource::EffectScope p_scope) {
		const HashSet<int64_t> resulting_effects = apply_effects(p_database, p_effects_before, p_action, p_scope);
		for (const int64_t& effect_id : p_required_effects_after) {
			if (!resulting_effects.has(effect_id)) {
				return false;
			}
		}
		return true;
	}

	bool WFCScheduleCell::is_collapsed() const {
		return collapsed;
	}

	void WFCScheduleCell::collapse_to(Ref<ActionResource> p_action) {
		collapsed = true;
		collapsed_action = p_action;
		collapsed_location = Ref<LocationResource>();
		collapsed_option = WFCScheduleOption();
		collapsed_option.action = p_action;
		possible_options.clear();
		is_dirty = false;
		clear_effect_cache();
	}

	void WFCScheduleCell::collapse_to_option(const WFCScheduleOption& p_option) {
		collapsed = true;
		collapsed_action = p_option.action;
		collapsed_location = p_option.location;
		collapsed_option = p_option;
		possible_options.clear();
		possible_options.push_back(p_option);
		is_dirty = false;
		clear_effect_cache();
	}

	void WFCScheduleCell::clear_effect_cache() {
		cached_local_required_effects.clear();
		cached_local_removed_effects.clear();
		cached_local_produced_effects.clear();
		cached_global_required_effects.clear();
		cached_global_removed_effects.clear();
		cached_global_produced_effects.clear();
		cached_resulting_local_effects.clear();
		action_effects_cached = false;
		resulting_local_effects_cached = false;
	}

	void WFCScheduleCell::cache_action_effects(const Ref<WFCDatabase>& p_database) {
		if (action_effects_cached) {
			return;
		}

		cached_local_required_effects = collect_required_effects(p_database, collapsed_action, EffectResource::NPC_LOCAL);
		cached_local_removed_effects = collect_removed_effects(p_database, collapsed_action, EffectResource::NPC_LOCAL);
		cached_local_produced_effects = collect_produced_effects(p_database, collapsed_action, EffectResource::NPC_LOCAL);
		cached_global_required_effects = collect_required_effects(p_database, collapsed_action, EffectResource::GLOBAL);
		cached_global_removed_effects = collect_removed_effects(p_database, collapsed_action, EffectResource::GLOBAL);
		cached_global_produced_effects = collect_produced_effects(p_database, collapsed_action, EffectResource::GLOBAL);

		action_effects_cached = true;
		resulting_local_effects_cached = false;
	}

	void WFCScheduleCell::invalidate_resulting_effects() {
		resulting_local_effects_cached = false;
	}

	const HashSet<int64_t>& WFCScheduleCell::get_resulting_effects(const Ref<WFCDatabase>& p_database) {
		if (!action_effects_cached) {
			cache_action_effects(p_database);
		}

		if (resulting_local_effects_cached) {
			return cached_resulting_local_effects;
		}

		cached_resulting_local_effects = local_effects_before;
		for (const int64_t& effect_id : cached_local_removed_effects) {
			cached_resulting_local_effects.erase(effect_id);
		}

		for (const int64_t& effect_id : cached_local_produced_effects) {
			cached_resulting_local_effects.insert(effect_id);
		}

		resulting_local_effects_cached = true;
		return cached_resulting_local_effects;
	}

	void WFCScheduleGrid::set_database(const Ref<WFCDatabase>& p_database) {
		database = p_database;
	}

	void WFCScheduleGrid::initialize(int p_npc_count, int p_time_count) {
		npc_count = p_npc_count > 0 ? p_npc_count : 0;
		time_count = p_time_count > 0 ? p_time_count : 0;

		cells.clear();
		cells.resize(npc_count * time_count);
		global_effects_before.clear();
		global_effects_before.resize(time_count);
		global_effects_after.clear();
		global_effects_after.resize(time_count);
		global_removed_effects_by_time.clear();
		global_removed_effects_by_time.resize(time_count);
		global_produced_effects_by_time.clear();
		global_produced_effects_by_time.resize(time_count);
		global_required_effects_by_time.clear();
		global_required_effects_by_time.resize(time_count);
		location_usage_by_time.clear();
		location_usage_by_time.resize(time_count);
		dirty_cell_indices.clear();
		dirty_cell_index_set.clear();

		for (int time_index = 0; time_index < time_count; time_index++) {
			for (int npc_index = 0; npc_index < npc_count; npc_index++) {
				WFCScheduleCell& cell = get_cell(npc_index, time_index);
				cell = WFCScheduleCell();
				cell.npc_index = npc_index;
				cell.time_index = time_index;
				cell.collapsed = false;
				cell.is_dirty = true;
				cell.collapsed_action = Ref<ActionResource>();
				cell.collapsed_location = Ref<LocationResource>();
				cell.collapsed_option = WFCScheduleOption();
				cell.possible_options.clear();
				cell.local_effects_before.clear();
				cell.local_effects_after.clear();
				cell.clear_effect_cache();
				dirty_cell_indices.push_back(get_index(npc_index, time_index));
				dirty_cell_index_set.insert(get_index(npc_index, time_index));
			}
		}
	}

	void WFCScheduleGrid::initialize_global_effects(const HashSet<int64_t>& p_global_effects) {
		for (int time_index = 0; time_index < time_count; time_index++) {
			global_effects_before.write[time_index] = p_global_effects;
			global_effects_after.write[time_index].clear();
			mark_time_dirty(time_index);
		}
	}

	int WFCScheduleGrid::get_index(int p_npc_index, int p_time_index) const {
		return p_time_index * npc_count + p_npc_index;
	}

	WFCScheduleCell& WFCScheduleGrid::get_cell(int p_npc_index, int p_time_index) {
		return cells.write[get_index(p_npc_index, p_time_index)];
	}

	const WFCScheduleCell& WFCScheduleGrid::get_cell(int p_npc_index, int p_time_index) const {
		return cells[get_index(p_npc_index, p_time_index)];
	}

	int WFCScheduleGrid::get_npc_count() const {
		return npc_count;
	}

	int WFCScheduleGrid::get_time_count() const {
		return time_count;
	}

	const HashSet<int64_t>& WFCScheduleGrid::get_global_effects_before(int p_time_index) const {
		return global_effects_before[p_time_index];
	}

	const HashSet<int64_t>& WFCScheduleGrid::get_global_effects_after(int p_time_index) const {
		return global_effects_after[p_time_index];
	}

	int WFCScheduleGrid::get_location_usage(int p_time_index, int64_t p_location_id) const {
		if (p_time_index < 0 || p_time_index >= time_count || p_location_id == ResourceUID::INVALID_ID) {
			return 0;
		}

		const HashMap<int64_t, int>& usage_by_location = location_usage_by_time[p_time_index];
		if (!usage_by_location.has(p_location_id)) {
			return 0;
		}

		return usage_by_location[p_location_id];
	}

	void WFCScheduleGrid::add_location_usage(int p_time_index, int64_t p_location_id) {
		if (p_time_index < 0 || p_time_index >= time_count || p_location_id == ResourceUID::INVALID_ID) {
			return;
		}

		HashMap<int64_t, int>& usage_by_location = location_usage_by_time.write[p_time_index];
		if (!usage_by_location.has(p_location_id)) {
			usage_by_location[p_location_id] = 1;
			return;
		}

		usage_by_location[p_location_id] = usage_by_location[p_location_id] + 1;
	}

	void WFCScheduleGrid::register_collapsed_cell_effects(int p_npc_index, int p_time_index) {
		if (p_time_index < 0 || p_time_index >= time_count || p_npc_index < 0 || p_npc_index >= npc_count) {
			return;
		}

		WFCScheduleCell& cell = get_cell(p_npc_index, p_time_index);
		if (!cell.is_collapsed()) {
			return;
		}

		cell.cache_action_effects(database);
		for (const int64_t& effect_id : cell.cached_global_removed_effects) {
			global_removed_effects_by_time.write[p_time_index].insert(effect_id);
		}

		for (const int64_t& effect_id : cell.cached_global_produced_effects) {
			global_produced_effects_by_time.write[p_time_index].insert(effect_id);
		}

		for (const int64_t& effect_id : cell.cached_global_required_effects) {
			global_required_effects_by_time.write[p_time_index].insert(effect_id);
		}
	}

	HashSet<int64_t> WFCScheduleGrid::compute_resulting_global_effects(int p_time_index) const {
		return compute_resulting_global_effects_with_action(p_time_index, Ref<ActionResource>());
	}

	HashSet<int64_t> WFCScheduleGrid::compute_resulting_global_effects_with_action(int p_time_index,
																				   Ref<ActionResource> p_action) const {
		HashSet<int64_t> effects = global_effects_before[p_time_index];
		HashSet<int64_t> removed_effects = global_removed_effects_by_time[p_time_index];
		HashSet<int64_t> produced_effects = global_produced_effects_by_time[p_time_index];

		const HashSet<int64_t> action_removed_effects =
			collect_removed_effects(database, p_action, EffectResource::GLOBAL);
		for (const int64_t& effect_id : action_removed_effects) {
			removed_effects.insert(effect_id);
		}

		const HashSet<int64_t> action_produced_effects =
			collect_produced_effects(database, p_action, EffectResource::GLOBAL);
		for (const int64_t& effect_id : action_produced_effects) {
			produced_effects.insert(effect_id);
		}

		for (const int64_t& effect_id : removed_effects) {
			effects.erase(effect_id);
		}

		for (const int64_t& effect_id : produced_effects) {
			effects.insert(effect_id);
		}

		return effects;
	}

	bool WFCScheduleGrid::are_global_requirements_preserved(int p_time_index) const {
		const HashSet<int64_t> resulting_effects = compute_resulting_global_effects(p_time_index);
		for (const int64_t& effect_id : global_effects_after[p_time_index]) {
			if (!resulting_effects.has(effect_id)) {
				return false;
			}
		}

		return true;
	}

	bool WFCScheduleGrid::would_preserve_global_requirements(int p_time_index, Ref<ActionResource> p_action) const {
		const HashSet<int64_t> resulting_effects = compute_resulting_global_effects_with_action(p_time_index, p_action);
		for (const int64_t& effect_id : global_effects_after[p_time_index]) {
			if (!resulting_effects.has(effect_id)) {
				return false;
			}
		}

		return true;
	}

	void WFCScheduleGrid::propagate_effects_forward(int p_npc_index, int p_time_index) {
		if (p_time_index < 0 || p_time_index + 1 >= time_count || p_npc_index < 0 || p_npc_index >= npc_count) {
			return;
		}

		WFCScheduleCell& cell = get_cell(p_npc_index, p_time_index);
		if (!cell.is_collapsed()) {
			return;
		}

		HashSet<int64_t> effects = cell.get_resulting_effects(database);
		for (int time_index = p_time_index + 1; time_index < time_count; time_index++) {
			WFCScheduleCell& future_cell = get_cell(p_npc_index, time_index);
			if (are_effect_sets_equal(future_cell.local_effects_before, effects)) {
				break;
			}

			future_cell.local_effects_before = effects;
			future_cell.invalidate_resulting_effects();
			mark_cell_dirty(p_npc_index, time_index);

			if (future_cell.is_collapsed()) {
				effects = future_cell.get_resulting_effects(database);
			}
		}
	}

	void WFCScheduleGrid::propagate_required_effects_backward(int p_npc_index, int p_time_index) {
		if (p_time_index <= 0 || p_time_index >= time_count || p_npc_index < 0 || p_npc_index >= npc_count) {
			return;
		}

		WFCScheduleCell& cell = get_cell(p_npc_index, p_time_index);
		if (!cell.is_collapsed()) {
			return;
		}

		cell.cache_action_effects(database);
		HashSet<int64_t> required_effects = cell.cached_local_required_effects;
		if (required_effects.is_empty()) {
			return;
		}

		for (int time_index = p_time_index - 1; time_index >= 0; time_index--) {
			WFCScheduleCell& earlier_cell = get_cell(p_npc_index, time_index);
			HashSet<int64_t> remaining_required_effects;
			for (const int64_t& effect_id : required_effects) {
				if (!earlier_cell.local_effects_after.has(effect_id)) {
					earlier_cell.local_effects_after.insert(effect_id);
					remaining_required_effects.insert(effect_id);
					mark_cell_dirty(p_npc_index, time_index);
				}
			}

			if (earlier_cell.is_collapsed()) {
				earlier_cell.cache_action_effects(database);
				for (const int64_t& effect_id : earlier_cell.cached_local_produced_effects) {
					if (remaining_required_effects.has(effect_id)) {
						remaining_required_effects.erase(effect_id);
					}
				}
			}

			if (remaining_required_effects.is_empty()) {
				break;
			}

			required_effects = remaining_required_effects;
		}
	}

	void WFCScheduleGrid::propagate_global_effects_forward(int p_time_index) {
		if (p_time_index < 0 || p_time_index + 1 >= time_count) {
			return;
		}

		HashSet<int64_t> effects = global_effects_before[p_time_index];
		for (int time_index = p_time_index; time_index + 1 < time_count; time_index++) {
			global_effects_before.write[time_index] = effects;
			effects = compute_resulting_global_effects(time_index);

			if (!are_effect_sets_equal(global_effects_before[time_index + 1], effects)) {
				global_effects_before.write[time_index + 1] = effects;
				mark_time_dirty(time_index + 1);
			} else {
				break;
			}
		}
	}

	void WFCScheduleGrid::propagate_global_required_effects_backward(int p_time_index) {
		if (p_time_index <= 0 || p_time_index >= time_count) {
			return;
		}

		HashSet<int64_t> required_effects = global_required_effects_by_time[p_time_index];
		if (required_effects.is_empty()) {
			return;
		}

		for (int time_index = p_time_index - 1; time_index >= 0; time_index--) {
			HashSet<int64_t> remaining_required_effects;
			for (const int64_t& effect_id : required_effects) {
				if (!global_effects_after.write[time_index].has(effect_id)) {
					global_effects_after.write[time_index].insert(effect_id);
					remaining_required_effects.insert(effect_id);
					mark_time_dirty(time_index);
				}
			}

			for (const int64_t& effect_id : global_produced_effects_by_time[time_index]) {
				if (remaining_required_effects.has(effect_id)) {
					remaining_required_effects.erase(effect_id);
				}
			}

			if (remaining_required_effects.is_empty()) {
				break;
			}

			required_effects = remaining_required_effects;
		}
	}

	void WFCScheduleGrid::mark_cell_dirty(int p_npc_index, int p_time_index) {
		if (p_time_index < 0 || p_time_index >= time_count || p_npc_index < 0 || p_npc_index >= npc_count) {
			return;
		}

		WFCScheduleCell& cell = get_cell(p_npc_index, p_time_index);
		if (cell.is_collapsed()) {
			return;
		}

		cell.is_dirty = true;
		const int flat_index = get_index(p_npc_index, p_time_index);
		if (!dirty_cell_index_set.has(flat_index)) {
			dirty_cell_indices.push_back(flat_index);
			dirty_cell_index_set.insert(flat_index);
		}
	}

	void WFCScheduleGrid::mark_time_dirty(int p_time_index) {
		if (p_time_index < 0 || p_time_index >= time_count) {
			return;
		}

		for (int npc_index = 0; npc_index < npc_count; npc_index++) {
			mark_cell_dirty(npc_index, p_time_index);
		}
	}

	Vector<int> WFCScheduleGrid::take_dirty_cell_indices() {
		Vector<int> dirty_indices = dirty_cell_indices;
		dirty_cell_indices.clear();
		dirty_cell_index_set.clear();
		return dirty_indices;
	}

	void WFCScheduleGrid::update_requirements() {
		HashSet<int64_t> global_requirements{};
		Vector<HashSet<int64_t>> local_requirements{};
		local_requirements.resize(get_npc_count());
		for (int time_index = get_time_count() - 1; time_index >= 0; time_index--) {
			global_effects_after.write[time_index].clear();
			for (int64_t effect_id : global_requirements) {
				global_effects_after.write[time_index].insert(effect_id);
			}

			for (int npc_index = 0; npc_index < get_npc_count(); npc_index++) {
				WFCScheduleCell& cell = get_cell(npc_index, time_index);
				cell.local_effects_after.clear();

				for (int64_t effect_id : local_requirements[npc_index]) {
					cell.local_effects_after.insert(effect_id);
				}

				if (!cell.is_collapsed())
					continue;

				cell.cache_action_effects(database);
				for (const int64_t& effect_id : cell.cached_local_produced_effects) {
					if (local_requirements[npc_index].has(effect_id)) {
						local_requirements.write[npc_index].erase(effect_id);
					}
				}

				for (const int64_t& effect_id : cell.cached_local_required_effects) {
					local_requirements.write[npc_index].insert(effect_id);
				}
			}

			for (const int64_t& effect_id : global_produced_effects_by_time[time_index]) {
				global_requirements.erase(effect_id);
			}

			for (const int64_t& effect_id : global_required_effects_by_time[time_index]) {
				global_requirements.insert(effect_id);
			}
		}
	}

} // namespace godot
