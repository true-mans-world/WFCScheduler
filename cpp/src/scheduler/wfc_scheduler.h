#pragma once

#include "../wfc_database.h"
#include "wfc_schedule.h"
#include "wfc_schedule_grid.h"

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot {

	class WFCScheduler : public RefCounted {
		GDCLASS(WFCScheduler, RefCounted);

	private:
		static constexpr int SLOTS_PER_DAY = 24;

		Ref<WFCDatabase> database;
		int max_attempts = 50;
		bool last_generation_succeeded = false;
		int last_generation_attempts = 0;

		TypedArray<ActionResource> collect_database_actions() const;
		HashSet<int64_t> collect_initial_effects(const Ref<NPCResource>& p_npc) const;
		HashSet<int64_t> collect_initial_global_effects() const;
		void initialize_effect_timelines(WFCScheduleGrid& p_grid, const TypedArray<NPCResource>& p_npcs) const;
		bool apply_predefined_actions(WFCScheduleGrid& p_grid, const TypedArray<NPCResource>& p_npcs,
									  int p_total_slots) const;
		bool validate_collapsed_cells(const WFCScheduleGrid& p_grid, const TypedArray<NPCResource>& p_npcs) const;

		Vector<WFCScheduleOption> generate_options_for_cell(const WFCScheduleGrid& p_grid,
															const TypedArray<NPCResource>& p_npcs,
															const TypedArray<ActionResource>& p_actions,
															int p_npc_index, int p_time_index) const;

		bool regenerate_domains(WFCScheduleGrid& p_grid, const TypedArray<NPCResource>& p_npcs,
								const TypedArray<ActionResource>& p_actions) const;

		bool run_attempt(WFCScheduleGrid& p_grid, const TypedArray<NPCResource>& p_npcs,
						 const TypedArray<ActionResource>& p_actions, int p_total_slots, int p_seed) const;

		Ref<WFCSchedule> grid_to_schedule(const WFCScheduleGrid& p_grid) const;
		WFCScheduleGrid make_schedule_grid(const TypedArray<NPCResource>& p_npcs,
										   const TypedArray<ActionResource>& p_actions, int p_days, int p_seed);

		void print_effects(const HashSet<int64_t>& effects) const;

	protected:
		static void _bind_methods();

	public:
		static Ref<WFCScheduler> create(const Ref<WFCDatabase>& p_database);

		void set_database(const Ref<WFCDatabase>& p_database);
		Ref<WFCDatabase> get_database() const;

		void set_max_attempts(int p_max_attempts);
		int get_max_attempts() const;
		bool get_last_generation_succeeded() const;
		int get_last_generation_attempts() const;

		Ref<WFCSchedule> make_schedule(int p_days, int p_seed);
	};

} // namespace godot
