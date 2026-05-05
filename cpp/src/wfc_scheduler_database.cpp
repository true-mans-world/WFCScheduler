#include "wfc_scheduler_database.h"

#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/resource_uid.hpp>
#include <godot_cpp/core/property_info.hpp>
#include <godot_cpp/variant/variant.hpp>

namespace godot {

void WFCSchedulerDatabase::_bind_methods() {
    ClassDB::bind_method(D_METHOD("clear"), &WFCSchedulerDatabase::clear);
    ClassDB::bind_method(D_METHOD("clear_actions"), &WFCSchedulerDatabase::clear_actions);
    ClassDB::bind_method(D_METHOD("clear_npcs"), &WFCSchedulerDatabase::clear_npcs);
    ClassDB::bind_method(D_METHOD("clear_locations"), &WFCSchedulerDatabase::clear_locations);
    ClassDB::bind_method(D_METHOD("clear_effects"), &WFCSchedulerDatabase::clear_effects);

    ClassDB::bind_method(D_METHOD("load_actions_from_folder", "folder_path"), &WFCSchedulerDatabase::load_actions_from_folder);
    ClassDB::bind_method(D_METHOD("load_npcs_from_folder", "folder_path"), &WFCSchedulerDatabase::load_npcs_from_folder);
    ClassDB::bind_method(D_METHOD("load_locations_from_folder", "folder_path"), &WFCSchedulerDatabase::load_locations_from_folder);
    ClassDB::bind_method(D_METHOD("load_effects_from_folder", "folder_path"), &WFCSchedulerDatabase::load_effects_from_folder);
    ClassDB::bind_method(D_METHOD("load_from_folders", "actions_folder", "npcs_folder", "locations_folder"), &WFCSchedulerDatabase::load_from_folders);
    ClassDB::bind_method(D_METHOD("load_from_folders_with_effects", "actions_folder", "npcs_folder", "locations_folder", "effects_folder"), &WFCSchedulerDatabase::load_from_folders_with_effects);

    ClassDB::bind_method(D_METHOD("get_action_by_id", "id"), &WFCSchedulerDatabase::get_action_by_id);
    ClassDB::bind_method(D_METHOD("get_action_by_name", "name"), &WFCSchedulerDatabase::get_action_by_name);
    ClassDB::bind_method(D_METHOD("get_npc_by_id", "id"), &WFCSchedulerDatabase::get_npc_by_id);
    ClassDB::bind_method(D_METHOD("get_npc_by_name", "name"), &WFCSchedulerDatabase::get_npc_by_name);
    ClassDB::bind_method(D_METHOD("get_location_by_id", "id"), &WFCSchedulerDatabase::get_location_by_id);
    ClassDB::bind_method(D_METHOD("get_location_by_name", "name"), &WFCSchedulerDatabase::get_location_by_name);
    ClassDB::bind_method(D_METHOD("get_effect_by_id", "id"), &WFCSchedulerDatabase::get_effect_by_id);
    ClassDB::bind_method(D_METHOD("get_effect_by_name", "name"), &WFCSchedulerDatabase::get_effect_by_name);
    ClassDB::bind_method(D_METHOD("get_effect_id", "effect"), &WFCSchedulerDatabase::get_effect_id);

    ClassDB::bind_method(D_METHOD("set_actions_by_id", "actions_by_id"), &WFCSchedulerDatabase::set_actions_by_id);
    ClassDB::bind_method(D_METHOD("get_actions_by_id"), &WFCSchedulerDatabase::get_actions_by_id);
    ClassDB::bind_method(D_METHOD("set_actions_by_name", "actions_by_name"), &WFCSchedulerDatabase::set_actions_by_name);
    ClassDB::bind_method(D_METHOD("get_actions_by_name"), &WFCSchedulerDatabase::get_actions_by_name);
    ClassDB::bind_method(D_METHOD("set_npcs_by_id", "npcs_by_id"), &WFCSchedulerDatabase::set_npcs_by_id);
    ClassDB::bind_method(D_METHOD("get_npcs_by_id"), &WFCSchedulerDatabase::get_npcs_by_id);
    ClassDB::bind_method(D_METHOD("set_npcs_by_name", "npcs_by_name"), &WFCSchedulerDatabase::set_npcs_by_name);
    ClassDB::bind_method(D_METHOD("get_npcs_by_name"), &WFCSchedulerDatabase::get_npcs_by_name);
    ClassDB::bind_method(D_METHOD("set_locations_by_id", "locations_by_id"), &WFCSchedulerDatabase::set_locations_by_id);
    ClassDB::bind_method(D_METHOD("get_locations_by_id"), &WFCSchedulerDatabase::get_locations_by_id);
    ClassDB::bind_method(D_METHOD("set_locations_by_name", "locations_by_name"), &WFCSchedulerDatabase::set_locations_by_name);
    ClassDB::bind_method(D_METHOD("get_locations_by_name"), &WFCSchedulerDatabase::get_locations_by_name);
    ClassDB::bind_method(D_METHOD("set_effects_by_id", "effects_by_id"), &WFCSchedulerDatabase::set_effects_by_id);
    ClassDB::bind_method(D_METHOD("get_effects_by_id"), &WFCSchedulerDatabase::get_effects_by_id);
    ClassDB::bind_method(D_METHOD("set_effects_by_name", "effects_by_name"), &WFCSchedulerDatabase::set_effects_by_name);
    ClassDB::bind_method(D_METHOD("get_effects_by_name"), &WFCSchedulerDatabase::get_effects_by_name);

    ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "actions_by_id", PROPERTY_HINT_DICTIONARY_TYPE, "int;ActionResource"), "set_actions_by_id", "get_actions_by_id");
    ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "actions_by_name", PROPERTY_HINT_DICTIONARY_TYPE, "String;ActionResource"), "set_actions_by_name", "get_actions_by_name");
    ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "npcs_by_id", PROPERTY_HINT_DICTIONARY_TYPE, "int;NPCResource"), "set_npcs_by_id", "get_npcs_by_id");
    ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "npcs_by_name", PROPERTY_HINT_DICTIONARY_TYPE, "String;NPCResource"), "set_npcs_by_name", "get_npcs_by_name");
    ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "locations_by_id", PROPERTY_HINT_DICTIONARY_TYPE, "int;LocationResource"), "set_locations_by_id", "get_locations_by_id");
    ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "locations_by_name", PROPERTY_HINT_DICTIONARY_TYPE, "String;LocationResource"), "set_locations_by_name", "get_locations_by_name");
    ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "effects_by_id", PROPERTY_HINT_DICTIONARY_TYPE, "int;WFCEffectResource"), "set_effects_by_id", "get_effects_by_id");
    ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "effects_by_name", PROPERTY_HINT_DICTIONARY_TYPE, "String;WFCEffectResource"), "set_effects_by_name", "get_effects_by_name");
}

