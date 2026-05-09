#include "wfc_scheduler.h"

#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/resource_uid.hpp>
#include <godot_cpp/core/property_info.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <limits>
#include <random>

namespace godot
{

	namespace
	{

		template <typename T>
		int64_t get_resource_identifier(const Ref<T>& p_resource)
		{
			if (p_resource.is_null())
			{
				return 0;
			}

			const String path = p_resource->get_path();
			if (!path.is_empty())
			{
				ResourceLoader* resource_loader = ResourceLoader::get_singleton();
				if (resource_loader != nullptr)
				{
					const int64_t uid = resource_loader->get_resource_uid(path);
					if (uid != ResourceUID::INVALID_ID)
					{
						return uid;
					}
				}
			}

			return static_cast<int64_t>(p_resource->get_instance_id());
		}

		bool action_allows_role(const Ref<ActionResource>& p_action, int p_role)
		{
			if (p_action.is_null())
			{
				return false;
			}

			const TypedArray<int64_t> allowed_roles = p_action->get_allowed_roles();
			if (allowed_roles.is_empty())
			{
				return true;
			}

			for (int64_t i = 0; i < allowed_roles.size(); i++)
			{
				const int64_t role = allowed_roles[i];
				if (role == p_role)
				{
					return true;
				}
			}

			return false;
		}

		int count_location_usage(const WFCScheduleGrid& p_grid, int p_time_index, int64_t p_location_id)
		{
			int usage = 0;
			for (int npc_index = 0; npc_index < p_grid.get_npc_count(); npc_index++)
			{
				const WFCScheduleCell& cell = p_grid.get_cell(npc_index, p_time_index);
				if (cell.is_collapsed() && cell.collapsed_option.location_id == p_location_id)
				{
					usage++;
				}
			}

			return usage;
		}

	} // namespace

