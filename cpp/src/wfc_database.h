#pragma once

#include "resources/action_resource.h"
#include "resources/effect_resource.h"
#include "resources/global_state_resource.h"
#include "resources/location_resource.h"
#include "resources/npc_resource.h"

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/typed_dictionary.hpp>

#include <cstdint>

namespace godot {

	class WFCDatabase : public RefCounted {
		GDCLASS(WFCDatabase, RefCounted);

	private:
		TypedDictionary<int64_t, ActionResource> actions_by_id;
		TypedDictionary<String, ActionResource> actions_by_name;

		TypedDictionary<int64_t, NPCResource> npcs_by_id;
		TypedDictionary<String, NPCResource> npcs_by_name;

		TypedDictionary<int64_t, LocationResource> locations_by_id;
		TypedDictionary<String, LocationResource> locations_by_name;

		TypedDictionary<int64_t, EffectResource> effects_by_id;
		TypedDictionary<String, EffectResource> effects_by_name;

		Ref<GlobalStateResource> global_state;

		TypedDictionary<String, int64_t> resource_id_by_name;

		template <typename T>
		int load_resources_from_folder(const String& p_folder_path, TypedDictionary<int64_t, T>& p_by_id,
									   TypedDictionary<String, T>& p_by_name);

		template <typename T>
		void index_resource(const Ref<T>& p_resource, int64_t p_resource_uid, TypedDictionary<int64_t, T>& p_by_id,
							TypedDictionary<String, T>& p_by_name);

		template <typename T>
		void index_resource_names(const TypedDictionary<int64_t, T>& p_by_id);

		void rebuild_resource_id_by_name();

	protected:
		static void _bind_methods();

	public:
		void clear();
		void clear_actions();
		void clear_npcs();
		void clear_locations();
		void clear_effects();
		void clear_global_state();

		int load_actions_from_folder(const String& p_folder_path);
		int load_npcs_from_folder(const String& p_folder_path);
		int load_locations_from_folder(const String& p_folder_path);
		int load_effects_from_folder(const String& p_folder_path);
		bool load_global_state_from_file(const String& p_file_path);
		int load_from_folders(const String& p_actions_folder, const String& p_npcs_folder,
							  const String& p_locations_folder);
		int load_from_folders_with_effects(const String& p_actions_folder, const String& p_npcs_folder,
										   const String& p_locations_folder, const String& p_effects_folder);
		int load_from_folders_with_effects_and_global_state(const String& p_actions_folder, const String& p_npcs_folder,
															const String& p_locations_folder,
															const String& p_effects_folder,
															const String& p_global_state_file);

		Ref<ActionResource> get_action_by_id(int64_t p_id) const;
		Ref<ActionResource> get_action_by_name(const String& p_name) const;

		Ref<NPCResource> get_npc_by_id(int64_t p_id) const;
		Ref<NPCResource> get_npc_by_name(const String& p_name) const;

		Ref<LocationResource> get_location_by_id(int64_t p_id) const;
		Ref<LocationResource> get_location_by_name(const String& p_name) const;

		Ref<EffectResource> get_effect_by_id(int64_t p_id) const;
		Ref<EffectResource> get_effect_by_name(const String& p_name) const;
		int64_t get_effect_id(const Ref<EffectResource>& p_effect) const;

		void set_global_state(const Ref<GlobalStateResource>& p_global_state);
		Ref<GlobalStateResource> get_global_state() const;

		int64_t get_resource_id_by_name(const String& p_name) const;

		void set_actions_by_id(const TypedDictionary<int64_t, ActionResource>& p_actions_by_id);
		TypedDictionary<int64_t, ActionResource> get_actions_by_id() const;

		void set_actions_by_name(const TypedDictionary<String, ActionResource>& p_actions_by_name);
		TypedDictionary<String, ActionResource> get_actions_by_name() const;

		void set_npcs_by_id(const TypedDictionary<int64_t, NPCResource>& p_npcs_by_id);
		TypedDictionary<int64_t, NPCResource> get_npcs_by_id() const;

		void set_npcs_by_name(const TypedDictionary<String, NPCResource>& p_npcs_by_name);
		TypedDictionary<String, NPCResource> get_npcs_by_name() const;

		void set_locations_by_id(const TypedDictionary<int64_t, LocationResource>& p_locations_by_id);
		TypedDictionary<int64_t, LocationResource> get_locations_by_id() const;

		void set_locations_by_name(const TypedDictionary<String, LocationResource>& p_locations_by_name);
		TypedDictionary<String, LocationResource> get_locations_by_name() const;

		void set_effects_by_id(const TypedDictionary<int64_t, EffectResource>& p_effects_by_id);
		TypedDictionary<int64_t, EffectResource> get_effects_by_id() const;

		void set_effects_by_name(const TypedDictionary<String, EffectResource>& p_effects_by_name);
		TypedDictionary<String, EffectResource> get_effects_by_name() const;
	};

} // namespace godot
