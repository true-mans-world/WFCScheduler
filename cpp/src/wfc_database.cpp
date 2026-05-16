#include "wfc_database.h"

#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/resource_uid.hpp>
#include <godot_cpp/core/property_info.hpp>
#include <godot_cpp/variant/variant.hpp>

namespace godot {

	void WFCDatabase::_bind_methods() {
		ClassDB::bind_method(D_METHOD("clear"), &WFCDatabase::clear);
		ClassDB::bind_method(D_METHOD("clear_actions"), &WFCDatabase::clear_actions);
		ClassDB::bind_method(D_METHOD("clear_npcs"), &WFCDatabase::clear_npcs);
		ClassDB::bind_method(D_METHOD("clear_locations"), &WFCDatabase::clear_locations);
		ClassDB::bind_method(D_METHOD("clear_effects"), &WFCDatabase::clear_effects);
		ClassDB::bind_method(D_METHOD("clear_global_state"), &WFCDatabase::clear_global_state);

		ClassDB::bind_method(D_METHOD("load_actions_from_folder", "folder_path"),
							 &WFCDatabase::load_actions_from_folder);
		ClassDB::bind_method(D_METHOD("load_npcs_from_folder", "folder_path"), &WFCDatabase::load_npcs_from_folder);
		ClassDB::bind_method(D_METHOD("load_locations_from_folder", "folder_path"),
							 &WFCDatabase::load_locations_from_folder);
		ClassDB::bind_method(D_METHOD("load_effects_from_folder", "folder_path"),
							 &WFCDatabase::load_effects_from_folder);
		ClassDB::bind_method(D_METHOD("load_global_state_from_file", "file_path"),
							 &WFCDatabase::load_global_state_from_file);
		ClassDB::bind_method(D_METHOD("load_from_folders", "actions_folder", "npcs_folder", "locations_folder"),
							 &WFCDatabase::load_from_folders);
		ClassDB::bind_method(D_METHOD("load_from_folders_with_effects", "actions_folder", "npcs_folder",
									  "locations_folder", "effects_folder"),
							 &WFCDatabase::load_from_folders_with_effects);
		ClassDB::bind_method(D_METHOD("load_from_folders_with_effects_and_global_state", "actions_folder",
									  "npcs_folder", "locations_folder", "effects_folder", "global_state_file"),
							 &WFCDatabase::load_from_folders_with_effects_and_global_state);

		ClassDB::bind_method(D_METHOD("get_action_by_id", "id"), &WFCDatabase::get_action_by_id);
		ClassDB::bind_method(D_METHOD("get_action_by_name", "name"), &WFCDatabase::get_action_by_name);
		ClassDB::bind_method(D_METHOD("get_npc_by_id", "id"), &WFCDatabase::get_npc_by_id);
		ClassDB::bind_method(D_METHOD("get_npc_by_name", "name"), &WFCDatabase::get_npc_by_name);
		ClassDB::bind_method(D_METHOD("get_location_by_id", "id"), &WFCDatabase::get_location_by_id);
		ClassDB::bind_method(D_METHOD("get_location_by_name", "name"), &WFCDatabase::get_location_by_name);
		ClassDB::bind_method(D_METHOD("get_effect_by_id", "id"), &WFCDatabase::get_effect_by_id);
		ClassDB::bind_method(D_METHOD("get_effect_by_name", "name"), &WFCDatabase::get_effect_by_name);
		ClassDB::bind_method(D_METHOD("get_effect_id", "effect"), &WFCDatabase::get_effect_id);
		ClassDB::bind_method(D_METHOD("set_global_state", "global_state"), &WFCDatabase::set_global_state);
		ClassDB::bind_method(D_METHOD("get_global_state"), &WFCDatabase::get_global_state);

		ClassDB::bind_method(D_METHOD("set_actions_by_id", "actions_by_id"), &WFCDatabase::set_actions_by_id);
		ClassDB::bind_method(D_METHOD("get_actions_by_id"), &WFCDatabase::get_actions_by_id);
		ClassDB::bind_method(D_METHOD("set_actions_by_name", "actions_by_name"), &WFCDatabase::set_actions_by_name);
		ClassDB::bind_method(D_METHOD("get_actions_by_name"), &WFCDatabase::get_actions_by_name);
		ClassDB::bind_method(D_METHOD("set_npcs_by_id", "npcs_by_id"), &WFCDatabase::set_npcs_by_id);
		ClassDB::bind_method(D_METHOD("get_npcs_by_id"), &WFCDatabase::get_npcs_by_id);
		ClassDB::bind_method(D_METHOD("set_npcs_by_name", "npcs_by_name"), &WFCDatabase::set_npcs_by_name);
		ClassDB::bind_method(D_METHOD("get_npcs_by_name"), &WFCDatabase::get_npcs_by_name);
		ClassDB::bind_method(D_METHOD("set_locations_by_id", "locations_by_id"), &WFCDatabase::set_locations_by_id);
		ClassDB::bind_method(D_METHOD("get_locations_by_id"), &WFCDatabase::get_locations_by_id);
		ClassDB::bind_method(D_METHOD("set_locations_by_name", "locations_by_name"),
							 &WFCDatabase::set_locations_by_name);
		ClassDB::bind_method(D_METHOD("get_locations_by_name"), &WFCDatabase::get_locations_by_name);
		ClassDB::bind_method(D_METHOD("set_effects_by_id", "effects_by_id"), &WFCDatabase::set_effects_by_id);
		ClassDB::bind_method(D_METHOD("get_effects_by_id"), &WFCDatabase::get_effects_by_id);
		ClassDB::bind_method(D_METHOD("set_effects_by_name", "effects_by_name"), &WFCDatabase::set_effects_by_name);
		ClassDB::bind_method(D_METHOD("get_effects_by_name"), &WFCDatabase::get_effects_by_name);

		ADD_PROPERTY(
			PropertyInfo(Variant::DICTIONARY, "actions_by_id", PROPERTY_HINT_DICTIONARY_TYPE, "int;ActionResource"),
			"set_actions_by_id", "get_actions_by_id");
		ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "actions_by_name", PROPERTY_HINT_DICTIONARY_TYPE,
								  "String;ActionResource"),
					 "set_actions_by_name", "get_actions_by_name");
		ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "npcs_by_id", PROPERTY_HINT_DICTIONARY_TYPE, "int;NPCResource"),
					 "set_npcs_by_id", "get_npcs_by_id");
		ADD_PROPERTY(
			PropertyInfo(Variant::DICTIONARY, "npcs_by_name", PROPERTY_HINT_DICTIONARY_TYPE, "String;NPCResource"),
			"set_npcs_by_name", "get_npcs_by_name");
		ADD_PROPERTY(
			PropertyInfo(Variant::DICTIONARY, "locations_by_id", PROPERTY_HINT_DICTIONARY_TYPE, "int;LocationResource"),
			"set_locations_by_id", "get_locations_by_id");
		ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "locations_by_name", PROPERTY_HINT_DICTIONARY_TYPE,
								  "String;LocationResource"),
					 "set_locations_by_name", "get_locations_by_name");
		ADD_PROPERTY(
			PropertyInfo(Variant::DICTIONARY, "effects_by_id", PROPERTY_HINT_DICTIONARY_TYPE, "int;EffectResource"),
			"set_effects_by_id", "get_effects_by_id");
		ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "effects_by_name", PROPERTY_HINT_DICTIONARY_TYPE,
								  "String;EffectResource"),
					 "set_effects_by_name", "get_effects_by_name");
		ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "global_state", PROPERTY_HINT_RESOURCE_TYPE, "GlobalStateResource"),
					 "set_global_state", "get_global_state");
	}

	template <typename T>
	int WFCDatabase::load_resources_from_folder(const String& p_folder_path, TypedDictionary<int64_t, T>& p_by_id,
												TypedDictionary<String, T>& p_by_name) {
		Ref<DirAccess> dir = DirAccess::open(p_folder_path);
		ERR_FAIL_COND_V_MSG(dir.is_null(), 0, String("Could not open resource folder: ") + p_folder_path);

		ResourceLoader* resource_loader = ResourceLoader::get_singleton();
		ERR_FAIL_NULL_V(resource_loader, 0);

		int loaded_count = 0;

		Error error = dir->list_dir_begin();
		ERR_FAIL_COND_V_MSG(error != OK, 0, String("Could not list resource folder: ") + p_folder_path);

		while (true) {
			String file_name = dir->get_next();
			if (file_name.is_empty()) {
				break;
			}

			if (dir->current_is_dir() || file_name.get_extension() != "tres") {
				continue;
			}

			const String resource_path = p_folder_path.path_join(file_name);
			Ref<Resource> loaded_resource = resource_loader->load(resource_path);
			Ref<T> typed_resource = loaded_resource;

			if (typed_resource.is_null()) {
				continue;
			}

			const int64_t resource_uid = resource_loader->get_resource_uid(resource_path);
			if (resource_uid == ResourceUID::INVALID_ID) {
				continue;
			}

			index_resource<T>(typed_resource, resource_uid, p_by_id, p_by_name);
			loaded_count++;
		}

		dir->list_dir_end();
		return loaded_count;
	}

	template <typename T>
	void WFCDatabase::index_resource(const Ref<T>& p_resource, int64_t p_resource_uid,
									 TypedDictionary<int64_t, T>& p_by_id, TypedDictionary<String, T>& p_by_name) {
		p_by_id[p_resource_uid] = p_resource;

		const String resource_name = p_resource.is_valid() ? p_resource->get_display_name() : String();
		if (!resource_name.is_empty()) {
			p_by_name[resource_name] = p_resource;
			resource_id_by_name[resource_name] = p_resource_uid;
		}
	}

	template <typename T>
	void WFCDatabase::index_resource_names(const TypedDictionary<int64_t, T>& p_by_id) {
		const Array keys = p_by_id.keys();
		for (int64_t i = 0; i < keys.size(); i++) {
			const int64_t resource_uid = keys[i];
			const Ref<T> resource = p_by_id[resource_uid];
			if (resource.is_null()) {
				continue;
			}

			const String resource_name = resource->get_display_name();
			if (!resource_name.is_empty()) {
				resource_id_by_name[resource_name] = resource_uid;
			}
		}
	}

	void WFCDatabase::rebuild_resource_id_by_name() {
		resource_id_by_name.clear();
		index_resource_names(actions_by_id);
		index_resource_names(npcs_by_id);
		index_resource_names(locations_by_id);
		index_resource_names(effects_by_id);
	}

	void WFCDatabase::clear() {
		clear_actions();
		clear_npcs();
		clear_locations();
		clear_effects();
		clear_global_state();
	}

	void WFCDatabase::clear_actions() {
		actions_by_id.clear();
		actions_by_name.clear();
		rebuild_resource_id_by_name();
	}

	void WFCDatabase::clear_npcs() {
		npcs_by_id.clear();
		npcs_by_name.clear();
		rebuild_resource_id_by_name();
	}

	void WFCDatabase::clear_locations() {
		locations_by_id.clear();
		locations_by_name.clear();
		rebuild_resource_id_by_name();
	}

	void WFCDatabase::clear_effects() {
		effects_by_id.clear();
		effects_by_name.clear();
		rebuild_resource_id_by_name();
	}

	void WFCDatabase::clear_global_state() {
		global_state = Ref<GlobalStateResource>();
	}

	int WFCDatabase::load_actions_from_folder(const String& p_folder_path) {
		clear_actions();
		return load_resources_from_folder<ActionResource>(p_folder_path, actions_by_id, actions_by_name);
	}

	int WFCDatabase::load_npcs_from_folder(const String& p_folder_path) {
		clear_npcs();
		return load_resources_from_folder<NPCResource>(p_folder_path, npcs_by_id, npcs_by_name);
	}

	int WFCDatabase::load_locations_from_folder(const String& p_folder_path) {
		clear_locations();
		return load_resources_from_folder<LocationResource>(p_folder_path, locations_by_id, locations_by_name);
	}

	int WFCDatabase::load_effects_from_folder(const String& p_folder_path) {
		clear_effects();
		return load_resources_from_folder<EffectResource>(p_folder_path, effects_by_id, effects_by_name);
	}

	bool WFCDatabase::load_global_state_from_file(const String& p_file_path) {
		clear_global_state();

		ResourceLoader* resource_loader = ResourceLoader::get_singleton();
		ERR_FAIL_NULL_V(resource_loader, false);

		Ref<Resource> loaded_resource = resource_loader->load(p_file_path);
		Ref<GlobalStateResource> loaded_global_state = loaded_resource;
		ERR_FAIL_COND_V_MSG(loaded_global_state.is_null(), false,
							String("Could not load global state resource: ") + p_file_path);

		global_state = loaded_global_state;
		return true;
	}

	int WFCDatabase::load_from_folders(const String& p_actions_folder, const String& p_npcs_folder,
									   const String& p_locations_folder) {
		int loaded_count = 0;
		loaded_count += load_locations_from_folder(p_locations_folder);
		loaded_count += load_npcs_from_folder(p_npcs_folder);
		loaded_count += load_actions_from_folder(p_actions_folder);
		return loaded_count;
	}

	int WFCDatabase::load_from_folders_with_effects(const String& p_actions_folder, const String& p_npcs_folder,
													const String& p_locations_folder, const String& p_effects_folder) {
		int loaded_count = 0;
		loaded_count += load_effects_from_folder(p_effects_folder);
		loaded_count += load_locations_from_folder(p_locations_folder);
		loaded_count += load_npcs_from_folder(p_npcs_folder);
		loaded_count += load_actions_from_folder(p_actions_folder);
		return loaded_count;
	}

	int WFCDatabase::load_from_folders_with_effects_and_global_state(const String& p_actions_folder,
																	 const String& p_npcs_folder,
																	 const String& p_locations_folder,
																	 const String& p_effects_folder,
																	 const String& p_global_state_file) {
		int loaded_count =
			load_from_folders_with_effects(p_actions_folder, p_npcs_folder, p_locations_folder, p_effects_folder);
		if (load_global_state_from_file(p_global_state_file)) {
			loaded_count++;
		}

		return loaded_count;
	}

	Ref<ActionResource> WFCDatabase::get_action_by_id(int64_t p_id) const {
		if (!actions_by_id.has(p_id)) {
			return Ref<ActionResource>();
		}

		return actions_by_id[p_id];
	}

	Ref<ActionResource> WFCDatabase::get_action_by_name(const String& p_name) const {
		if (!actions_by_name.has(p_name)) {
			return Ref<ActionResource>();
		}

		return actions_by_name[p_name];
	}

	Ref<NPCResource> WFCDatabase::get_npc_by_id(int64_t p_id) const {
		if (!npcs_by_id.has(p_id)) {
			return Ref<NPCResource>();
		}

		return npcs_by_id[p_id];
	}

	Ref<NPCResource> WFCDatabase::get_npc_by_name(const String& p_name) const {
		if (!npcs_by_name.has(p_name)) {
			return Ref<NPCResource>();
		}

		return npcs_by_name[p_name];
	}

	Ref<LocationResource> WFCDatabase::get_location_by_id(int64_t p_id) const {
		if (!locations_by_id.has(p_id)) {
			return Ref<LocationResource>();
		}

		return locations_by_id[p_id];
	}

	Ref<LocationResource> WFCDatabase::get_location_by_name(const String& p_name) const {
		if (!locations_by_name.has(p_name)) {
			return Ref<LocationResource>();
		}

		return locations_by_name[p_name];
	}

	Ref<EffectResource> WFCDatabase::get_effect_by_id(int64_t p_id) const {
		if (!effects_by_id.has(p_id)) {
			return Ref<EffectResource>();
		}

		return effects_by_id[p_id];
	}

	Ref<EffectResource> WFCDatabase::get_effect_by_name(const String& p_name) const {
		if (!effects_by_name.has(p_name)) {
			return Ref<EffectResource>();
		}

		return effects_by_name[p_name];
	}

	int64_t WFCDatabase::get_effect_id(const Ref<EffectResource>& p_effect) const {
		if (p_effect.is_null() || p_effect->get_path().is_empty()) {
			return ResourceUID::INVALID_ID;
		}

		ResourceLoader* resource_loader = ResourceLoader::get_singleton();
		ERR_FAIL_NULL_V(resource_loader, ResourceUID::INVALID_ID);

		return resource_loader->get_resource_uid(p_effect->get_path());
	}

	void WFCDatabase::set_global_state(const Ref<GlobalStateResource>& p_global_state) {
		global_state = p_global_state;
	}

	Ref<GlobalStateResource> WFCDatabase::get_global_state() const {
		return global_state;
	}

	int64_t WFCDatabase::get_resource_id_by_name(const String& p_name) const {
		if (resource_id_by_name.has(p_name)) {
			return resource_id_by_name[p_name];
		}
		return ResourceUID::INVALID_ID;
	}

	void WFCDatabase::set_actions_by_id(const TypedDictionary<int64_t, ActionResource>& p_actions_by_id) {
		actions_by_id = p_actions_by_id;
		rebuild_resource_id_by_name();
	}

	TypedDictionary<int64_t, ActionResource> WFCDatabase::get_actions_by_id() const {
		return actions_by_id;
	}

	void WFCDatabase::set_actions_by_name(const TypedDictionary<String, ActionResource>& p_actions_by_name) {
		actions_by_name = p_actions_by_name;
		rebuild_resource_id_by_name();
	}

	TypedDictionary<String, ActionResource> WFCDatabase::get_actions_by_name() const {
		return actions_by_name;
	}

	void WFCDatabase::set_npcs_by_id(const TypedDictionary<int64_t, NPCResource>& p_npcs_by_id) {
		npcs_by_id = p_npcs_by_id;
		rebuild_resource_id_by_name();
	}

	TypedDictionary<int64_t, NPCResource> WFCDatabase::get_npcs_by_id() const {
		return npcs_by_id;
	}

	void WFCDatabase::set_npcs_by_name(const TypedDictionary<String, NPCResource>& p_npcs_by_name) {
		npcs_by_name = p_npcs_by_name;
		rebuild_resource_id_by_name();
	}

	TypedDictionary<String, NPCResource> WFCDatabase::get_npcs_by_name() const {
		return npcs_by_name;
	}

	void WFCDatabase::set_locations_by_id(const TypedDictionary<int64_t, LocationResource>& p_locations_by_id) {
		locations_by_id = p_locations_by_id;
		rebuild_resource_id_by_name();
	}

	TypedDictionary<int64_t, LocationResource> WFCDatabase::get_locations_by_id() const {
		return locations_by_id;
	}

	void WFCDatabase::set_locations_by_name(const TypedDictionary<String, LocationResource>& p_locations_by_name) {
		locations_by_name = p_locations_by_name;
		rebuild_resource_id_by_name();
	}

	TypedDictionary<String, LocationResource> WFCDatabase::get_locations_by_name() const {
		return locations_by_name;
	}

	void WFCDatabase::set_effects_by_id(const TypedDictionary<int64_t, EffectResource>& p_effects_by_id) {
		effects_by_id = p_effects_by_id;
		rebuild_resource_id_by_name();
	}

	TypedDictionary<int64_t, EffectResource> WFCDatabase::get_effects_by_id() const {
		return effects_by_id;
	}

	void WFCDatabase::set_effects_by_name(const TypedDictionary<String, EffectResource>& p_effects_by_name) {
		effects_by_name = p_effects_by_name;
		rebuild_resource_id_by_name();
	}

	TypedDictionary<String, EffectResource> WFCDatabase::get_effects_by_name() const {
		return effects_by_name;
	}

} // namespace godot
