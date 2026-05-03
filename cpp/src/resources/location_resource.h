#pragma once

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

class LocationResource : public Resource {
    GDCLASS(LocationResource, Resource);

private:
    String display_name = "";
    int max_people = 1;

protected:
    static void _bind_methods();

public:
    void set_display_name(const String &p_display_name);
    String get_display_name() const;

    void set_max_people(int p_max_people);
    int get_max_people() const;
};

} // namespace godot
