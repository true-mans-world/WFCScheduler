#include "register_types.h"

#include <gdextension_interface.h>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

#include "resources/action_resource.h"
#include "resources/effect_resource.h"
#include "resources/global_state_resource.h"
#include "resources/location_resource.h"
#include "resources/npc_resource.h"
#include "scheduler/wfc_schedule_test.h"
#include "scheduler/wfc_scheduler.h"
#include "wfc_database.h"

using namespace godot;

void initialize_example_module(ModuleInitializationLevel p_level)
{
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE)
	{
		return;
	}

	GDREGISTER_CLASS(PredefinedActionResource);
	GDREGISTER_CLASS(NPCResource);
	GDREGISTER_CLASS(ActionResource);
	GDREGISTER_CLASS(LocationResource);
	GDREGISTER_CLASS(EffectResource);
	GDREGISTER_CLASS(GlobalStateResource);
	GDREGISTER_CLASS(WFCDatabase);
	GDREGISTER_CLASS(WFCScheduledAction);
	GDREGISTER_CLASS(WFCSchedule);
	GDREGISTER_CLASS(WFCScheduler);
	GDREGISTER_CLASS(WFCScheduleTest);
}

void uninitialize_example_module(ModuleInitializationLevel p_level)
{
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE)
	{
		return;
	}
}

extern "C"
{
	// Initialization.
	GDExtensionBool GDE_EXPORT library_init(GDExtensionInterfaceGetProcAddress p_get_proc_address,
											const GDExtensionClassLibraryPtr p_library,
											GDExtensionInitialization* r_initialization)
	{
		godot::GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);

		init_obj.register_initializer(initialize_example_module);
		init_obj.register_terminator(uninitialize_example_module);
		init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);

		return init_obj.init();
	}
}
