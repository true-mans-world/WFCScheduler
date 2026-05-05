#include "wfc_schedule.h"

#include <godot_cpp/core/property_info.hpp>

namespace godot
{

	void WFCScheduledAction::_bind_methods()
	{
		ClassDB::bind_method(D_METHOD("set_action", "action"), &WFCScheduledAction::set_action);
		ClassDB::bind_method(D_METHOD("get_action"), &WFCScheduledAction::get_action);
		ClassDB::bind_method(D_METHOD("set_location", "location"), &WFCScheduledAction::set_location);
		ClassDB::bind_method(D_METHOD("get_location"), &WFCScheduledAction::get_location);

		ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "action", PROPERTY_HINT_RESOURCE_TYPE, "ActionResource"),
					 "set_action", "get_action");
		ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "location", PROPERTY_HINT_RESOURCE_TYPE, "LocationResource"),
					 "set_location", "get_location");
	}

	void WFCScheduledAction::set_action(const Ref<ActionResource>& p_action)
	{
		action = p_action;
	}

	Ref<ActionResource> WFCScheduledAction::get_action() const
	{
		return action;
	}

	void WFCScheduledAction::set_location(const Ref<LocationResource>& p_location)
	{
		location = p_location;
	}

	Ref<LocationResource> WFCScheduledAction::get_location() const
	{
		return location;
	}

	void WFCSchedule::_bind_methods()
	{
		ClassDB::bind_method(D_METHOD("get_number_of_npcs"), &WFCSchedule::get_number_of_npcs);
		ClassDB::bind_method(D_METHOD("get_number_of_hours"), &WFCSchedule::get_number_of_hours);
		ClassDB::bind_method(D_METHOD("get", "npc", "hour"), &WFCSchedule::get);
	}

	void WFCSchedule::initialize(int p_number_of_npcs, int p_number_of_hours)
	{
		number_of_npcs = p_number_of_npcs > 0 ? p_number_of_npcs : 0;
		number_of_hours = p_number_of_hours > 0 ? p_number_of_hours : 0;
		scheduled_actions.clear();
		scheduled_actions.resize(number_of_npcs * number_of_hours);
	}

	void WFCSchedule::set(int p_npc, int p_hour, const Ref<WFCScheduledAction>& p_scheduled_action)
	{
		if (p_npc < 0 || p_npc >= number_of_npcs || p_hour < 0 || p_hour >= number_of_hours)
		{
			return;
		}

		scheduled_actions[p_hour * number_of_npcs + p_npc] = p_scheduled_action;
	}

	int WFCSchedule::get_number_of_npcs() const
	{
		return number_of_npcs;
	}

	int WFCSchedule::get_number_of_hours() const
	{
		return number_of_hours;
	}

	Ref<WFCScheduledAction> WFCSchedule::get(int p_npc, int p_hour) const
	{
		if (p_npc < 0 || p_npc >= number_of_npcs || p_hour < 0 || p_hour >= number_of_hours)
		{
			return Ref<WFCScheduledAction>();
		}

		return scheduled_actions[p_hour * number_of_npcs + p_npc];
	}

} // namespace godot
