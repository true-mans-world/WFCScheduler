#pragma once

#include "location_resource.h"
#include "wfc_effect_resource.h"

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include <cstdint>

namespace godot {

class ActionResource : public Resource {
    GDCLASS(ActionResource, Resource);

public:
    enum ActionCategory {
        CATEGORY_BIOLOGICAL = 0,
        CATEGORY_LEISURE = 1,
        CATEGORY_GATHERING = 2,
        CATEGORY_CRAFTING = 3,
        CATEGORY_TRADING = 4,
        CATEGORY_SECURITY = 5,
        CATEGORY_ACADEMIC = 6,
    };

private:
    String display_name = "";
    ActionCategory category = CATEGORY_BIOLOGICAL;
    TypedArray<int64_t> allowed_roles;
    TypedArray<LocationResource> possible_locations;
    TypedArray<Dictionary> preconditions;
    TypedArray<Dictionary> effects;
    TypedArray<WFCEffectResource> required_effects;
    TypedArray<WFCEffectResource> produced_effects;
    TypedArray<WFCEffectResource> removed_effects;

protected:
    static void _bind_methods();

public:
    void set_display_name(const String &p_display_name);
    String get_display_name() const;

    void set_category(int p_category);
    int get_category() const;

    void set_allowed_roles(const TypedArray<int64_t> &p_allowed_roles);
    TypedArray<int64_t> get_allowed_roles() const;

    void set_possible_locations(const TypedArray<LocationResource> &p_possible_locations);
    TypedArray<LocationResource> get_possible_locations() const;

    void set_preconditions(const TypedArray<Dictionary> &p_preconditions);
    TypedArray<Dictionary> get_preconditions() const;

    void set_effects(const TypedArray<Dictionary> &p_effects);
    TypedArray<Dictionary> get_effects() const;

    void set_required_effects(const TypedArray<WFCEffectResource> &p_required_effects);
    TypedArray<WFCEffectResource> get_required_effects() const;

    void set_produced_effects(const TypedArray<WFCEffectResource> &p_produced_effects);
    TypedArray<WFCEffectResource> get_produced_effects() const;

    void set_removed_effects(const TypedArray<WFCEffectResource> &p_removed_effects);
    TypedArray<WFCEffectResource> get_removed_effects() const;
};

} // namespace godot

VARIANT_ENUM_CAST(godot::ActionResource::ActionCategory);
