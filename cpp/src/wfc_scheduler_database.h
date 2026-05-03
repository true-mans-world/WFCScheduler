#pragma once

#include "resources/action_resource.h"
#include "resources/location_resource.h"
#include "resources/npc_resource.h"

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/typed_dictionary.hpp>

#include <cstdint>

namespace godot {

class WFCSchedulerDatabase : public Object {
    GDCLASS(WFCSchedulerDatabase, Object);

private:
    TypedDictionary<int64_t, Ref<ActionResource>> actions_by_id;
    TypedDictionary<String, Ref<ActionResource>> actions_by_name;

    TypedDictionary<int64_t, Ref<NPCResource>> npcs_by_id;
    TypedDictionary<String, Ref<NPCResource>> npcs_by_name;

    TypedDictionary<int64_t, Ref<LocationResource>> locations_by_id;
    TypedDictionary<String, Ref<LocationResource>> locations_by_name;

    template <typename T>
    int load_resources_from_folder(const String &p_folder_path, TypedDictionary<int64_t, Ref<T>> &p_by_id, TypedDictionary<String, Ref<T>> &p_by_name);

    template <typename T>
    void index_resource(const Ref<T> &p_resource, int64_t p_resource_uid, TypedDictionary<int64_t, Ref<T>> &p_by_id, TypedDictionary<String, Ref<T>> &p_by_name);

protected:
    static void _bind_methods();

public:
    void clear();
    void clear_actions();
    void clear_npcs();
    void clear_locations();

    int load_actions_from_folder(const String &p_folder_path);
    int load_npcs_from_folder(const String &p_folder_path);
    int load_locations_from_folder(const String &p_folder_path);
    int load_from_folders(const String &p_actions_folder, const String &p_npcs_folder, const String &p_locations_folder);

    Ref<ActionResource> get_action_by_id(int64_t p_id) const;
    Ref<ActionResource> get_action_by_name(const String &p_name) const;

    Ref<NPCResource> get_npc_by_id(int64_t p_id) const;
    Ref<NPCResource> get_npc_by_name(const String &p_name) const;

    Ref<LocationResource> get_location_by_id(int64_t p_id) const;
    Ref<LocationResource> get_location_by_name(const String &p_name) const;

    void set_actions_by_id(const TypedDictionary<int64_t, ActionResource> &p_actions_by_id);
    TypedDictionary<int64_t, ActionResource> get_actions_by_id() const;

    void set_actions_by_name(const TypedDictionary<String, ActionResource> &p_actions_by_name);
    TypedDictionary<String, ActionResource> get_actions_by_name() const;

    void set_npcs_by_id(const TypedDictionary<int64_t, NPCResource> &p_npcs_by_id);
    TypedDictionary<int64_t, NPCResource> get_npcs_by_id() const;

    void set_npcs_by_name(const TypedDictionary<String, NPCResource> &p_npcs_by_name);
    TypedDictionary<String, NPCResource> get_npcs_by_name() const;

    void set_locations_by_id(const TypedDictionary<int64_t, LocationResource> &p_locations_by_id);
    TypedDictionary<int64_t, LocationResource> get_locations_by_id() const;

    void set_locations_by_name(const TypedDictionary<String, LocationResource> &p_locations_by_name);
    TypedDictionary<String, LocationResource> get_locations_by_name() const;
};

} // namespace godot
