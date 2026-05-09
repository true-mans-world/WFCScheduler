#include "wfc_schedule_test.h"

#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/core/property_info.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <algorithm>
#include <chrono>
#include <vector>

namespace godot
{

	namespace
	{

		std::vector<int64_t> collect_sorted_npc_ids(const Ref<WFCDatabase>& p_database)
		{
			std::vector<int64_t> ids;
			if (p_database.is_null())
			{
				return ids;
			}

			const TypedDictionary<int64_t, NPCResource> npcs_by_id = p_database->get_npcs_by_id();
			const Array keys = npcs_by_id.keys();
			ids.reserve(static_cast<size_t>(keys.size()));

			for (int64_t i = 0; i < keys.size(); i++)
			{
				ids.push_back(static_cast<int64_t>(keys[i]));
			}

			std::sort(ids.begin(), ids.end());
			return ids;
		}

		int64_t get_elapsed_usec(const std::chrono::steady_clock::time_point& p_start_time)
		{
			const auto elapsed = std::chrono::steady_clock::now() - p_start_time;
			return std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count();
		}

	} // namespace

	void WFCScheduleTest::_bind_methods()
	{
		ClassDB::bind_static_method("WFCScheduleTest", D_METHOD("create", "database"), &WFCScheduleTest::create);
		ClassDB::bind_method(D_METHOD("set_database", "database"), &WFCScheduleTest::set_database);
		ClassDB::bind_method(D_METHOD("get_database"), &WFCScheduleTest::get_database);
		ClassDB::bind_method(D_METHOD("set_max_attempts", "max_attempts"), &WFCScheduleTest::set_max_attempts);
		ClassDB::bind_method(D_METHOD("get_max_attempts"), &WFCScheduleTest::get_max_attempts);
		ClassDB::bind_method(D_METHOD("run_npc_count_tests", "csv_file_path", "days", "seed"),
							 &WFCScheduleTest::run_npc_count_tests, DEFVAL(1), DEFVAL(0));

		ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "database"), "set_database", "get_database");
		ADD_PROPERTY(PropertyInfo(Variant::INT, "max_attempts"), "set_max_attempts", "get_max_attempts");
	}

	Ref<WFCScheduleTest> WFCScheduleTest::create(const Ref<WFCDatabase>& p_database)
	{
		Ref<WFCScheduleTest> test;
		test.instantiate();
		test->set_database(p_database);
		return test;
	}

	void WFCScheduleTest::set_database(const Ref<WFCDatabase>& p_database)
	{
		database = p_database;
	}

	Ref<WFCDatabase> WFCScheduleTest::get_database() const
	{
		return database;
	}

	void WFCScheduleTest::set_max_attempts(int p_max_attempts)
	{
		max_attempts = p_max_attempts < 1 ? 1 : p_max_attempts;
	}

	int WFCScheduleTest::get_max_attempts() const
	{
		return max_attempts;
	}

	Ref<WFCDatabase> WFCScheduleTest::make_database_subset(int p_npc_count) const
	{
		Ref<WFCDatabase> subset;
		subset.instantiate();

		if (database.is_null() || p_npc_count < 1)
		{
			return subset;
		}

		subset->set_actions_by_id(database->get_actions_by_id());
		subset->set_actions_by_name(database->get_actions_by_name());
		subset->set_locations_by_id(database->get_locations_by_id());
		subset->set_locations_by_name(database->get_locations_by_name());
		subset->set_effects_by_id(database->get_effects_by_id());
		subset->set_effects_by_name(database->get_effects_by_name());
		subset->set_global_state(database->get_global_state());

		TypedDictionary<int64_t, NPCResource> subset_npcs_by_id;
		TypedDictionary<String, NPCResource> subset_npcs_by_name;
		const TypedDictionary<int64_t, NPCResource> npcs_by_id = database->get_npcs_by_id();
		const std::vector<int64_t> npc_ids = collect_sorted_npc_ids(database);
		const int selected_count = std::min(p_npc_count, static_cast<int>(npc_ids.size()));

		for (int i = 0; i < selected_count; i++)
		{
			const int64_t npc_id = npc_ids[static_cast<size_t>(i)];
			Ref<NPCResource> npc = npcs_by_id[npc_id];
			if (npc.is_null())
			{
				continue;
			}

			subset_npcs_by_id[npc_id] = npc;
			if (!npc->get_display_name().is_empty())
			{
				subset_npcs_by_name[npc->get_display_name()] = npc;
			}
		}

		subset->set_npcs_by_id(subset_npcs_by_id);
		subset->set_npcs_by_name(subset_npcs_by_name);
		return subset;
	}

	Dictionary WFCScheduleTest::run_npc_count_tests(const String& p_csv_file_path, int p_days, int p_seed)
	{
		Dictionary result;
		Array rows;

		result["success"] = false;
		result["csv_file_path"] = p_csv_file_path;
		result["rows"] = rows;

		if (database.is_null())
		{
			result["error"] = "Database is not set.";
			return result;
		}

		const std::vector<int64_t> npc_ids = collect_sorted_npc_ids(database);
		if (npc_ids.empty() || database->get_actions_by_id().is_empty() || p_days < 1)
		{
			result["error"] = "Missing NPCs, actions, or days.";
			return result;
		}

		Ref<FileAccess> csv_file = FileAccess::open(p_csv_file_path, FileAccess::WRITE);
		if (csv_file.is_null())
		{
			result["error"] = String("Could not open CSV file for writing: ") + p_csv_file_path;
			return result;
		}

		csv_file->store_line("number_of_npcs,number_of_time_slots,total_time_usec,total_attempts,average_time_per_attempt_usec");

		for (int npc_count = 1; npc_count <= static_cast<int>(npc_ids.size()); npc_count++)
		{
			Ref<WFCScheduler> scheduler;
			scheduler.instantiate();
			scheduler->set_database(make_database_subset(npc_count));
			scheduler->set_max_attempts(max_attempts);

			const auto start_time = std::chrono::steady_clock::now();
			scheduler->make_schedule(p_days, p_seed + npc_count * 104729);
			const int64_t total_time_usec = get_elapsed_usec(start_time);
			const int total_attempts = scheduler->get_last_generation_attempts();
			const double average_time_per_attempt_usec =
				total_attempts > 0 ? static_cast<double>(total_time_usec) / static_cast<double>(total_attempts) : 0.0;
			const int number_of_time_slots = p_days * SLOTS_PER_DAY;

			const String csv_row = String::num_int64(npc_count) + "," + String::num_int64(number_of_time_slots) +
								   "," + String::num_int64(total_time_usec) + "," +
								   String::num_int64(total_attempts) + "," +
								   String::num(average_time_per_attempt_usec, 3);
			csv_file->store_line(csv_row);

			Dictionary row;
			row["number_of_npcs"] = npc_count;
			row["number_of_time_slots"] = number_of_time_slots;
			row["total_time_usec"] = total_time_usec;
			row["total_attempts"] = total_attempts;
			row["average_time_per_attempt_usec"] = average_time_per_attempt_usec;
			row["success"] = scheduler->get_last_generation_succeeded();
			rows.append(row);
		}

		result["success"] = true;
		result["rows"] = rows;
		return result;
	}

} // namespace godot
