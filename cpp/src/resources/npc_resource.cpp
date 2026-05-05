#include "npc_resource.h"

namespace godot {

void NPCResource::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_display_name", "display_name"), &NPCResource::set_display_name);
    ClassDB::bind_method(D_METHOD("get_display_name"), &NPCResource::get_display_name);
    ClassDB::bind_method(D_METHOD("set_role", "role"), &NPCResource::set_role);
    ClassDB::bind_method(D_METHOD("get_role"), &NPCResource::get_role);
    ClassDB::bind_method(D_METHOD("set_home_location", "home_location"), &NPCResource::set_home_location);
    ClassDB::bind_method(D_METHOD("get_home_location"), &NPCResource::get_home_location);
    ClassDB::bind_method(D_METHOD("set_current_effects", "current_effects"), &NPCResource::set_current_effects);
    ClassDB::bind_method(D_METHOD("get_current_effects"), &NPCResource::get_current_effects);

    BIND_ENUM_CONSTANT(ROLE_HERBALIST);
    BIND_ENUM_CONSTANT(ROLE_BLACKSMITH);
    BIND_ENUM_CONSTANT(ROLE_GUARD);
    BIND_ENUM_CONSTANT(ROLE_STUDENT_MAGE);
    BIND_ENUM_CONSTANT(ROLE_MERCHANT);

    ADD_PROPERTY(PropertyInfo(Variant::STRING, "display_name"), "set_display_name", "get_display_name");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "role", PROPERTY_HINT_ENUM, "Herbalist,Blacksmith,Guard,Student Mage,Merchant"), "set_role", "get_role");
    ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "home_location", PROPERTY_HINT_RESOURCE_TYPE, "LocationResource"), "set_home_location", "get_home_location");
    ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "current_effects", PROPERTY_HINT_ARRAY_TYPE, "WFCEffectResource"), "set_current_effects", "get_current_effects");
}

void NPCResource::set_display_name(const String &p_display_name) {
    display_name = p_display_name;
}

String NPCResource::get_display_name() const {
    return display_name;
}

void NPCResource::set_role(int p_role) {
    if (p_role < ROLE_HERBALIST) {
        role = ROLE_HERBALIST;
        return;
    }

    if (p_role > ROLE_MERCHANT) {
        role = ROLE_MERCHANT;
        return;
    }

    role = static_cast<NPCRole>(p_role);
}

int NPCResource::get_role() const {
    return role;
}

void NPCResource::set_home_location(const Ref<LocationResource> &p_home_location) {
    home_location = p_home_location;
}

Ref<LocationResource> NPCResource::get_home_location() const {
    return home_location;
}

void NPCResource::set_current_effects(const TypedArray<WFCEffectResource> &p_current_effects) {
    current_effects = p_current_effects;
}

TypedArray<WFCEffectResource> NPCResource::get_current_effects() const {
    return current_effects;
}

} // namespace godot
