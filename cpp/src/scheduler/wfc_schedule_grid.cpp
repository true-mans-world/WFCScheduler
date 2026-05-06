#include "wfc_schedule_grid.h"

#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/resource_uid.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot
{
	namespace
	{
		bool are_effect_sets_equal(const HashSet<int64_t>& p_a, const HashSet<int64_t>& p_b)
		{
			if (p_a.size() != p_b.size())
			{
				return false;
			}

			for (const int64_t& effect_id : p_a)
			{
				if (!p_b.has(effect_id))
				{
					return false;
				}
			}

			return true;
		}

		HashSet<int64_t> collect_required_effects(Ref<ActionResource> p_action,
												  WFCEffectResource::EffectScope p_scope)
		{
			HashSet<int64_t> effects;
			if (p_action.is_null())
			{
				return effects;
			}

			const TypedArray<WFCEffectResource> required_effects = p_action->get_required_effects();
			for (int64_t i = 0; i < required_effects.size(); i++)
			{
				Ref<WFCEffectResource> effect = required_effects[i];
				if (effect.is_null() || effect->get_scope() != p_scope)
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

		HashSet<int64_t> apply_effects(const HashSet<int64_t>& p_before, Ref<ActionResource> p_action,
									   WFCEffectResource::EffectScope p_scope)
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
				if (effect.is_null() || effect->get_scope() != p_scope)
				{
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
				if (effect.is_null() || effect->get_scope() != p_scope)
				{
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
	} // namespace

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

	HashSet<int64_t> collect_required_local_effects(Ref<ActionResource> p_action)
	{
		return collect_required_effects(p_action, WFCEffectResource::NPC_LOCAL);
	}

	HashSet<int64_t> collect_required_global_effects(Ref<ActionResource> p_action)
	{
		return collect_required_effects(p_action, WFCEffectResource::GLOBAL);
	}

	HashSet<int64_t> apply_local_effects(const HashSet<int64_t>& p_before, Ref<ActionResource> p_action)
	{
		return apply_effects(p_before, p_action, WFCEffectResource::NPC_LOCAL);
	}

	HashSet<int64_t> apply_global_effects(const HashSet<int64_t>& p_before, Ref<ActionResource> p_action)
	{
		return apply_effects(p_before, p_action, WFCEffectResource::GLOBAL);
	}

	bool are_future_required_effects_preserved(Ref<ActionResource> p_action,
											   const HashSet<int64_t>& p_effects_before,
											   const HashSet<int64_t>& p_required_effects_after,
											   WFCEffectResource::EffectScope p_scope)
	{
		const HashSet<int64_t> resulting_effects = apply_effects(p_effects_before, p_action, p_scope);
		for (const int64_t& effect_id : p_required_effects_after)
		{
			if (!resulting_effects.has(effect_id))
			{
				return false;
			}
		}

		return true;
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
		possible_options.clear();
		is_dirty = false;
	}

	void WFCScheduleCell::collapse_to_option(const WFCScheduleOption& p_option)
	{
		collapsed = true;
		collapsed_action = p_option.action;
		collapsed_location = p_option.location;
		collapsed_option = p_option;
		possible_options.clear();
		possible_options.push_back(p_option);
		is_dirty = false;
	}

	HashSet<int64_t> WFCScheduleCell::compute_resulting_local_effects() const
	{
		return apply_local_effects(local_effects_before, collapsed_action);
	}

	void WFCScheduleGrid::initialize(int p_npc_count, int p_time_count)
	{
		npc_count = p_npc_count > 0 ? p_npc_count : 0;
		time_count = p_time_count > 0 ? p_time_count : 0;

		cells.clear();
		cells.resize(npc_count * time_count);
		global_effects_before.clear();
		global_effects_before.resize(time_count);
		global_effects_after.clear();
		global_effects_after.resize(time_count);

		for (int time_index = 0; time_index < time_count; time_index++)
		{
			for (int npc_index = 0; npc_index < npc_count; npc_index++)
			{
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
			}
		}
	}

	void WFCScheduleGrid::initialize_global_effects(const HashSet<int64_t>& p_global_effects)
	{
		for (int time_index = 0; time_index < time_count; time_index++)
		{
			global_effects_before.write[time_index] = p_global_effects;
			global_effects_after.write[time_index].clear();
			mark_time_dirty(time_index);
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

	const HashSet<int64_t>& WFCScheduleGrid::get_global_effects_before(int p_time_index) const
	{
		return global_effects_before[p_time_index];
	}

	const HashSet<int64_t>& WFCScheduleGrid::get_global_effects_after(int p_time_index) const
	{
		return global_effects_after[p_time_index];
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

		HashSet<int64_t> effects = cell.compute_resulting_local_effects();
		for (int time_index = p_time_index + 1; time_index < time_count; time_index++)
		{
			WFCScheduleCell& future_cell = get_cell(p_npc_index, time_index);
			if (are_effect_sets_equal(future_cell.local_effects_before, effects))
			{
				break;
			}

			future_cell.local_effects_before = effects;
			future_cell.is_dirty = true;

			if (future_cell.is_collapsed())
			{
				effects = future_cell.compute_resulting_local_effects();
			}
		}
	}

	void WFCScheduleGrid::propagate_required_effects_backward(int p_npc_index, int p_time_index)
	{
		if (p_time_index <= 0 || p_time_index >= time_count || p_npc_index < 0 || p_npc_index >= npc_count)
		{
			return;
		}

		const WFCScheduleCell& cell = get_cell(p_npc_index, p_time_index);
		if (!cell.is_collapsed())
		{
			return;
		}

		const HashSet<int64_t> required_effects = collect_required_local_effects(cell.collapsed_action);
		if (required_effects.is_empty())
		{
			return;
		}

		for (int time_index = p_time_index - 1; time_index >= 0; time_index--)
		{
			WFCScheduleCell& earlier_cell = get_cell(p_npc_index, time_index);
			bool already_has_all_required_effects = true;
			for (const int64_t& effect_id : required_effects)
			{
				if (!earlier_cell.local_effects_after.has(effect_id))
				{
					already_has_all_required_effects = false;
					earlier_cell.local_effects_after.insert(effect_id);
					earlier_cell.is_dirty = true;
				}
			}

			if (already_has_all_required_effects)
			{
				break;
			}
		}
	}

	void WFCScheduleGrid::propagate_global_effects_forward(int p_time_index)
	{
		if (p_time_index < 0 || p_time_index + 1 >= time_count)
		{
			return;
		}

		HashSet<int64_t> effects = global_effects_before[p_time_index];
		for (int time_index = p_time_index; time_index + 1 < time_count; time_index++)
		{
			for (int npc_index = 0; npc_index < npc_count; npc_index++)
			{
				const WFCScheduleCell& cell = get_cell(npc_index, time_index);
				if (cell.is_collapsed())
				{
					effects = apply_global_effects(effects, cell.collapsed_action);
				}
			}

			if (!are_effect_sets_equal(global_effects_before[time_index + 1], effects))
			{
				global_effects_before.write[time_index + 1] = effects;
				mark_time_dirty(time_index + 1);
			}
			else
			{
				break;
			}
		}
	}

	void WFCScheduleGrid::propagate_global_required_effects_backward(int p_time_index)
	{
		if (p_time_index <= 0 || p_time_index >= time_count)
		{
			return;
		}

		HashSet<int64_t> required_effects;
		for (int npc_index = 0; npc_index < npc_count; npc_index++)
		{
			const WFCScheduleCell& cell = get_cell(npc_index, p_time_index);
			if (!cell.is_collapsed())
			{
				continue;
			}

			const HashSet<int64_t> cell_required_effects = collect_required_global_effects(cell.collapsed_action);
			for (const int64_t& effect_id : cell_required_effects)
			{
				required_effects.insert(effect_id);
			}
		}

		if (required_effects.is_empty())
		{
			return;
		}

		for (int time_index = p_time_index - 1; time_index >= 0; time_index--)
		{
			bool already_has_all_required_effects = true;
			for (const int64_t& effect_id : required_effects)
			{
				if (!global_effects_after.write[time_index].has(effect_id))
				{
					global_effects_after.write[time_index].insert(effect_id);
					already_has_all_required_effects = false;
				}
			}

			if (already_has_all_required_effects)
			{
				break;
			}

			mark_time_dirty(time_index);
		}
	}

	void WFCScheduleGrid::mark_time_dirty(int p_time_index)
	{
		if (p_time_index < 0 || p_time_index >= time_count)
		{
			return;
		}

		for (int npc_index = 0; npc_index < npc_count; npc_index++)
		{
			WFCScheduleCell& cell = get_cell(npc_index, p_time_index);
			if (!cell.is_collapsed())
			{
				cell.is_dirty = true;
			}
		}
	}

} // namespace godot
