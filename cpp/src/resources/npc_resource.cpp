#include "npc_resource.h"

namespace godot
{

	void PredefinedActionResource::_bind_methods()
	{
		ClassDB::bind_method(D_METHOD("set_action", "action"), &PredefinedActionResource::set_action);
		ClassDB::bind_method(D_METHOD("get_action"), &PredefinedActionResource::get_action);
		ClassDB::bind_method(D_METHOD("set_start_time_slot", "start_time_slot"),
							 &PredefinedActionResource::set_start_time_slot);
		ClassDB::bind_method(D_METHOD("get_start_time_slot"), &PredefinedActionResource::get_start_time_slot);
		ClassDB::bind_method(D_METHOD("set_duration", "duration"), &PredefinedActionResource::set_duration);
		ClassDB::bind_method(D_METHOD("get_duration"), &PredefinedActionResource::get_duration);
		ClassDB::bind_method(D_METHOD("set_repeat_daily", "repeat_daily"),
							 &PredefinedActionResource::set_repeat_daily);
		ClassDB::bind_method(D_METHOD("get_repeat_daily"), &PredefinedActionResource::get_repeat_daily);

		ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "action", PROPERTY_HINT_RESOURCE_TYPE, "ActionResource"),
					 "set_action", "get_action");
		ADD_PROPERTY(PropertyInfo(Variant::INT, "start_time_slot"), "set_start_time_slot", "get_start_time_slot");
		ADD_PROPERTY(PropertyInfo(Variant::INT, "duration"), "set_duration", "get_duration");
		ADD_PROPERTY(PropertyInfo(Variant::BOOL, "repeat_daily"), "set_repeat_daily", "get_repeat_daily");
	}

	void PredefinedActionResource::set_action(const Ref<ActionResource>& p_action)
	{
		action = p_action;
	}

	Ref<ActionResource> PredefinedActionResource::get_action() const
	{
		return action;
	}

	void PredefinedActionResource::set_start_time_slot(int p_start_time_slot)
	{
		start_time_slot = p_start_time_slot < 0 ? 0 : p_start_time_slot;
	}

	int PredefinedActionResource::get_start_time_slot() const
	{
		return start_time_slot;
	}

	void PredefinedActionResource::set_duration(int p_duration)
	{
		duration = p_duration < 1 ? 1 : p_duration;
	}

	int PredefinedActionResource::get_duration() const
	{
		return duration;
	}

	void PredefinedActionResource::set_repeat_daily(bool p_repeat_daily)
	{
		repeat_daily = p_repeat_daily;
	}

	bool PredefinedActionResource::get_repeat_daily() const
	{
		return repeat_daily;
	}

	void NPCResource::_bind_methods()
	{
		ClassDB::bind_method(D_METHOD("set_display_name", "display_name"), &NPCResource::set_display_name);
		ClassDB::bind_method(D_METHOD("get_display_name"), &NPCResource::get_display_name);
		ClassDB::bind_method(D_METHOD("set_role", "role"), &NPCResource::set_role);
		ClassDB::bind_method(D_METHOD("get_role"), &NPCResource::get_role);
		ClassDB::bind_method(D_METHOD("set_home_location", "home_location"), &NPCResource::set_home_location);
		ClassDB::bind_method(D_METHOD("get_home_location"), &NPCResource::get_home_location);
		ClassDB::bind_method(D_METHOD("set_current_effects", "current_effects"), &NPCResource::set_current_effects);
		ClassDB::bind_method(D_METHOD("get_current_effects"), &NPCResource::get_current_effects);
		ClassDB::bind_method(D_METHOD("set_predefined_actions", "predefined_actions"),
							 &NPCResource::set_predefined_actions);
		ClassDB::bind_method(D_METHOD("get_predefined_actions"), &NPCResource::get_predefined_actions);

		BIND_ENUM_CONSTANT(ROLE_HERBALIST);
		BIND_ENUM_CONSTANT(ROLE_BLACKSMITH);
		BIND_ENUM_CONSTANT(ROLE_GUARD);
		BIND_ENUM_CONSTANT(ROLE_STUDENT_MAGE);
		BIND_ENUM_CONSTANT(ROLE_MERCHANT);

		ADD_PROPERTY(PropertyInfo(Variant::STRING, "display_name"), "set_display_name", "get_display_name");
		ADD_PROPERTY(
			PropertyInfo(Variant::INT, "role", PROPERTY_HINT_ENUM, "Herbalist,Blacksmith,Guard,Student Mage,Merchant"),
			"set_role", "get_role");
		ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "home_location", PROPERTY_HINT_RESOURCE_TYPE, "LocationResource"),
					 "set_home_location", "get_home_location");
		ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "current_effects", PROPERTY_HINT_ARRAY_TYPE, "WFCEffectResource"),
					 "set_current_effects", "get_current_effects");
		ADD_PROPERTY(
			PropertyInfo(Variant::ARRAY, "predefined_actions", PROPERTY_HINT_ARRAY_TYPE, "PredefinedActionResource"),
			"set_predefined_actions", "get_predefined_actions");
	}

	void NPCResource::set_display_name(const String& p_display_name)
	{
		display_name = p_display_name;
	}

	String NPCResource::get_display_name() const
	{
		return display_name;
	}

	void NPCResource::set_role(int p_role)
	{
		if (p_role < ROLE_HERBALIST)
		{
			role = ROLE_HERBALIST;
			return;
		}

		if (p_role > ROLE_MERCHANT)
		{
			role = ROLE_MERCHANT;
			return;
		}

		role = static_cast<NPCRole>(p_role);
	}

	int NPCResource::get_role() const
	{
		return role;
	}

	void NPCResource::set_home_location(const Ref<LocationResource>& p_home_location)
	{
		home_location = p_home_location;
	}

	Ref<LocationResource> NPCResource::get_home_location() const
	{
		return home_location;
	}

	void NPCResource::set_current_effects(const TypedArray<WFCEffectResource>& p_current_effects)
	{
		current_effects = p_current_effects;
	}

	TypedArray<WFCEffectResource> NPCResource::get_current_effects() const
	{
		return current_effects;
	}

	void NPCResource::set_predefined_actions(const TypedArray<PredefinedActionResource>& p_predefined_actions)
	{
		predefined_actions = p_predefined_actions;
	}

	TypedArray<PredefinedActionResource> NPCResource::get_predefined_actions() const
	{
		return predefined_actions;
	}

} // namespace godot
