#pragma once

#include "effect_resource.h"
#include "location_resource.h"

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include <cstdint>

namespace godot
{

	class ActionResource : public Resource {
		GDCLASS(ActionResource, Resource);

		String display_name = "";
		TypedArray<int64_t> allowed_roles;
		TypedArray<LocationResource> possible_locations;
		TypedArray<EffectResource> required_effects;
		TypedArray<EffectResource> produced_effects;
		TypedArray<EffectResource> removed_effects;

	protected:
		static void _bind_methods();

	public:
		void set_display_name(const String& p_display_name);
		String get_display_name() const;

		void set_allowed_roles(const TypedArray<int64_t>& p_allowed_roles);
		TypedArray<int64_t> get_allowed_roles() const;

		void set_possible_locations(const TypedArray<LocationResource>& p_possible_locations);
		TypedArray<LocationResource> get_possible_locations() const;

		void set_required_effects(const TypedArray<EffectResource>& p_required_effects);
		TypedArray<EffectResource> get_required_effects() const;

		void set_produced_effects(const TypedArray<EffectResource>& p_produced_effects);
		TypedArray<EffectResource> get_produced_effects() const;

		void set_removed_effects(const TypedArray<EffectResource>& p_removed_effects);
		TypedArray<EffectResource> get_removed_effects() const;
	};

} // namespace godot