template <typename T>
int WFCSchedulerDatabase::load_resources_from_folder(const String &p_folder_path, TypedDictionary<int64_t, T> &p_by_id, TypedDictionary<String, T> &p_by_name) {
    Ref<DirAccess> dir = DirAccess::open(p_folder_path);
    ERR_FAIL_COND_V_MSG(dir.is_null(), 0, String("Could not open resource folder: ") + p_folder_path);

    ResourceLoader *resource_loader = ResourceLoader::get_singleton();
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
void WFCSchedulerDatabase::index_resource(const Ref<T> &p_resource, int64_t p_resource_uid, TypedDictionary<int64_t, T> &p_by_id, TypedDictionary<String, T> &p_by_name) {
    p_by_id[p_resource_uid] = p_resource;

    const String resource_name = get_resource_index_name(p_resource);
    if (!resource_name.is_empty()) {
        p_by_name[resource_name] = p_resource;
    }
}

String WFCSchedulerDatabase::get_resource_index_name(const Ref<ActionResource> &p_resource) const {
    return p_resource.is_valid() ? p_resource->get_display_name() : String();
}

String WFCSchedulerDatabase::get_resource_index_name(const Ref<NPCResource> &p_resource) const {
    return p_resource.is_valid() ? p_resource->get_display_name() : String();
}

String WFCSchedulerDatabase::get_resource_index_name(const Ref<LocationResource> &p_resource) const {
    return p_resource.is_valid() ? p_resource->get_display_name() : String();
}

String WFCSchedulerDatabase::get_resource_index_name(const Ref<WFCEffectResource> &p_resource) const {
    return p_resource.is_valid() ? p_resource->get_effect_name() : String();
}

void WFCSchedulerDatabase::clear() {
    clear_actions();
    clear_npcs();
    clear_locations();
    clear_effects();
}

void WFCSchedulerDatabase::clear_actions() {
    actions_by_id.clear();
    actions_by_name.clear();
}

void WFCSchedulerDatabase::clear_npcs() {
    npcs_by_id.clear();
    npcs_by_name.clear();
}

void WFCSchedulerDatabase::clear_locations() {
    locations_by_id.clear();
    locations_by_name.clear();
}

void WFCSchedulerDatabase::clear_effects() {
    effects_by_id.clear();
    effects_by_name.clear();
}

int WFCSchedulerDatabase::load_actions_from_folder(const String &p_folder_path) {
    clear_actions();
    return load_resources_from_folder<ActionResource>(p_folder_path, actions_by_id, actions_by_name);
}

int WFCSchedulerDatabase::load_npcs_from_folder(const String &p_folder_path) {
    clear_npcs();
    return load_resources_from_folder<NPCResource>(p_folder_path, npcs_by_id, npcs_by_name);
}

int WFCSchedulerDatabase::load_locations_from_folder(const String &p_folder_path) {
    clear_locations();
    return load_resources_from_folder<LocationResource>(p_folder_path, locations_by_id, locations_by_name);
}

int WFCSchedulerDatabase::load_effects_from_folder(const String &p_folder_path) {
    clear_effects();
    return load_resources_from_folder<WFCEffectResource>(p_folder_path, effects_by_id, effects_by_name);
}

int WFCSchedulerDatabase::load_from_folders(const String &p_actions_folder, const String &p_npcs_folder, const String &p_locations_folder) {
    int loaded_count = 0;
    loaded_count += load_locations_from_folder(p_locations_folder);
    loaded_count += load_npcs_from_folder(p_npcs_folder);
    loaded_count += load_actions_from_folder(p_actions_folder);
    return loaded_count;
}

int WFCSchedulerDatabase::load_from_folders_with_effects(const String &p_actions_folder, const String &p_npcs_folder, const String &p_locations_folder, const String &p_effects_folder) {
    int loaded_count = 0;
    loaded_count += load_effects_from_folder(p_effects_folder);
    loaded_count += load_locations_from_folder(p_locations_folder);
    loaded_count += load_npcs_from_folder(p_npcs_folder);
    loaded_count += load_actions_from_folder(p_actions_folder);
    return loaded_count;
}

Ref<ActionResource> WFCSchedulerDatabase::get_action_by_id(int64_t p_id) const {
    if (!actions_by_id.has(p_id)) {
        return Ref<ActionResource>();
    }

    return actions_by_id[p_id];
}

Ref<ActionResource> WFCSchedulerDatabase::get_action_by_name(const String &p_name) const {
    if (!actions_by_name.has(p_name)) {
        return Ref<ActionResource>();
    }

    return actions_by_name[p_name];
}

Ref<NPCResource> WFCSchedulerDatabase::get_npc_by_id(int64_t p_id) const {
    if (!npcs_by_id.has(p_id)) {
        return Ref<NPCResource>();
    }

    return npcs_by_id[p_id];
}

Ref<NPCResource> WFCSchedulerDatabase::get_npc_by_name(const String &p_name) const {
    if (!npcs_by_name.has(p_name)) {
        return Ref<NPCResource>();
    }

    return npcs_by_name[p_name];
}

Ref<LocationResource> WFCSchedulerDatabase::get_location_by_id(int64_t p_id) const {
    if (!locations_by_id.has(p_id)) {
        return Ref<LocationResource>();
    }

    return locations_by_id[p_id];
}

Ref<LocationResource> WFCSchedulerDatabase::get_location_by_name(const String &p_name) const {
    if (!locations_by_name.has(p_name)) {
        return Ref<LocationResource>();
    }

    return locations_by_name[p_name];
}

Ref<WFCEffectResource> WFCSchedulerDatabase::get_effect_by_id(int64_t p_id) const {
    if (!effects_by_id.has(p_id)) {
        return Ref<WFCEffectResource>();
    }

    return effects_by_id[p_id];
}

Ref<WFCEffectResource> WFCSchedulerDatabase::get_effect_by_name(const String &p_name) const {
    if (!effects_by_name.has(p_name)) {
        return Ref<WFCEffectResource>();
    }

    return effects_by_name[p_name];
}

int64_t WFCSchedulerDatabase::get_effect_id(const Ref<WFCEffectResource> &p_effect) const {
    if (p_effect.is_null() || p_effect->get_path().is_empty()) {
        return ResourceUID::INVALID_ID;
    }

    ResourceLoader *resource_loader = ResourceLoader::get_singleton();
    ERR_FAIL_NULL_V(resource_loader, ResourceUID::INVALID_ID);

    return resource_loader->get_resource_uid(p_effect->get_path());
}

void WFCSchedulerDatabase::set_actions_by_id(const TypedDictionary<int64_t, ActionResource> &p_actions_by_id) {
    actions_by_id = p_actions_by_id;
}

TypedDictionary<int64_t, ActionResource> WFCSchedulerDatabase::get_actions_by_id() const {
    return actions_by_id;
}

void WFCSchedulerDatabase::set_actions_by_name(const TypedDictionary<String, ActionResource> &p_actions_by_name) {
    actions_by_name = p_actions_by_name;
}

TypedDictionary<String, ActionResource> WFCSchedulerDatabase::get_actions_by_name() const {
    return actions_by_name;
}

void WFCSchedulerDatabase::set_npcs_by_id(const TypedDictionary<int64_t, NPCResource> &p_npcs_by_id) {
    npcs_by_id = p_npcs_by_id;
}

TypedDictionary<int64_t, NPCResource> WFCSchedulerDatabase::get_npcs_by_id() const {
    return npcs_by_id;
}

void WFCSchedulerDatabase::set_npcs_by_name(const TypedDictionary<String, NPCResource> &p_npcs_by_name) {
    npcs_by_name = p_npcs_by_name;
}

TypedDictionary<String, NPCResource> WFCSchedulerDatabase::get_npcs_by_name() const {
    return npcs_by_name;
}

void WFCSchedulerDatabase::set_locations_by_id(const TypedDictionary<int64_t, LocationResource> &p_locations_by_id) {
    locations_by_id = p_locations_by_id;
}

TypedDictionary<int64_t, LocationResource> WFCSchedulerDatabase::get_locations_by_id() const {
    return locations_by_id;
}

void WFCSchedulerDatabase::set_locations_by_name(const TypedDictionary<String, LocationResource> &p_locations_by_name) {
    locations_by_name = p_locations_by_name;
}

TypedDictionary<String, LocationResource> WFCSchedulerDatabase::get_locations_by_name() const {
    return locations_by_name;
}

void WFCSchedulerDatabase::set_effects_by_id(const TypedDictionary<int64_t, WFCEffectResource> &p_effects_by_id) {
    effects_by_id = p_effects_by_id;
}

TypedDictionary<int64_t, WFCEffectResource> WFCSchedulerDatabase::get_effects_by_id() const {
    return effects_by_id;
}

void WFCSchedulerDatabase::set_effects_by_name(const TypedDictionary<String, WFCEffectResource> &p_effects_by_name) {
    effects_by_name = p_effects_by_name;
}

TypedDictionary<String, WFCEffectResource> WFCSchedulerDatabase::get_effects_by_name() const {
    return effects_by_name;
}

} // namespace godot
