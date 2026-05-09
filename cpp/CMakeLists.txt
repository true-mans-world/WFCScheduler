cmake_minimum_required(VERSION 3.31)
project(wfc_scheduler LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)

set(GDEXTENSION_FILE "wfc_scheduler.gdextension")
set(GODOT_TARGET_VERSION 4.5)

include(FetchContent)
FetchContent_Declare(godot_cpp
		GIT_REPOSITORY https://github.com/godotengine/godot-cpp
		GIT_TAG godot-${GODOT_TARGET_VERSION}-stable)
FetchContent_MakeAvailable(godot_cpp)

add_library(${PROJECT_NAME} SHARED
		src/resources/location_resource.h
		src/resources/location_resource.cpp
		src/resources/npc_resource.h
		src/resources/npc_resource.cpp
		src/resources/action_resource.h
		src/resources/action_resource.cpp
		src/resources/effect_resource.h
		src/resources/effect_resource.cpp
		src/resources/global_state_resource.h
		src/resources/global_state_resource.cpp
		src/scheduler/wfc_schedule.h
		src/scheduler/wfc_schedule.cpp
		src/scheduler/wfc_schedule_grid.h
		src/scheduler/wfc_schedule_grid.cpp
		src/scheduler/wfc_scheduler.h
		src/scheduler/wfc_scheduler.cpp
		src/scheduler/wfc_schedule_test.h
		src/scheduler/wfc_schedule_test.cpp
		src/wfc_database.h
		src/wfc_database.cpp
        src/register_types.h
        src/register_types.cpp
)
target_sources(${PROJECT_NAME} PRIVATE "${GDEXTENSION_FILE}")
target_link_libraries(${PROJECT_NAME} PRIVATE godot::cpp)

set_target_properties(${PROJECT_NAME} PROPERTIES
		OUTPUT_NAME   ${PROJECT_NAME}.$<LOWER_CASE:$<PLATFORM_ID>>.template_$<LOWER_CASE:$<CONFIG>>.x86_64
		RESOURCE "${GDEXTENSION_FILE}"
)

install(TARGETS ${PROJECT_NAME}
		LIBRARY DESTINATION ${CMAKE_SOURCE_DIR}/../bin/
		RUNTIME DESTINATION ${CMAKE_SOURCE_DIR}/../bin/
		RESOURCE DESTINATION ${CMAKE_SOURCE_DIR}/../bin/
)
