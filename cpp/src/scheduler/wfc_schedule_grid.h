#pragma once

#include "../wfc_database.h"
#include "../resources/action_resource.h"
#include "../resources/effect_resource.h"
#include "../resources/location_resource.h"

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/templates/hash_set.hpp>
#include <godot_cpp/templates/vector.hpp>

#include <cstdint>

namespace godot {

	int64_t get_effect_id(const Ref<WFCDatabase>& p_database, const Ref<EffectResource>& p_effect);

	bool are_required_effects_satisfied(const Ref<WFCDatabase>& p_database, Ref<ActionResource> p_action,
										const HashSet<int64_t>& p_local_effects,
										const HashSet<int64_t>& p_global_effects);

	HashSet<int64_t> collect_required_local_effects(const Ref<WFCDatabase>& p_database, Ref<ActionResource> p_action);
	HashSet<int64_t> collect_required_global_effects(const Ref<WFCDatabase>& p_database, Ref<ActionResource> p_action);
	HashSet<int64_t> apply_local_effects(const Ref<WFCDatabase>& p_database, const HashSet<int64_t>& p_before,
										 Ref<ActionResource> p_action);
	HashSet<int64_t> apply_global_effects(const Ref<WFCDatabase>& p_database, const HashSet<int64_t>& p_before,
										  Ref<ActionResource> p_action);
	bool are_future_required_effects_preserved(const Ref<WFCDatabase>& p_database, Ref<ActionResource> p_action,
											   const HashSet<int64_t>& p_effects_before,
											   const HashSet<int64_t>& p_required_effects_after,
											   EffectResource::EffectScope p_scope);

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
		bool is_dirty = true;

		Ref<ActionResource> collapsed_action;
		Ref<LocationResource> collapsed_location;
		WFCScheduleOption collapsed_option;

		Vector<WFCScheduleOption> possible_options;

		// NPC_LOCAL effects belong to one NPC and propagate through that NPC's timeline.
		HashSet<int64_t> local_effects_before;
		// NPC_LOCAL effects that already-collapsed future actions require after this cell.
		HashSet<int64_t> local_effects_after;
		HashSet<int64_t> cached_local_required_effects;
		HashSet<int64_t> cached_local_removed_effects;
		HashSet<int64_t> cached_local_produced_effects;
		HashSet<int64_t> cached_global_required_effects;
		HashSet<int64_t> cached_global_removed_effects;
		HashSet<int64_t> cached_global_produced_effects;
		HashSet<int64_t> cached_resulting_local_effects;
		bool action_effects_cached = false;
		bool resulting_local_effects_cached = false;

		bool is_collapsed() const;
		void collapse_to(Ref<ActionResource> p_action);
		void collapse_to_option(const WFCScheduleOption& p_option);

		void clear_effect_cache();
		void cache_action_effects(const Ref<WFCDatabase>& p_database);
		void invalidate_resulting_effects();
		const HashSet<int64_t>& get_resulting_effects(const Ref<WFCDatabase>& p_database);
	};

	class WFCScheduleGrid {
	private:
		int npc_count = 0;
		int time_count = 0;
		Ref<WFCDatabase> database;
		Vector<WFCScheduleCell> cells;
		Vector<HashSet<int64_t>> global_effects_before;
		Vector<HashSet<int64_t>> global_effects_after;
		Vector<HashSet<int64_t>> global_removed_effects_by_time;
		Vector<HashSet<int64_t>> global_produced_effects_by_time;
		Vector<HashSet<int64_t>> global_required_effects_by_time;
		Vector<HashMap<int64_t, int>> location_usage_by_time;
		Vector<int> dirty_cell_indices;
		HashSet<int> dirty_cell_index_set;

	public:
		void set_database(const Ref<WFCDatabase>& p_database);

		void initialize(int p_npc_count, int p_time_count);
		void initialize_global_effects(const HashSet<int64_t>& p_global_effects);

		// Grid is flattened as: index = time_index * npc_count + npc_index.
		int get_index(int p_npc_index, int p_time_index) const;

		WFCScheduleCell& get_cell(int p_npc_index, int p_time_index);
		const WFCScheduleCell& get_cell(int p_npc_index, int p_time_index) const;

		int get_npc_count() const;
		int get_time_count() const;
		const HashSet<int64_t>& get_global_effects_before(int p_time_index) const;
		const HashSet<int64_t>& get_global_effects_after(int p_time_index) const;
		int get_location_usage(int p_time_index, int64_t p_location_id) const;
		void add_location_usage(int p_time_index, int64_t p_location_id);
		void register_collapsed_cell_effects(int p_npc_index, int p_time_index);
		HashSet<int64_t> compute_resulting_global_effects(int p_time_index) const;
		HashSet<int64_t> compute_resulting_global_effects_with_action(int p_time_index,
																	  Ref<ActionResource> p_action) const;
		bool are_global_requirements_preserved(int p_time_index) const;
		bool would_preserve_global_requirements(int p_time_index, Ref<ActionResource> p_action) const;

		// Collapsed cell result becomes state_before for every later cell in that NPC timeline.
		void propagate_effects_forward(int p_npc_index, int p_time_index);
		// Collapsed cell prerequisites become state_after constraints for every earlier cell in that NPC timeline.
		void propagate_required_effects_backward(int p_npc_index, int p_time_index);
		void propagate_global_effects_forward(int p_time_index);
		void propagate_global_required_effects_backward(int p_time_index);
		void mark_cell_dirty(int p_npc_index, int p_time_index);
		void mark_time_dirty(int p_time_index);
		Vector<int> take_dirty_cell_indices();

		void update_requirements();
	};

} // namespace godot
