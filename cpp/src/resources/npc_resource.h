#pragma once

#include "action_resource.h"
#include "location_resource.h"

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/property_info.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "wfc_effect_resource.h"

namespace godot
{

	class PredefinedActionResource : public Resource {
		GDCLASS(PredefinedActionResource, Resource);

	private:
		Ref<ActionResource> action;
		int start_time_slot = 0;
		int duration = 1;
		bool repeat_daily = false;

	protected:
		static void _bind_methods();

	public:
		void set_action(const Ref<ActionResource>& p_action);
		Ref<ActionResource> get_action() const;

		void set_start_time_slot(int p_start_time_slot);
		int get_start_time_slot() const;

		void set_duration(int p_duration);
		int get_duration() const;

		void set_repeat_daily(bool p_repeat_daily);
		bool get_repeat_daily() const;
	};

	class NPCResource : public Resource {
		GDCLASS(NPCResource, Resource);

	public:
		enum NPCRole
		{
			ROLE_HERBALIST = 0,
			ROLE_BLACKSMITH = 1,
			ROLE_GUARD = 2,
			ROLE_STUDENT_MAGE = 3,
			ROLE_MERCHANT = 4,
		};

	private:
		String display_name = "";
		NPCRole role = ROLE_HERBALIST;
		Ref<LocationResource> home_location;
		TypedArray<WFCEffectResource> current_effects;
		TypedArray<PredefinedActionResource> predefined_actions;

	protected:
		static void _bind_methods();

	public:
		void set_display_name(const String& p_display_name);
		String get_display_name() const;

		void set_role(int p_role);
		int get_role() const;

		void set_home_location(const Ref<LocationResource>& p_home_location);
		Ref<LocationResource> get_home_location() const;

		void set_current_effects(const TypedArray<WFCEffectResource>& p_current_effects);
		TypedArray<WFCEffectResource> get_current_effects() const;

		void set_predefined_actions(const TypedArray<PredefinedActionResource>& p_predefined_actions);
		TypedArray<PredefinedActionResource> get_predefined_actions() const;
	};

} // namespace godot

VARIANT_ENUM_CAST(godot::NPCResource::NPCRole);
