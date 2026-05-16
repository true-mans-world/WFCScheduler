#pragma once

#include "../wfc_database.h"
#include "wfc_scheduler.h"

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot
{

	class WFCScheduleTest : public RefCounted {
		GDCLASS(WFCScheduleTest, RefCounted);

	private:
		static constexpr int SLOTS_PER_DAY = 24;

		Ref<WFCDatabase> database;
		int max_attempts = 50;

		Ref<WFCDatabase> make_database_subset(int p_npc_count) const;
		bool is_predefined_slot(const Ref<NPCResource>& p_npc, int p_time_slot) const;
		double calculate_action_diversity(const Ref<WFCSchedule>& p_schedule,
										  const TypedArray<NPCResource>& p_npcs,
										  int p_available_free_actions,
										  int& r_unique_free_actions_used) const;

	protected:
		static void _bind_methods();

	public:
		static Ref<WFCScheduleTest> create(const Ref<WFCDatabase>& p_database);

		void set_database(const Ref<WFCDatabase>& p_database);
		Ref<WFCDatabase> get_database() const;

		void set_max_attempts(int p_max_attempts);
		int get_max_attempts() const;

		Dictionary run_npc_count_tests(const String& p_csv_file_path, int p_days, int p_seed);
		Dictionary run_thesis_benchmark(const String& p_results_csv_file_path,
										const String& p_summary_csv_file_path,
										int p_seed = 1000);
	};

} // namespace godot
