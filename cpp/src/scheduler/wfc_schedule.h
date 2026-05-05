#pragma once

#include "../resources/action_resource.h"
#include "../resources/location_resource.h"

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot
{

	class WFCScheduledAction : public RefCounted {
		GDCLASS(WFCScheduledAction, RefCounted);

	private:
		Ref<ActionResource> action;
		Ref<LocationResource> location;

	protected:
		static void _bind_methods();

	public:
		void set_action(const Ref<ActionResource>& p_action);
		Ref<ActionResource> get_action() const;

		void set_location(const Ref<LocationResource>& p_location);
		Ref<LocationResource> get_location() const;
	};

	class WFCSchedule : public RefCounted {
		GDCLASS(WFCSchedule, RefCounted);

	private:
		int number_of_npcs = 0;
		int number_of_hours = 0;
		TypedArray<WFCScheduledAction> scheduled_actions;

	protected:
		static void _bind_methods();

	public:
		void initialize(int p_number_of_npcs, int p_number_of_hours);
		void set(int p_npc, int p_hour, const Ref<WFCScheduledAction>& p_scheduled_action);

		int get_number_of_npcs() const;
		int get_number_of_hours() const;
		Ref<WFCScheduledAction> get(int p_npc, int p_hour) const;
	};

} // namespace godot
