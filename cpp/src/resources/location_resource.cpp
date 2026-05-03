#include "location_resource.h"

#include <godot_cpp/core/property_info.hpp>

namespace godot {

void LocationResource::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_display_name", "display_name"), &LocationResource::set_display_name);
    ClassDB::bind_method(D_METHOD("get_display_name"), &LocationResource::get_display_name);
    ClassDB::bind_method(D_METHOD("set_max_people", "max_people"), &LocationResource::set_max_people);
    ClassDB::bind_method(D_METHOD("get_max_people"), &LocationResource::get_max_people);

    ADD_PROPERTY(PropertyInfo(Variant::STRING, "display_name"), "set_display_name", "get_display_name");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "max_people"), "set_max_people", "get_max_people");
}

void LocationResource::set_display_name(const String &p_display_name) {
    display_name = p_display_name;
}

String LocationResource::get_display_name() const {
    return display_name;
}

void LocationResource::set_max_people(int p_max_people) {
    max_people = p_max_people < 1 ? 1 : p_max_people;
}

int LocationResource::get_max_people() const {
    return max_people;
}

} // namespace godot
