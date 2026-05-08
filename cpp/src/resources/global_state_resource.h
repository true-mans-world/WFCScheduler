#pragma once

#include "effect_resource.h"

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot
{

	class GlobalStateResource : public Resource {
		GDCLASS(GlobalStateResource, Resource);

	private:
		TypedArray<EffectResource> global_effects;

	protected:
		static void _bind_methods();

	public:
		void set_global_effects(const TypedArray<EffectResource>& p_global_effects);
		TypedArray<EffectResource> get_global_effects() const;
	};

} // namespace godot
