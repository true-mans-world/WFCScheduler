#include "wfc_schedule_test.h"

#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/core/property_info.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <algorithm>
#include <chrono>
#include <limits>
#include <map>
#include <set>
#include <vector>

namespace godot
{

	namespace
	{
		struct NPCSelectionEntry {
			int64_t id = 0;
			String display_name;
		};

		struct BenchmarkConfiguration {
			String experiment_name;
			int npc_count = 0;
			int days = 0;
			int runs = 0;
		};

		struct BenchmarkAggregate {
			int runs = 0;
			int success_count = 0;
			double total_generation_time_ms = 0.0;
			double min_generation_time_ms = std::numeric_limits<double>::max();
			double max_generation_time_ms = 0.0;
			double total_restart_count = 0.0;
			double total_action_diversity = 0.0;
			double total_time_per_cell_ms = 0.0;

			void add_run(bool p_success, double p_generation_time_ms, int p_restart_count,
						 double p_action_diversity, double p_time_per_cell_ms)
			{
				runs++;
				if (p_success)
				{
					success_count++;
				}

				total_generation_time_ms += p_generation_time_ms;
				min_generation_time_ms = std::min(min_generation_time_ms, p_generation_time_ms);
				max_generation_time_ms = std::max(max_generation_time_ms, p_generation_time_ms);
				total_restart_count += static_cast<double>(p_restart_count);
				total_action_diversity += p_action_diversity;
				total_time_per_cell_ms += p_time_per_cell_ms;
			}
		};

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

		std::vector<int64_t> collect_balanced_npc_ids(const Ref<WFCDatabase>& p_database, int p_npc_count)
		{
			std::vector<int64_t> selected_ids;
			if (p_database.is_null() || p_npc_count < 1)
			{
				return selected_ids;
			}

			std::map<int, std::vector<NPCSelectionEntry>> npcs_by_role;
			const TypedDictionary<int64_t, NPCResource> npcs_by_id = p_database->get_npcs_by_id();
			const Array keys = npcs_by_id.keys();
			for (int64_t i = 0; i < keys.size(); i++)
			{
				const int64_t npc_id = static_cast<int64_t>(keys[i]);
				const Ref<NPCResource> npc = npcs_by_id[npc_id];
				if (npc.is_null())
				{
					continue;
				}

				NPCSelectionEntry entry;
				entry.id = npc_id;
				entry.display_name = npc->get_display_name();
				npcs_by_role[npc->get_role()].push_back(entry);
			}

			for (auto& role_group : npcs_by_role)
			{
				std::sort(role_group.second.begin(), role_group.second.end(),
						  [](const NPCSelectionEntry& p_left, const NPCSelectionEntry& p_right) {
							  if (p_left.display_name == p_right.display_name)
							  {
								  return p_left.id < p_right.id;
							  }

							  return p_left.display_name < p_right.display_name;
						  });
			}

			int valid_npc_count = 0;
			for (const auto& role_group : npcs_by_role)
			{
				valid_npc_count += static_cast<int>(role_group.second.size());
			}

			const int selected_count = std::min(p_npc_count, valid_npc_count);
			selected_ids.reserve(static_cast<size_t>(selected_count));
			std::map<int, size_t> next_index_by_role;

			while (static_cast<int>(selected_ids.size()) < selected_count)
			{
				bool selected_this_round = false;
				for (const auto& role_group : npcs_by_role)
				{
					size_t& next_index = next_index_by_role[role_group.first];
					if (next_index >= role_group.second.size())
					{
						continue;
					}

					selected_ids.push_back(role_group.second[next_index].id);
					next_index++;
					selected_this_round = true;

					if (static_cast<int>(selected_ids.size()) >= selected_count)
					{
						break;
					}
				}

				if (!selected_this_round)
				{
					break;
				}
			}

			return selected_ids;
		}

		TypedArray<NPCResource> collect_npcs_in_scheduler_order(const Ref<WFCDatabase>& p_database)
		{
			TypedArray<NPCResource> npcs;
			if (p_database.is_null())
			{
				return npcs;
			}

			const TypedDictionary<int64_t, NPCResource> npcs_by_id = p_database->get_npcs_by_id();
			const Array keys = npcs_by_id.keys();
			for (int64_t i = 0; i < keys.size(); i++)
			{
				Ref<NPCResource> npc = npcs_by_id[keys[i]];
				if (npc.is_valid())
				{
					npcs.append(npc);
				}
			}

			return npcs;
		}

