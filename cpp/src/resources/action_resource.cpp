#include "action_resource.h"

#include <godot_cpp/core/property_info.hpp>

namespace godot
{

	void ActionResource::_bind_methods()
	{
		ClassDB::bind_method(D_METHOD("set_display_name", "display_name"), &ActionResource::set_display_name);
		ClassDB::bind_method(D_METHOD("get_display_name"), &ActionResource::get_display_name);
		ClassDB::bind_method(D_METHOD("set_category", "category"), &ActionResource::set_category);
		ClassDB::bind_method(D_METHOD("get_category"), &ActionResource::get_category);
		ClassDB::bind_method(D_METHOD("set_allowed_roles", "allowed_roles"), &ActionResource::set_allowed_roles);
		ClassDB::bind_method(D_METHOD("get_allowed_roles"), &ActionResource::get_allowed_roles);
		ClassDB::bind_method(D_METHOD("set_possible_locations", "possible_locations"),
							 &ActionResource::set_possible_locations);
		ClassDB::bind_method(D_METHOD("get_possible_locations"), &ActionResource::get_possible_locations);
		ClassDB::bind_method(D_METHOD("set_preconditions", "preconditions"), &ActionResource::set_preconditions);
		ClassDB::bind_method(D_METHOD("get_preconditions"), &ActionResource::get_preconditions);
		ClassDB::bind_method(D_METHOD("set_effects", "effects"), &ActionResource::set_effects);
		ClassDB::bind_method(D_METHOD("get_effects"), &ActionResource::get_effects);
		ClassDB::bind_method(D_METHOD("set_required_effects", "required_effects"),
							 &ActionResource::set_required_effects);
		ClassDB::bind_method(D_METHOD("get_required_effects"), &ActionResource::get_required_effects);
		ClassDB::bind_method(D_METHOD("set_produced_effects", "produced_effects"),
							 &ActionResource::set_produced_effects);
		ClassDB::bind_method(D_METHOD("get_produced_effects"), &ActionResource::get_produced_effects);
		ClassDB::bind_method(D_METHOD("set_removed_effects", "removed_effects"), &ActionResource::set_removed_effects);
		ClassDB::bind_method(D_METHOD("get_removed_effects"), &ActionResource::get_removed_effects);

		BIND_ENUM_CONSTANT(CATEGORY_BIOLOGICAL);
		BIND_ENUM_CONSTANT(CATEGORY_LEISURE);
		BIND_ENUM_CONSTANT(CATEGORY_GATHERING);
		BIND_ENUM_CONSTANT(CATEGORY_CRAFTING);
		BIND_ENUM_CONSTANT(CATEGORY_TRADING);
		BIND_ENUM_CONSTANT(CATEGORY_SECURITY);
		BIND_ENUM_CONSTANT(CATEGORY_ACADEMIC);

		ADD_PROPERTY(PropertyInfo(Variant::STRING, "display_name"), "set_display_name", "get_display_name");
		ADD_PROPERTY(PropertyInfo(Variant::INT, "category", PROPERTY_HINT_ENUM,
								  "Biological,Leisure,Gathering,Crafting,Trading,Security,Academic"),
					 "set_category", "get_category");
		ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "allowed_roles", PROPERTY_HINT_ARRAY_TYPE, "int"),
					 "set_allowed_roles", "get_allowed_roles");
		ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "possible_locations", PROPERTY_HINT_ARRAY_TYPE, "LocationResource"),
					 "set_possible_locations", "get_possible_locations");
		ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "preconditions", PROPERTY_HINT_ARRAY_TYPE, "Dictionary"),
					 "set_preconditions", "get_preconditions");
		ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "effects", PROPERTY_HINT_ARRAY_TYPE, "Dictionary"), "set_effects",
					 "get_effects");
		ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "required_effects", PROPERTY_HINT_ARRAY_TYPE, "WFCEffectResource"),
					 "set_required_effects", "get_required_effects");
		ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "produced_effects", PROPERTY_HINT_ARRAY_TYPE, "WFCEffectResource"),
					 "set_produced_effects", "get_produced_effects");
		ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "removed_effects", PROPERTY_HINT_ARRAY_TYPE, "WFCEffectResource"),
					 "set_removed_effects", "get_removed_effects");
	}

	void ActionResource::set_display_name(const String& p_display_name)
	{
		display_name = p_display_name;
	}

	String ActionResource::get_display_name() const
	{
		return display_name;
	}

	void ActionResource::set_category(int p_category)
	{
		if (p_category < CATEGORY_BIOLOGICAL)
		{
			category = CATEGORY_BIOLOGICAL;
			return;
		}

		if (p_category > CATEGORY_ACADEMIC)
		{
			category = CATEGORY_ACADEMIC;
			return;
		}

		category = static_cast<ActionCategory>(p_category);
	}

	int ActionResource::get_category() const
	{
		return category;
	}

	void ActionResource::set_allowed_roles(const TypedArray<int64_t>& p_allowed_roles)
	{
		allowed_roles = p_allowed_roles;
	}

	TypedArray<int64_t> ActionResource::get_allowed_roles() const
	{
		return allowed_roles;
	}

	void ActionResource::set_possible_locations(const TypedArray<LocationResource>& p_possible_locations)
	{
		possible_locations = p_possible_locations;
	}

	TypedArray<LocationResource> ActionResource::get_possible_locations() const
	{
		return possible_locations;
	}

	void ActionResource::set_preconditions(const TypedArray<Dictionary>& p_preconditions)
	{
		preconditions = p_preconditions;
	}

	TypedArray<Dictionary> ActionResource::get_preconditions() const
	{
		return preconditions;
	}

	void ActionResource::set_effects(const TypedArray<Dictionary>& p_effects)
	{
		effects = p_effects;
	}

	TypedArray<Dictionary> ActionResource::get_effects() const
	{
		return effects;
	}

	void ActionResource::set_required_effects(const TypedArray<WFCEffectResource>& p_required_effects)
	{
		required_effects = p_required_effects;
	}

	TypedArray<WFCEffectResource> ActionResource::get_required_effects() const
	{
		return required_effects;
	}

	void ActionResource::set_produced_effects(const TypedArray<WFCEffectResource>& p_produced_effects)
	{
		produced_effects = p_produced_effects;
	}

	TypedArray<WFCEffectResource> ActionResource::get_produced_effects() const
	{
		return produced_effects;
	}

	void ActionResource::set_removed_effects(const TypedArray<WFCEffectResource>& p_removed_effects)
	{
		removed_effects = p_removed_effects;
	}

	TypedArray<WFCEffectResource> ActionResource::get_removed_effects() const
	{
		return removed_effects;
	}

} // namespace godot
