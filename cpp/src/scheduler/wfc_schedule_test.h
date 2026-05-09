#pragma once

#include "../wfc_database.h"
#include "wfc_scheduler.h"

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/dictionary.hpp>

namespace godot
{

	class WFCScheduleTest : public RefCounted {
		GDCLASS(WFCScheduleTest, RefCounted);

	private:
		static constexpr int SLOTS_PER_DAY = 24;

		Ref<WFCDatabase> database;
		int max_attempts = 50;

		Ref<WFCDatabase> make_database_subset(int p_npc_count) const;

	protected:
		static void _bind_methods();

	public:
		static Ref<WFCScheduleTest> create(const Ref<WFCDatabase>& p_database);

		void set_database(const Ref<WFCDatabase>& p_database);
		Ref<WFCDatabase> get_database() const;

		void set_max_attempts(int p_max_attempts);
		int get_max_attempts() const;

		Dictionary run_npc_count_tests(const String& p_csv_file_path, int p_days, int p_seed);
	};

} // namespace godot
