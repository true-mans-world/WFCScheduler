#include "global_state_resource.h"

#include <godot_cpp/core/property_info.hpp>

namespace godot
{

	void GlobalStateResource::_bind_methods()
	{
		ClassDB::bind_method(D_METHOD("set_global_effects", "global_effects"),
							 &GlobalStateResource::set_global_effects);
		ClassDB::bind_method(D_METHOD("get_global_effects"), &GlobalStateResource::get_global_effects);

		ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "global_effects", PROPERTY_HINT_ARRAY_TYPE, "EffectResource"),
					 "set_global_effects", "get_global_effects");
	}

	void GlobalStateResource::set_global_effects(const TypedArray<EffectResource>& p_global_effects)
	{
		global_effects = p_global_effects;
	}

	TypedArray<EffectResource> GlobalStateResource::get_global_effects() const
	{
		return global_effects;
	}

} // namespace godot