		int64_t get_elapsed_msec(const std::chrono::steady_clock::time_point& p_start_time)
		{
			const auto elapsed = std::chrono::steady_clock::now() - p_start_time;
			return std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
		}

		int64_t get_elapsed_usec(const std::chrono::steady_clock::time_point& p_start_time)
		{
			const auto elapsed = std::chrono::steady_clock::now() - p_start_time;
			return std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count();
		}

		String bool_to_csv(bool p_value)
		{
			return p_value ? "true" : "false";
		}

		String num_to_csv(double p_value)
		{
			return String::num(p_value, 4);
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
		ClassDB::bind_method(D_METHOD("run_thesis_benchmark", "results_csv_file_path", "summary_csv_file_path", "seed"),
							 &WFCScheduleTest::run_thesis_benchmark, DEFVAL(1000));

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
		const std::vector<int64_t> npc_ids = collect_balanced_npc_ids(database, p_npc_count);
		const int selected_count = static_cast<int>(npc_ids.size());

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

	bool WFCScheduleTest::is_predefined_slot(const Ref<NPCResource>& p_npc, int p_time_slot) const
	{
		if (p_npc.is_null() || p_time_slot < 0)
		{
			return false;
		}

		const TypedArray<PredefinedActionResource> predefined_actions = p_npc->get_predefined_actions();
		for (int64_t predefined_index = 0; predefined_index < predefined_actions.size(); predefined_index++)
		{
			const Ref<PredefinedActionResource> predefined_action = predefined_actions[predefined_index];
			if (predefined_action.is_null())
			{
				continue;
			}

			const int start = predefined_action->get_start_time_slot();
			const int duration = predefined_action->get_duration();
			if (duration < 1)
			{
				continue;
			}

			if (predefined_action->get_repeat_daily())
			{
				const int local_slot = p_time_slot % SLOTS_PER_DAY;
				if (local_slot >= start && local_slot < start + duration)
				{
					return true;
				}
			}
			else if (p_time_slot >= start && p_time_slot < start + duration)
			{
				return true;
			}
		}

		return false;
	}

	double WFCScheduleTest::calculate_action_diversity(const Ref<WFCSchedule>& p_schedule,
													   const TypedArray<NPCResource>& p_npcs,
													   int p_available_free_actions,
													   int& r_unique_free_actions_used) const
	{
		r_unique_free_actions_used = 0;
		if (p_schedule.is_null() || p_available_free_actions < 1)
		{
			return 0.0;
		}

		std::set<String> unique_action_names;
		const int npc_count = std::min(p_schedule->get_number_of_npcs(), static_cast<int>(p_npcs.size()));
		const int time_slots = p_schedule->get_number_of_hours();

		for (int npc_index = 0; npc_index < npc_count; npc_index++)
		{
			const Ref<NPCResource> npc = p_npcs[npc_index];
			for (int time_index = 0; time_index < time_slots; time_index++)
			{
				if (is_predefined_slot(npc, time_index))
				{
					continue;
				}

				const Ref<WFCScheduledAction> scheduled_action = p_schedule->get(npc_index, time_index);
				if (scheduled_action.is_null())
				{
					continue;
				}

				const Ref<ActionResource> action = scheduled_action->get_action();
				if (action.is_null())
				{
					continue;
				}

				unique_action_names.insert(action->get_display_name());
			}
		}

		r_unique_free_actions_used = static_cast<int>(unique_action_names.size());
		return static_cast<double>(r_unique_free_actions_used) / static_cast<double>(p_available_free_actions);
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

		csv_file->store_line("number_of_npcs,number_of_time_slots,total_time_ms,total_attempts,average_time_per_attempt_ms");

		for (int npc_count = 1; npc_count <= static_cast<int>(npc_ids.size()); npc_count++)
		{
			Ref<WFCScheduler> scheduler;
			scheduler.instantiate();
			scheduler->set_database(make_database_subset(npc_count));
			scheduler->set_max_attempts(max_attempts);

			const auto start_time = std::chrono::steady_clock::now();
			scheduler->make_schedule(p_days, p_seed + npc_count * 104729);
			const int64_t total_time_usec = get_elapsed_msec(start_time);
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

	Dictionary WFCScheduleTest::run_thesis_benchmark(const String& p_results_csv_file_path,
													 const String& p_summary_csv_file_path,
													 int p_seed)
	{
		Dictionary result;
		Array summary_rows;

		result["success"] = false;
		result["results_csv_file_path"] = p_results_csv_file_path;
		result["summary_csv_file_path"] = p_summary_csv_file_path;
		result["total_runs"] = 0;
		result["summary"] = summary_rows;

		if (database.is_null())
		{
			result["error"] = "Database is not set.";
			return result;
		}

		if (p_results_csv_file_path.is_empty() || p_summary_csv_file_path.is_empty())
		{
			result["error"] = "Results and summary CSV file paths must not be empty.";
			return result;
		}

		const std::vector<int64_t> npc_ids = collect_sorted_npc_ids(database);
		const int available_npcs = static_cast<int>(npc_ids.size());
		const int available_actions = static_cast<int>(database->get_actions_by_id().size());
		if (available_npcs < 1 || available_actions < 1)
		{
			result["error"] = "Missing NPCs or actions.";
			return result;
		}

		const std::vector<BenchmarkConfiguration> configurations = {
			{ "population_scalability", 10, 1, 20 },
			{ "population_scalability", 25, 1, 20 },
			{ "population_scalability", 50, 1, 20 },
			{ "population_scalability", 100, 1, 20 },
			{ "time_horizon_scalability", 100, 1, 10 },
			{ "time_horizon_scalability", 100, 2, 10 },
			{ "time_horizon_scalability", 100, 3, 10 },
		};

		int required_npcs = 0;
		for (const BenchmarkConfiguration& configuration : configurations)
		{
			required_npcs = std::max(required_npcs, configuration.npc_count);
		}

		if (available_npcs < required_npcs)
		{
			result["error"] = String("Database has fewer NPCs than required for the thesis benchmark. Required: ") +
							  String::num_int64(required_npcs) + ", available: " + String::num_int64(available_npcs);
			return result;
		}

		Ref<FileAccess> results_file = FileAccess::open(p_results_csv_file_path, FileAccess::WRITE);
		if (results_file.is_null())
		{
			result["error"] = String("Could not open results CSV file for writing: ") + p_results_csv_file_path;
			return result;
		}

		Ref<FileAccess> summary_file = FileAccess::open(p_summary_csv_file_path, FileAccess::WRITE);
		if (summary_file.is_null())
		{
			result["error"] = String("Could not open summary CSV file for writing: ") + p_summary_csv_file_path;
			return result;
		}

		results_file->store_line(
			"experiment_name,npc_count,days,time_slots,run_id,seed,success,generation_time_ms,generation_attempts,"
			"restart_count,unique_free_actions_used,available_free_actions,action_diversity,time_per_cell_ms");
		summary_file->store_line(
			"experiment_name,npc_count,days,time_slots,runs,success_count,success_rate,avg_generation_time_ms,"
			"min_generation_time_ms,max_generation_time_ms,avg_restart_count,avg_action_diversity,"
			"avg_time_per_cell_ms");

		UtilityFunctions::print("WFCScheduleTest thesis benchmark started.");

		const String comma = String(",");
		int total_runs = 0;
		for (const BenchmarkConfiguration& configuration : configurations)
		{
			UtilityFunctions::print("WFCScheduleTest thesis benchmark experiment: ", configuration.experiment_name);

			Ref<WFCDatabase> subset = make_database_subset(configuration.npc_count);
			const TypedArray<NPCResource> subset_npcs = collect_npcs_in_scheduler_order(subset);
			const int available_free_actions = static_cast<int>(subset->get_actions_by_id().size());
			const int time_slots = configuration.days * SLOTS_PER_DAY;
			BenchmarkAggregate aggregate;

			for (int run_id = 0; run_id < configuration.runs; run_id++)
			{
				const int seed = p_seed + configuration.npc_count * 10000 + configuration.days * 1000 + run_id;
				UtilityFunctions::print("WFCScheduleTest thesis benchmark: npc_count=", configuration.npc_count,
										", days=", configuration.days, ", run_id=", run_id);

				Ref<WFCScheduler> scheduler;
				scheduler.instantiate();
				scheduler->set_database(subset);
				scheduler->set_max_attempts(max_attempts);

				const auto start_time = std::chrono::steady_clock::now();
				const Ref<WFCSchedule> schedule = scheduler->make_schedule(configuration.days, seed);
				const int64_t elapsed_usec = get_elapsed_usec(start_time);

				const double generation_time_ms = static_cast<double>(elapsed_usec) / 1000.0;
				const int generation_attempts = scheduler->get_last_generation_attempts();
				const int restart_count = std::max(generation_attempts - 1, 0);
				const bool generation_succeeded = scheduler->get_last_generation_succeeded();

				int unique_free_actions_used = 0;
				const double action_diversity =
					generation_succeeded ?
						calculate_action_diversity(schedule, subset_npcs, available_free_actions,
												   unique_free_actions_used) :
						0.0;
				const double time_per_cell_ms =
					configuration.npc_count > 0 && time_slots > 0 ?
						generation_time_ms / static_cast<double>(configuration.npc_count * time_slots) :
						0.0;

				const String result_row =
					configuration.experiment_name + comma + String::num_int64(configuration.npc_count) + comma +
					String::num_int64(configuration.days) + comma + String::num_int64(time_slots) + comma +
					String::num_int64(run_id) + comma + String::num_int64(seed) + comma +
					bool_to_csv(generation_succeeded) + comma + num_to_csv(generation_time_ms) + comma +
					String::num_int64(generation_attempts) + comma + String::num_int64(restart_count) + comma +
					String::num_int64(unique_free_actions_used) + comma +
					String::num_int64(available_free_actions) + comma + num_to_csv(action_diversity) + comma +
					num_to_csv(time_per_cell_ms);
				results_file->store_line(result_row);

				aggregate.add_run(generation_succeeded, generation_time_ms, restart_count, action_diversity,
								  time_per_cell_ms);
				total_runs++;
			}

			const double runs = aggregate.runs > 0 ? static_cast<double>(aggregate.runs) : 1.0;
			const double success_rate = aggregate.runs > 0 ?
											static_cast<double>(aggregate.success_count) /
												static_cast<double>(aggregate.runs) :
											0.0;
			const double avg_generation_time_ms = aggregate.total_generation_time_ms / runs;
			const double min_generation_time_ms =
				aggregate.runs > 0 ? aggregate.min_generation_time_ms : 0.0;
			const double max_generation_time_ms = aggregate.max_generation_time_ms;
			const double avg_restart_count = aggregate.total_restart_count / runs;
			const double avg_action_diversity = aggregate.total_action_diversity / runs;
			const double avg_time_per_cell_ms = aggregate.total_time_per_cell_ms / runs;

			const String summary_row =
				configuration.experiment_name + comma + String::num_int64(configuration.npc_count) + comma +
				String::num_int64(configuration.days) + comma + String::num_int64(time_slots) + comma +
				String::num_int64(aggregate.runs) + comma + String::num_int64(aggregate.success_count) + comma +
				num_to_csv(success_rate) + comma + num_to_csv(avg_generation_time_ms) + comma +
				num_to_csv(min_generation_time_ms) + comma + num_to_csv(max_generation_time_ms) + comma +
				num_to_csv(avg_restart_count) + comma + num_to_csv(avg_action_diversity) + comma +
				num_to_csv(avg_time_per_cell_ms);
			summary_file->store_line(summary_row);

			Dictionary summary_dictionary;
			summary_dictionary["experiment_name"] = configuration.experiment_name;
			summary_dictionary["npc_count"] = configuration.npc_count;
			summary_dictionary["days"] = configuration.days;
			summary_dictionary["time_slots"] = time_slots;
			summary_dictionary["runs"] = aggregate.runs;
			summary_dictionary["success_count"] = aggregate.success_count;
			summary_dictionary["success_rate"] = success_rate;
			summary_dictionary["avg_generation_time_ms"] = avg_generation_time_ms;
			summary_dictionary["min_generation_time_ms"] = min_generation_time_ms;
			summary_dictionary["max_generation_time_ms"] = max_generation_time_ms;
			summary_dictionary["avg_restart_count"] = avg_restart_count;
			summary_dictionary["avg_action_diversity"] = avg_action_diversity;
			summary_dictionary["avg_time_per_cell_ms"] = avg_time_per_cell_ms;
			summary_rows.append(summary_dictionary);
		}

		UtilityFunctions::print("WFCScheduleTest thesis benchmark summary written to: ", p_summary_csv_file_path);

		result["success"] = true;
		result["total_runs"] = total_runs;
		result["summary"] = summary_rows;
		return result;
	}

} // namespace godot