	void WFCScheduler::_bind_methods()
	{
		ClassDB::bind_static_method("WFCScheduler", D_METHOD("create", "database"), &WFCScheduler::create);
		ClassDB::bind_method(D_METHOD("set_database", "database"), &WFCScheduler::set_database);
		ClassDB::bind_method(D_METHOD("get_database"), &WFCScheduler::get_database);
		ClassDB::bind_method(D_METHOD("set_max_attempts", "max_attempts"), &WFCScheduler::set_max_attempts);
		ClassDB::bind_method(D_METHOD("get_max_attempts"), &WFCScheduler::get_max_attempts);
		ClassDB::bind_method(D_METHOD("get_last_generation_succeeded"), &WFCScheduler::get_last_generation_succeeded);
		ClassDB::bind_method(D_METHOD("get_last_generation_attempts"), &WFCScheduler::get_last_generation_attempts);

		ClassDB::bind_method(D_METHOD("make_schedule", "days", "seed"), &WFCScheduler::make_schedule, DEFVAL(0));

		ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "database"), "set_database", "get_database");
		ADD_PROPERTY(PropertyInfo(Variant::INT, "max_attempts"), "set_max_attempts", "get_max_attempts");
		ADD_PROPERTY(PropertyInfo(Variant::BOOL, "last_generation_succeeded"), "", "get_last_generation_succeeded");
		ADD_PROPERTY(PropertyInfo(Variant::INT, "last_generation_attempts"), "", "get_last_generation_attempts");
	}

	Ref<WFCScheduler> WFCScheduler::create(const Ref<WFCDatabase>& p_database)
	{
		Ref<WFCScheduler> scheduler;
		scheduler.instantiate();
		scheduler->set_database(p_database);
		return scheduler;
	}

	void WFCScheduler::set_database(const Ref<WFCDatabase>& p_database)
	{
		database = p_database;
	}

	Ref<WFCDatabase> WFCScheduler::get_database() const
	{
		return database;
	}

	void WFCScheduler::set_max_attempts(int p_max_attempts)
	{
		max_attempts = p_max_attempts < 1 ? 1 : p_max_attempts;
	}

	int WFCScheduler::get_max_attempts() const
	{
		return max_attempts;
	}

	bool WFCScheduler::get_last_generation_succeeded() const
	{
		return last_generation_succeeded;
	}

	int WFCScheduler::get_last_generation_attempts() const
	{
		return last_generation_attempts;
	}

	TypedArray<ActionResource> WFCScheduler::collect_database_actions() const
	{
		TypedArray<ActionResource> actions;
		if (database.is_null())
		{
			return actions;
		}

		const TypedDictionary<int64_t, ActionResource> actions_by_id = database->get_actions_by_id();
		const Array keys = actions_by_id.keys();
		for (int64_t i = 0; i < keys.size(); i++)
		{
			Ref<ActionResource> action = actions_by_id[keys[i]];
			if (action.is_valid())
			{
				actions.append(action);
			}
		}

		return actions;
	}

	HashSet<int64_t> WFCScheduler::collect_initial_effects(const Ref<NPCResource>& p_npc) const
	{
		HashSet<int64_t> effects;
		if (p_npc.is_null())
		{
			return effects;
		}

		const TypedArray<EffectResource> current_effects = p_npc->get_current_effects();
		for (int64_t i = 0; i < current_effects.size(); i++)
		{
			Ref<EffectResource> effect = current_effects[i];
			if (effect.is_null() || effect->get_scope() != EffectResource::NPC_LOCAL)
			{
				continue;
			}

			const int64_t effect_id = get_effect_id(effect);
			if (effect_id != ResourceUID::INVALID_ID)
			{
				effects.insert(effect_id);
			}
		}

		return effects;
	}

	HashSet<int64_t> WFCScheduler::collect_initial_global_effects() const
	{
		HashSet<int64_t> effects;
		if (database.is_null() || database->get_global_state().is_null())
		{
			return effects;
		}

		const TypedArray<EffectResource> global_effects = database->get_global_state()->get_global_effects();
		for (int64_t i = 0; i < global_effects.size(); i++)
		{
			Ref<EffectResource> effect = global_effects[i];
			if (effect.is_null() || effect->get_scope() != EffectResource::GLOBAL)
			{
				continue;
			}

			const int64_t effect_id = get_effect_id(effect);
			if (effect_id != ResourceUID::INVALID_ID)
			{
				effects.insert(effect_id);
			}
		}

		return effects;
	}

	void WFCScheduler::initialize_effect_timelines(WFCScheduleGrid& p_grid,
												   const TypedArray<NPCResource>& p_npcs) const
	{
		for (int npc_index = 0; npc_index < p_grid.get_npc_count(); npc_index++)
		{
			Ref<NPCResource> npc = p_npcs[npc_index];
			const HashSet<int64_t> initial_effects = collect_initial_effects(npc);
			for (int time_index = 0; time_index < p_grid.get_time_count(); time_index++)
			{
				WFCScheduleCell& cell = p_grid.get_cell(npc_index, time_index);
				cell.local_effects_before = initial_effects;
				cell.local_effects_after.clear();
			}
		}

		p_grid.initialize_global_effects(collect_initial_global_effects());
	}

	bool WFCScheduler::apply_predefined_actions(WFCScheduleGrid& p_grid, const TypedArray<NPCResource>& p_npcs,
												int p_total_slots) const
	{
		for (int npc_index = 0; npc_index < p_grid.get_npc_count(); npc_index++)
		{
			Ref<NPCResource> npc = p_npcs[npc_index];
			if (npc.is_null())
			{
				continue;
			}

			const TypedArray<PredefinedActionResource> predefined_actions = npc->get_predefined_actions();
			for (int64_t predefined_index = 0; predefined_index < predefined_actions.size(); predefined_index++)
			{
				Ref<PredefinedActionResource> predefined_action = predefined_actions[predefined_index];
				if (predefined_action.is_null() || predefined_action->get_action().is_null())
				{
					UtilityFunctions::print("WFC scheduler attempt failed: invalid predefined action at npc ",
											npc_index);
					return false;
				}

				const int start_time_slot = predefined_action->get_start_time_slot();
				const int duration = predefined_action->get_duration();
				if (start_time_slot < 0 || duration < 1)
				{
					UtilityFunctions::print("WFC scheduler attempt failed: invalid predefined action timing at npc ",
											npc_index);
					return false;
				}

				const int repeat_count =
					predefined_action->get_repeat_daily() ? ((p_total_slots + SLOTS_PER_DAY - 1) / SLOTS_PER_DAY) : 1;
				for (int repeat_index = 0; repeat_index < repeat_count; repeat_index++)
				{
					const int first_slot =
						predefined_action->get_repeat_daily() ? repeat_index * SLOTS_PER_DAY + start_time_slot
															  : start_time_slot;

					for (int offset = 0; offset < duration; offset++)
					{
						const int time_index = first_slot + offset;
						if (time_index < 0 || time_index >= p_total_slots)
						{
							continue;
						}

						WFCScheduleCell& cell = p_grid.get_cell(npc_index, time_index);
						if (cell.is_collapsed())
						{
							const int64_t existing_action_id = get_resource_identifier(cell.collapsed_action);
							const int64_t predefined_action_id = get_resource_identifier(predefined_action->get_action());
							if (existing_action_id != predefined_action_id)
							{
								UtilityFunctions::print("WFC scheduler attempt failed: conflicting predefined actions at npc ",
														npc_index, ", time slot ", time_index);
								return false;
							}

							continue;
						}

						cell.collapse_to(predefined_action->get_action());
						p_grid.mark_time_dirty(time_index);
					}
				}
			}
		}

		for (int time_index = 0; time_index < p_grid.get_time_count(); time_index++)
		{
			bool has_collapsed_cell_at_time = false;
			for (int npc_index = 0; npc_index < p_grid.get_npc_count(); npc_index++)
			{
				if (p_grid.get_cell(npc_index, time_index).is_collapsed())
				{
					has_collapsed_cell_at_time = true;
					p_grid.propagate_effects_forward(npc_index, time_index);
				}
			}

			if (has_collapsed_cell_at_time)
			{
				p_grid.propagate_global_effects_forward(time_index);
			}
		}

		p_grid.update_requirements();

		return validate_collapsed_cells(p_grid, p_npcs);
	}

	bool WFCScheduler::validate_collapsed_cells(const WFCScheduleGrid& p_grid,
											   const TypedArray<NPCResource>& p_npcs) const
	{
		for (int time_index = 0; time_index < p_grid.get_time_count(); time_index++)
		{
			for (int npc_index = 0; npc_index < p_grid.get_npc_count(); npc_index++)
			{
				const WFCScheduleCell& cell = p_grid.get_cell(npc_index, time_index);
				if (!cell.is_collapsed())
				{
					continue;
				}

				Ref<NPCResource> npc = p_npcs[npc_index];
				if (npc.is_null() || !action_allows_role(cell.collapsed_action, npc->get_role()))
				{
					UtilityFunctions::print("WFC scheduler attempt failed: predefined action role mismatch at npc ",
											npc_index, ", time slot ", time_index);
					return false;
				}

				if (!are_required_effects_satisfied(cell.collapsed_action, cell.local_effects_before,
													p_grid.get_global_effects_before(time_index)))
				{
					UtilityFunctions::print("WFC scheduler attempt failed: predefined action prerequisites are not met at npc ",
											npc_index, ", time slot ", time_index);
					print_effects(cell.local_effects_before);
					print_line(cell.collapsed_action->get_display_name());
					print_effects(p_grid.get_global_effects_before(time_index));
					return false;
				}

				if (!are_future_required_effects_preserved(cell.collapsed_action, cell.local_effects_before,
														   cell.local_effects_after, EffectResource::NPC_LOCAL))
				{
					UtilityFunctions::print("WFC scheduler attempt failed: predefined action breaks future local prerequisites at npc ",
											npc_index, ", time slot ", time_index);
					print_effects(cell.local_effects_before);
					print_line(cell.collapsed_action->get_display_name());
					print_effects(cell.local_effects_after);
					return false;
				}

			}

			if (!p_grid.are_global_requirements_preserved(time_index))
			{
				UtilityFunctions::print("WFC scheduler attempt failed: predefined actions break future global prerequisites at time slot ",
										time_index);
				print_effects(p_grid.compute_resulting_global_effects(time_index));
				print_effects(p_grid.get_global_effects_after(time_index));
				return false;
			}
		}

		return true;
	}

	Vector<WFCScheduleOption> WFCScheduler::generate_options_for_cell(const WFCScheduleGrid& p_grid,
																	  const TypedArray<NPCResource>& p_npcs,
																	  const TypedArray<ActionResource>& p_actions,
																	  int p_npc_index, int p_time_index) const
	{
		Vector<WFCScheduleOption> options;

		Ref<NPCResource> npc = p_npcs[p_npc_index];
		if (npc.is_null())
		{
			return options;
		}

		const WFCScheduleCell& cell = p_grid.get_cell(p_npc_index, p_time_index);
		const int npc_role = npc->get_role();

		for (int64_t action_index = 0; action_index < p_actions.size(); action_index++)
		{
			Ref<ActionResource> action = p_actions[action_index];
			if (action.is_null())
			{
				continue;
			}

			if (!action_allows_role(action, npc_role))
			{
				continue;
			}

			if (!are_required_effects_satisfied(action, cell.local_effects_before,
												p_grid.get_global_effects_before(p_time_index)))
			{
				continue;
			}

			if (!are_future_required_effects_preserved(action, cell.local_effects_before, cell.local_effects_after,
													   EffectResource::NPC_LOCAL))
			{
				continue;
			}

			if (!p_grid.would_preserve_global_requirements(p_time_index, action))
			{
				continue;
			}

			const TypedArray<LocationResource> locations = action->get_possible_locations();
			for (int64_t location_index = 0; location_index < locations.size(); location_index++)
			{
				Ref<LocationResource> location = locations[location_index];
				if (location.is_null())
				{
					continue;
				}

				const int64_t location_id = database->get_resource_id_by_name(location->get_display_name());
				if (count_location_usage(p_grid, p_time_index, location_id) >= location->get_max_people())
				{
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

	bool WFCScheduler::regenerate_domains(WFCScheduleGrid& p_grid, const TypedArray<NPCResource>& p_npcs,
										  const TypedArray<ActionResource>& p_actions) const
	{
		for (int time_index = 0; time_index < p_grid.get_time_count(); time_index++)
		{
			for (int npc_index = 0; npc_index < p_grid.get_npc_count(); npc_index++)
			{
				WFCScheduleCell& cell = p_grid.get_cell(npc_index, time_index);

				if (cell.is_collapsed())
				{
					continue;
				}

				if (!cell.is_dirty)
				{
					continue;
				}

				cell.possible_options = generate_options_for_cell(p_grid, p_npcs, p_actions, npc_index, time_index);
				cell.is_dirty = false;

				if (cell.possible_options.is_empty())
				{
					UtilityFunctions::print("WFC scheduler attempt failed: zero valid options at npc ", npc_index,
											", time slot ", time_index);
					return false;
				}
			}
		}

		return true;
	}

	bool WFCScheduler::run_attempt(WFCScheduleGrid& p_grid, const TypedArray<NPCResource>& p_npcs,
								   const TypedArray<ActionResource>& p_actions, int p_total_slots, int p_seed) const
	{
		p_grid.initialize(static_cast<int>(p_npcs.size()), p_total_slots);
		initialize_effect_timelines(p_grid, p_npcs);
		if (!apply_predefined_actions(p_grid, p_npcs, p_total_slots))
		{
			return false;
		}

		std::mt19937 rng(static_cast<uint32_t>(p_seed));

		while (true)
		{
			if (!regenerate_domains(p_grid, p_npcs, p_actions))
			{
				return false;
			}

			int best_entropy = std::numeric_limits<int>::max();
			int best_time_index = std::numeric_limits<int>::max();
			Vector<int> candidate_indices;

			for (int time_index = 0; time_index < p_grid.get_time_count(); time_index++)
			{
				for (int npc_index = 0; npc_index < p_grid.get_npc_count(); npc_index++)
				{
					const WFCScheduleCell& cell = p_grid.get_cell(npc_index, time_index);
					if (cell.is_collapsed())
					{
						continue;
					}

					const int entropy = cell.possible_options.size();
					if (entropy < best_entropy || (entropy == best_entropy && time_index < best_time_index))
					{
						best_entropy = entropy;
						best_time_index = time_index;
						candidate_indices.clear();
						candidate_indices.push_back(p_grid.get_index(npc_index, time_index));
					}
					else if (entropy == best_entropy && time_index == best_time_index)
					{
						candidate_indices.push_back(p_grid.get_index(npc_index, time_index));
					}
				}
			}

			if (candidate_indices.is_empty())
			{
				return true;
			}

			std::uniform_int_distribution<int> cell_distribution(0, candidate_indices.size() - 1);
			const int selected_flat_index = candidate_indices[cell_distribution(rng)];
			const int selected_time_index = selected_flat_index / p_grid.get_npc_count();
			const int selected_npc_index = selected_flat_index % p_grid.get_npc_count();

			WFCScheduleCell& cell = p_grid.get_cell(selected_npc_index, selected_time_index);
			if (cell.possible_options.is_empty())
			{
				return false;
			}

			std::uniform_int_distribution<int> option_distribution(0, cell.possible_options.size() - 1);
			const WFCScheduleOption selected_option = cell.possible_options[option_distribution(rng)];
			cell.collapse_to_option(selected_option);
			p_grid.mark_time_dirty(selected_time_index);
			p_grid.propagate_effects_forward(selected_npc_index, selected_time_index);
			p_grid.propagate_required_effects_backward(selected_npc_index, selected_time_index);
			p_grid.propagate_global_effects_forward(selected_time_index);
			p_grid.propagate_global_required_effects_backward(selected_time_index);
		}
	}

	WFCScheduleGrid WFCScheduler::make_schedule_grid(const TypedArray<NPCResource>& p_npcs,
													 const TypedArray<ActionResource>& p_actions, int p_days,
													 int p_seed)
	{
		last_generation_succeeded = false;
		last_generation_attempts = 0;

		WFCScheduleGrid grid;
		const int total_slots = p_days * SLOTS_PER_DAY;
		if (p_npcs.is_empty() || p_actions.is_empty() || p_days < 1)
		{
			UtilityFunctions::print("WFC scheduler failed: missing NPCs, actions, or days.");
			grid.initialize(0, 0);
			return grid;
		}

		for (int attempt = 0; attempt < max_attempts; attempt++)
		{
			last_generation_attempts = attempt + 1;
			const int attempt_seed = p_seed + attempt * 7919;

			if (run_attempt(grid, p_npcs, p_actions, total_slots, attempt_seed))
			{
				last_generation_succeeded = true;
				return grid;
			}
		}

		UtilityFunctions::print("WFC scheduler failed after ", max_attempts, " attempts.");
		grid.initialize(0, 0);
		return grid;
	}
	void WFCScheduler::print_effects(const HashSet<int64_t>& effects) const
	{
		String effects_names{};
		for (int64_t effect_id: effects)
		{
			const Ref<EffectResource> effect = database->get_effect_by_id(effect_id);
			effects_names += effect->get_display_name() + ", ";
		}
		print_line(effects_names);
	}

	Ref<WFCSchedule> WFCScheduler::grid_to_schedule(const WFCScheduleGrid& p_grid) const
	{
		Ref<WFCSchedule> schedule;
		schedule.instantiate();
		schedule->initialize(p_grid.get_npc_count(), p_grid.get_time_count());

		for (int npc_index = 0; npc_index < p_grid.get_npc_count(); npc_index++)
		{
			for (int time_index = 0; time_index < p_grid.get_time_count(); time_index++)
			{
				const WFCScheduleCell& cell = p_grid.get_cell(npc_index, time_index);

				Ref<WFCScheduledAction> scheduled_action;
				scheduled_action.instantiate();
				scheduled_action->set_action(cell.collapsed_action);
				scheduled_action->set_location(cell.collapsed_location);
				schedule->set(npc_index, time_index, scheduled_action);
			}
		}

		return schedule;
	}

	Ref<WFCSchedule> WFCScheduler::make_schedule(int p_days, int p_seed)
	{
		TypedArray<NPCResource> npcs;
		if (database.is_null())
		{
			UtilityFunctions::print("WFC scheduler failed: database is not set.");
			last_generation_succeeded = false;
			last_generation_attempts = 0;
			Ref<WFCSchedule> empty_schedule;
			empty_schedule.instantiate();
			empty_schedule->initialize(0, 0);
			return empty_schedule;
		}

		const TypedDictionary<int64_t, NPCResource> npcs_by_id = database->get_npcs_by_id();
		const Array keys = npcs_by_id.keys();
		for (int64_t i = 0; i < keys.size(); i++)
		{
			Ref<NPCResource> npc = npcs_by_id[keys[i]];
			if (npc.is_valid())
			{
				npcs.append(npc);
			}
		}

		return grid_to_schedule(make_schedule_grid(npcs, collect_database_actions(), p_days, p_seed));
	}

} // namespace godot
