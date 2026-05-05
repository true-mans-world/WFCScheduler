#include "wfc_schedule_grid.h"

#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/resource_uid.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot
{

	int64_t get_effect_id(const Ref<WFCEffectResource>& p_effect)
	{
		if (p_effect.is_null())
		{
			return ResourceUID::INVALID_ID;
		}

		const String path = p_effect->get_path();
		if (path.is_empty())
		{
			return ResourceUID::INVALID_ID;
		}

		ResourceLoader* resource_loader = ResourceLoader::get_singleton();
		ERR_FAIL_NULL_V(resource_loader, ResourceUID::INVALID_ID);

		return resource_loader->get_resource_uid(path);
	}

	bool are_required_effects_satisfied(Ref<ActionResource> p_action, const HashSet<int64_t>& p_local_effects,
										const HashSet<int64_t>& p_global_effects)
	{
		if (p_action.is_null())
		{
			return false;
		}

		const TypedArray<WFCEffectResource> required_effects = p_action->get_required_effects();
		for (int64_t i = 0; i < required_effects.size(); i++)
		{
			Ref<WFCEffectResource> effect = required_effects[i];
			if (effect.is_null())
			{
				continue;
			}

			const int64_t effect_id = get_effect_id(effect);
			if (effect_id == ResourceUID::INVALID_ID)
			{
				return false;
			}

			if (effect->get_scope() == WFCEffectResource::NPC_LOCAL && !p_local_effects.has(effect_id))
			{
				return false;
			}

			if (effect->get_scope() == WFCEffectResource::GLOBAL && !p_global_effects.has(effect_id))
			{
				return false;
			}
		}

		return true;
	}

	HashSet<int64_t> apply_local_effects(const HashSet<int64_t>& p_before, Ref<ActionResource> p_action)
	{
		HashSet<int64_t> after = p_before;
		if (p_action.is_null())
		{
			return after;
		}

		const TypedArray<WFCEffectResource> removed_effects = p_action->get_removed_effects();
		for (int64_t i = 0; i < removed_effects.size(); i++)
		{
			Ref<WFCEffectResource> effect = removed_effects[i];
			if (effect.is_null() || effect->get_scope() != WFCEffectResource::NPC_LOCAL)
			{
				// TODO: Dynamic GLOBAL effects can later be modeled as a per-time-slot global state timeline.
				continue;
			}

			const int64_t effect_id = get_effect_id(effect);
			if (effect_id != ResourceUID::INVALID_ID)
			{
				after.erase(effect_id);
			}
		}

		const TypedArray<WFCEffectResource> produced_effects = p_action->get_produced_effects();
		for (int64_t i = 0; i < produced_effects.size(); i++)
		{
			Ref<WFCEffectResource> effect = produced_effects[i];
			if (effect.is_null() || effect->get_scope() != WFCEffectResource::NPC_LOCAL)
			{
				// TODO: Dynamic GLOBAL effects can later be modeled as a per-time-slot global state timeline.
				continue;
			}

			const int64_t effect_id = get_effect_id(effect);
			if (effect_id != ResourceUID::INVALID_ID)
			{
				after.insert(effect_id);
			}
		}

		return after;
	}

	bool WFCScheduleCell::is_collapsed() const
	{
		return collapsed;
	}

	void WFCScheduleCell::collapse_to(Ref<ActionResource> p_action)
	{
		collapsed = true;
		collapsed_action = p_action;
		collapsed_location = Ref<LocationResource>();
		collapsed_option = WFCScheduleOption();
		collapsed_option.action = p_action;
		possible_actions.clear();
		possible_actions.push_back(p_action);
		possible_options.clear();
	}

	void WFCScheduleCell::collapse_to_option(const WFCScheduleOption& p_option)
	{
		collapsed = true;
		collapsed_action = p_option.action;
		collapsed_location = p_option.location;
		collapsed_option = p_option;
		possible_actions.clear();
		possible_actions.push_back(p_option.action);
		possible_options.clear();
		possible_options.push_back(p_option);
	}

	HashSet<int64_t> WFCScheduleCell::compute_local_effects_after() const
	{
		return apply_local_effects(local_effects_before, collapsed_action);
	}

	void WFCScheduleGrid::initialize(int p_npc_count, int p_time_count)
	{
		npc_count = p_npc_count > 0 ? p_npc_count : 0;
		time_count = p_time_count > 0 ? p_time_count : 0;

		cells.clear();
		cells.resize(npc_count * time_count);

		for (int time_index = 0; time_index < time_count; time_index++)
		{
			for (int npc_index = 0; npc_index < npc_count; npc_index++)
			{
				WFCScheduleCell& cell = get_cell(npc_index, time_index);
				cell = WFCScheduleCell();
				cell.npc_index = npc_index;
				cell.time_index = time_index;
				cell.collapsed = false;
				cell.collapsed_action = Ref<ActionResource>();
				cell.collapsed_location = Ref<LocationResource>();
				cell.collapsed_option = WFCScheduleOption();
				cell.possible_actions.clear();
				cell.possible_options.clear();
				cell.local_effects_before.clear();
			}
		}
	}

	int WFCScheduleGrid::get_index(int p_npc_index, int p_time_index) const
	{
		return p_time_index * npc_count + p_npc_index;
	}

	WFCScheduleCell& WFCScheduleGrid::get_cell(int p_npc_index, int p_time_index)
	{
		return cells.write[get_index(p_npc_index, p_time_index)];
	}

	const WFCScheduleCell& WFCScheduleGrid::get_cell(int p_npc_index, int p_time_index) const
	{
		return cells[get_index(p_npc_index, p_time_index)];
	}

	int WFCScheduleGrid::get_npc_count() const
	{
		return npc_count;
	}

	int WFCScheduleGrid::get_time_count() const
	{
		return time_count;
	}

	void WFCScheduleGrid::propagate_effects_forward(int p_npc_index, int p_time_index)
	{
		if (p_time_index < 0 || p_time_index + 1 >= time_count || p_npc_index < 0 || p_npc_index >= npc_count)
		{
			return;
		}

		const WFCScheduleCell& cell = get_cell(p_npc_index, p_time_index);
		if (!cell.is_collapsed())
		{
			return;
		}

		WFCScheduleCell& next_cell = get_cell(p_npc_index, p_time_index + 1);
		next_cell.local_effects_before = cell.compute_local_effects_after();
	}

} // namespace godot
