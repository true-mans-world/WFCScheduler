#include "effect_resource.h"

#include <godot_cpp/core/property_info.hpp>

namespace godot
{

	void EffectResource::_bind_methods()
	{
		ClassDB::bind_method(D_METHOD("set_effect_name", "effect_name"), &EffectResource::set_effect_name);
		ClassDB::bind_method(D_METHOD("get_effect_name"), &EffectResource::get_display_name);
		ClassDB::bind_method(D_METHOD("set_scope", "scope"), &EffectResource::set_scope);
		ClassDB::bind_method(D_METHOD("get_scope"), &EffectResource::get_scope);

		BIND_ENUM_CONSTANT(NPC_LOCAL);
		BIND_ENUM_CONSTANT(GLOBAL);

		// Effects are resources so actions can reference stable definitions instead of free-form strings.
		ADD_PROPERTY(PropertyInfo(Variant::STRING, "effect_name"), "set_effect_name", "get_effect_name");
		ADD_PROPERTY(PropertyInfo(Variant::INT, "scope", PROPERTY_HINT_ENUM, "NPC Local,Global"), "set_scope",
					 "get_scope");
	}

	void EffectResource::set_effect_name(const String& p_effect_name)
	{
		effect_name = p_effect_name;
	}

	String EffectResource::get_display_name() const
	{
		return effect_name;
	}

	void EffectResource::set_scope(int p_scope)
	{
		if (p_scope < NPC_LOCAL)
		{
			scope = NPC_LOCAL;
			return;
		}

		if (p_scope > GLOBAL)
		{
			scope = GLOBAL;
			return;
		}

		scope = static_cast<EffectScope>(p_scope);
	}

	int EffectResource::get_scope() const
	{
		return scope;
	}

} // namespace godot
