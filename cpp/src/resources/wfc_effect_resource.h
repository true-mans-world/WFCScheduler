#pragma once

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

class WFCEffectResource : public Resource {
    GDCLASS(WFCEffectResource, Resource);

public:
    enum EffectScope {
        NPC_LOCAL = 0,
        GLOBAL = 1,
    };

private:
    String effect_name = "";
    EffectScope scope = NPC_LOCAL;

protected:
    static void _bind_methods();

public:
    void set_effect_name(const String &p_effect_name);
    String get_effect_name() const;

    void set_scope(int p_scope);
    int get_scope() const;
};

} // namespace godot

VARIANT_ENUM_CAST(godot::WFCEffectResource::EffectScope);
