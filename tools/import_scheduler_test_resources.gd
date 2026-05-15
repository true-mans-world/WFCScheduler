@tool
extends EditorScript

# Importer for WFCScheduler GDExtension resources.
#
# Version:
# - keeps roles;
# - does not write action category into ActionResource;
# - uses action.category from JSON only to split generated action files into folders:
#     actions/free
#     actions/predefined
# - does not write home_location into NPCResource;
# - links resources in two passes to avoid embedded copies.
#
#
# Important:
# Predefined actions are still real ActionResource files, because NPC predefined_actions
# must reference them. However, they are written to a separate folder and should not be
# loaded as freely selectable actions during generation.

# -------------------------------------------------------------------------
# CONFIG
# -------------------------------------------------------------------------

const INPUT_JSON_PATH := "res://data/wfc_scheduler_assets.json"

const OUTPUT_ROOT := "res://resources/"

const EFFECTS_DIR := OUTPUT_ROOT + "/effects"
const LOCATIONS_DIR := OUTPUT_ROOT + "/locations"

const ACTIONS_ROOT_DIR := OUTPUT_ROOT + "/actions"
const FREE_ACTIONS_DIR := ACTIONS_ROOT_DIR + "/free"
const PREDEFINED_ACTIONS_DIR := ACTIONS_ROOT_DIR + "/predefined"

const NPCS_DIR := OUTPUT_ROOT + "/npcs"
const GLOBAL_STATE_PATH := OUTPUT_ROOT + "/global_state.tres"

# GDExtension class names registered from C++.
const ACTION_CLASS := "ActionResource"
const NPC_CLASS := "NPCResource"
const LOCATION_CLASS := "LocationResource"
const EFFECT_CLASS := "EffectResource"
const PREDEFINED_ACTION_CLASS := "PredefinedActionResource"
const GLOBAL_STATE_CLASS := "GlobalStateResource"

# Direct enum values for roles used in balanced_wfc_scheduler_assets_v1_1_cleaned.json.
# This must match your updated C++ NPCRole enum.
const ROLE_ENUM := {
	"Citizen": 0,
	"Merchant": 1,
	"Guard": 2,
	"Worker": 3,
	"Alchemist": 4,
	"Innkeeper": 5,
}

# EffectResource::EffectScope enum.
# Keep this only if scope is still an enum in C++.
# If scope becomes a string later, change _effect_scope_value() to return scope_name.
const EFFECT_SCOPE_ENUM := {
	"LOCAL": 0,
	"GLOBAL": 1,
	"local": 0,
	"global": 1,
	"NPC Local": 0,
	"NPC_LOCAL": 0,
}

const PREDEFINED_CATEGORIES := {
	"predefined_core": true,
	"predefined_work": true,
}


# -------------------------------------------------------------------------
# ENTRY POINT
# -------------------------------------------------------------------------

func _run() -> void:
	var data := _read_json(INPUT_JSON_PATH)
	if data.is_empty():
		push_error("Import failed: JSON data is empty.")
		return

	_validate_roles(data)
	
	_clear_generated_resources()
	_prepare_output_folders()

	print("")
	print("--- Balanced WFCScheduler resource import started ---")
	print("Input JSON: ", INPUT_JSON_PATH)
	print("Output: ", OUTPUT_ROOT)
	print("Roles are imported directly from JSON enum names.")
	print("Action category is not written into ActionResource.")
	print("Action category is used only to split action files into free/predefined folders.")
	print("NPC home_location is ignored.")

	var effect_paths := _create_effect_resources(data.get("effects", []))
	var location_paths := _create_location_resources(data.get("locations", []))
	var action_paths := _create_blank_action_resources(data.get("actions", []))

	# Reload saved resources before assigning them to other resources.
	var effects_by_name := _load_resource_map(effect_paths, "effect")
	var locations_by_name := _load_resource_map(location_paths, "location")
	var actions_by_name := _load_resource_map(action_paths, "action")

	_fill_action_resources(
		data.get("actions", []),
		action_paths,
		actions_by_name,
		effects_by_name,
		locations_by_name
	)

	# Reload actions after filling references.
	actions_by_name = _load_resource_map(action_paths, "action")

	var global_state := _create_global_state_resource(data, effects_by_name)
	var npcs_by_name := _create_npc_resources(
		data.get("npcs", []),
		effects_by_name,
		actions_by_name
	)

	EditorInterface.get_resource_filesystem().scan()

	var predefined_count := _count_actions_by_predefined_flag(data.get("actions", []), true)
	var free_count := _count_actions_by_predefined_flag(data.get("actions", []), false)

	print("")
	print("Balanced WFCScheduler resources generated successfully.")
	print("Effects:             ", effect_paths.size())
	print("Locations:           ", location_paths.size())
	print("Actions total:       ", action_paths.size())
	print("Actions free:        ", free_count)
	print("Actions predefined:  ", predefined_count)
	print("NPCs:                ", npcs_by_name.size())
	print("Global state:        ", global_state != null)
	print("")
	print("Use these folders in WFCDatabase:")
	print("Free actions only:   ", FREE_ACTIONS_DIR)
	print("Predefined actions:  ", PREDEFINED_ACTIONS_DIR)
	print("NPCs:                ", NPCS_DIR)
	print("Locations:           ", LOCATIONS_DIR)
	print("Effects:             ", EFFECTS_DIR)
	print("Global state:        ", GLOBAL_STATE_PATH)
	print("")
	print("Important:")
	print("- Load FREE_ACTIONS_DIR for normal WFC generation.")
	print("- Do not load PREDEFINED_ACTIONS_DIR as freely selectable actions.")
	print("- NPC predefined_actions still reference ActionResource files from PREDEFINED_ACTIONS_DIR.")
	print("--- Import finished ---")


func _clear_generated_resources() -> void:
	var root_path := OUTPUT_ROOT.trim_suffix("/")

	if root_path.is_empty():
		push_error("OUTPUT_ROOT is empty. Cleanup cancelled.")
		return

	if root_path == "res://" or root_path == "user://":
		push_error("Refusing to delete root project folder. Cleanup cancelled.")
		return

	if not root_path.begins_with("res://resources"):
		push_error(
			"Cleanup cancelled for safety. OUTPUT_ROOT must start with: res://resources/generated_"
		)
		return

	var absolute_root := ProjectSettings.globalize_path(root_path)

	if not DirAccess.dir_exists_absolute(absolute_root):
		print("No previously generated resources found at: ", root_path)
		return

	print("Cleaning previously generated resources: ", root_path)
	_delete_directory_recursive_absolute(absolute_root)

	EditorInterface.get_resource_filesystem().scan()
	print("Cleanup finished.")

func _delete_directory_recursive_absolute(absolute_path: String) -> void:
	var dir := DirAccess.open(absolute_path)

	if dir == null:
		push_error("Cannot open directory for cleanup: " + absolute_path)
		return

	dir.list_dir_begin()

	var item_name := dir.get_next()
	while item_name != "":
		if item_name != "." and item_name != "..":
			var item_path := absolute_path.path_join(item_name)

			if dir.current_is_dir():
				_delete_directory_recursive_absolute(item_path)
			else:
				var file_error := DirAccess.remove_absolute(item_path)
				if file_error != OK:
					push_error(
						"Failed to remove file: %s. Error: %s"
						% [item_path, file_error]
					)

		item_name = dir.get_next()

	dir.list_dir_end()

	var dir_error := DirAccess.remove_absolute(absolute_path)
	if dir_error != OK:
		push_error(
			"Failed to remove directory: %s. Error: %s"
			% [absolute_path, dir_error]
		)

# -------------------------------------------------------------------------
# FIRST PASS: CREATE STANDALONE RESOURCES
# -------------------------------------------------------------------------

func _create_effect_resources(effects_data: Array) -> Dictionary:
	var paths := {}

	for effect_data in effects_data:
		var effect_name := str(effect_data.get("name", ""))
		if effect_name.is_empty():
			push_warning("Skipped effect with empty name.")
			continue

		var effect := _new_resource(EFFECT_CLASS)
		if effect == null:
			continue

		effect.resource_name = effect_name
		_set_if_exists(effect, "effect_name", effect_name)
		_set_if_exists(effect, "scope", _effect_scope_value(str(effect_data.get("scope", "local"))))

		var path := "%s/%s.tres" % [EFFECTS_DIR, _safe_file_name(effect_name)]
		_save_resource(effect, path)
		paths[effect_name] = path

	return paths


func _create_location_resources(locations_data: Array) -> Dictionary:
	var paths := {}

	for location_data in locations_data:
		var location_name := str(location_data.get("name", ""))
		if location_name.is_empty():
			push_warning("Skipped location with empty name.")
			continue

		var location := _new_resource(LOCATION_CLASS)
		if location == null:
			continue

		location.resource_name = location_name
		_set_if_exists(location, "display_name", location_name)
		_set_if_exists(location, "max_people", int(location_data.get("maximum_people_capacity", 1)))

		var path := "%s/%s.tres" % [LOCATIONS_DIR, _safe_file_name(location_name)]
		_save_resource(location, path)
		paths[location_name] = path

	return paths


func _create_blank_action_resources(actions_data: Array) -> Dictionary:
	var paths := {}

	for action_data in actions_data:
		var action_name := str(action_data.get("name", ""))
		if action_name.is_empty():
			push_warning("Skipped action with empty name.")
			continue

		var action := _new_resource(ACTION_CLASS)
		if action == null:
			continue

		action.resource_name = action_name

		_set_if_exists(action, "display_name", action_name)
		_set_if_exists(action, "allowed_roles", _role_array(action_data.get("allowed_roles", [])))

		# Action category is intentionally not written into ActionResource.
		# References are intentionally empty in the first pass.
		_set_if_exists(action, "possible_locations", [])
		_set_if_exists(action, "required_effects", [])
		_set_if_exists(action, "produced_effects", [])
		_set_if_exists(action, "removed_effects", [])

		var path := "%s/%s.tres" % [_action_output_dir(action_data), _safe_file_name(action_name)]
		_save_resource(action, path)
		paths[action_name] = path

	return paths


# -------------------------------------------------------------------------
# SECOND PASS: FILL REFERENCES USING LOADED .tres RESOURCES
# -------------------------------------------------------------------------

func _fill_action_resources(
	actions_data: Array,
	action_paths: Dictionary,
	actions_by_name: Dictionary,
	effects_by_name: Dictionary,
	locations_by_name: Dictionary
) -> void:
	for action_data in actions_data:
		var action_name := str(action_data.get("name", ""))
		if not actions_by_name.has(action_name):
			push_warning("Cannot fill missing action: %s" % action_name)
			continue

		var action: Resource = actions_by_name[action_name]

		_set_if_exists(action, "display_name", action_name)
		_set_if_exists(action, "allowed_roles", _role_array(action_data.get("allowed_roles", [])))

		# Action category is intentionally not written into ActionResource.
		_set_if_exists(
			action,
			"possible_locations",
			_location_array(action_data.get("possible_locations", []), locations_by_name, action_name)
		)
		_set_if_exists(
			action,
			"required_effects",
			_effect_array(action_data.get("required_effects", []), effects_by_name, action_name)
		)
		_set_if_exists(
			action,
			"produced_effects",
			_effect_array(action_data.get("produced_effects", []), effects_by_name, action_name)
		)
		_set_if_exists(
			action,
			"removed_effects",
			_effect_array(action_data.get("removed_effects", []), effects_by_name, action_name)
		)

		_save_resource(action, action_paths[action_name])


func _create_npc_resources(
	npcs_data: Array,
	effects_by_name: Dictionary,
	actions_by_name: Dictionary
) -> Dictionary:
	var result := {}

	for npc_data in npcs_data:
		var npc_name := str(npc_data.get("name", ""))
		if npc_name.is_empty():
			push_warning("Skipped NPC with empty name.")
			continue

		var npc := _new_resource(NPC_CLASS)
		if npc == null:
			continue

		npc.resource_name = npc_name

		_set_if_exists(npc, "display_name", npc_name)
		_set_if_exists(npc, "role", _role_value(str(npc_data.get("role", ""))))

		# home_location is intentionally ignored because it is not used by the scheduler.

		_set_if_exists(
			npc,
			"current_effects",
			_effect_array(npc_data.get("effects", []), effects_by_name, npc_name)
		)

		var predefined_actions := []
		for predefined_data in npc_data.get("predefined_actions", []):
			var predefined := _create_predefined_action_resource(predefined_data, actions_by_name, npc_name)
			if predefined != null:
				predefined_actions.append(predefined)

		_set_if_exists(npc, "predefined_actions", predefined_actions)

		var path := "%s/%s.tres" % [NPCS_DIR, _safe_file_name(npc_name)]
		_save_resource(npc, path)

		# Reloading is not required for result here, but it keeps the map consistent.
		var loaded_npc := _load_resource(path)
		result[npc_name] = loaded_npc if loaded_npc != null else npc

	return result


func _create_predefined_action_resource(
	predefined_data: Dictionary,
	actions_by_name: Dictionary,
	npc_name: String
) -> Resource:
	var predefined := _new_resource(PREDEFINED_ACTION_CLASS)
	if predefined == null:
		return null

	var action_name := str(predefined_data.get("action", ""))
	if not actions_by_name.has(action_name):
		push_warning("NPC '%s' references unknown predefined action: %s" % [npc_name, action_name])
		return null

	var action_ref: Resource = actions_by_name[action_name]
	if action_ref.resource_path.is_empty():
		push_warning(
			"Predefined action '%s' used by '%s' has empty resource_path. "
			+ "This can cause embedded action copies."
			% [action_name, npc_name]
		)

	predefined.resource_name = "%s_%s" % [npc_name, action_name]
	_set_if_exists(predefined, "action", action_ref)
	_set_if_exists(predefined, "start_time_slot", int(predefined_data.get("start_time_slot", 0)))
	_set_if_exists(predefined, "duration", int(predefined_data.get("duration", 1)))
	_set_if_exists(predefined, "repeat_daily", bool(predefined_data.get("repeat_daily", true)))

	return predefined


func _create_global_state_resource(data: Dictionary, effects_by_name: Dictionary) -> Resource:
	var global_state := _new_resource(GLOBAL_STATE_CLASS)
	if global_state == null:
		return null

	global_state.resource_name = "Generated Global State"

	# Optional JSON field. If absent, the generated global state starts empty.
	var initial_global_effect_names: Array = data.get("initial_global_effects", [])
	var global_effects := _effect_array(initial_global_effect_names, effects_by_name, "global_state")

	_set_if_exists(global_state, "global_effects", global_effects)
	_save_resource(global_state, GLOBAL_STATE_PATH)

	return _load_resource(GLOBAL_STATE_PATH)


# -------------------------------------------------------------------------
# ACTION FOLDER SPLIT
# -------------------------------------------------------------------------

func _action_output_dir(action_data: Dictionary) -> String:
	if _is_predefined_action_data(action_data):
		return PREDEFINED_ACTIONS_DIR

	return FREE_ACTIONS_DIR


func _is_predefined_action_data(action_data: Dictionary) -> bool:
	var category := str(action_data.get("category", ""))
	return PREDEFINED_CATEGORIES.has(category)


func _count_actions_by_predefined_flag(actions_data: Array, predefined: bool) -> int:
	var count := 0

	for action_data in actions_data:
		if _is_predefined_action_data(action_data) == predefined:
			count += 1

	return count


# -------------------------------------------------------------------------
# ROLE AND EFFECT CONVERSION HELPERS
# -------------------------------------------------------------------------

func _validate_roles(data: Dictionary) -> void:
	var unknown_roles := {}

	for role_name_raw in data.get("roles", []):
		var role_name := str(role_name_raw)
		if not ROLE_ENUM.has(role_name):
			unknown_roles[role_name] = true

	for action_data in data.get("actions", []):
		for role_name_raw in action_data.get("allowed_roles", []):
			var role_name := str(role_name_raw)
			if not ROLE_ENUM.has(role_name):
				unknown_roles[role_name] = true

	for npc_data in data.get("npcs", []):
		var role_name := str(npc_data.get("role", ""))
		if not ROLE_ENUM.has(role_name):
			unknown_roles[role_name] = true

	if not unknown_roles.is_empty():
		push_error(
			"Unknown roles found in JSON: %s. "
			+ "Add them to ROLE_ENUM in the importer and to NPCRole in C++."
			% str(unknown_roles.keys())
		)


func _role_value(role_name: String) -> int:
	if ROLE_ENUM.has(role_name):
		return int(ROLE_ENUM[role_name])

	push_warning("Unknown role '%s'. Fallback Citizen will be used." % role_name)
	return ROLE_ENUM["Citizen"]


func _role_array(role_names: Array) -> Array:
	var result := []
	var seen := {}

	for role_name_raw in role_names:
		var value := _role_value(str(role_name_raw))
		if seen.has(value):
			continue
		seen[value] = true
		result.append(value)

	return result


func _effect_scope_value(scope_name: String) -> int:
	if EFFECT_SCOPE_ENUM.has(scope_name):
		return int(EFFECT_SCOPE_ENUM[scope_name])

	var upper := scope_name.to_upper()
	if EFFECT_SCOPE_ENUM.has(upper):
		return int(EFFECT_SCOPE_ENUM[upper])

	push_warning("Unknown effect scope '%s'. Fallback scope LOCAL will be used." % scope_name)
	return EFFECT_SCOPE_ENUM["LOCAL"]


func _effect_array(effect_names: Array, effects_by_name: Dictionary, owner_name: String) -> Array:
	var result := []

	for effect_name_raw in effect_names:
		var effect_name := str(effect_name_raw)
		if not effects_by_name.has(effect_name):
			push_warning("Unknown effect '%s' referenced by '%s'." % [effect_name, owner_name])
			continue

		var effect_ref: Resource = effects_by_name[effect_name]
		if effect_ref.resource_path.is_empty():
			push_warning(
				"Effect '%s' referenced by '%s' has empty resource_path. "
				+ "It may be embedded instead of linked."
				% [effect_name, owner_name]
			)

		result.append(effect_ref)

	return result


func _location_array(location_names: Array, locations_by_name: Dictionary, owner_name: String) -> Array:
	var result := []

	for location_name_raw in location_names:
		var location_name := str(location_name_raw)
		if not locations_by_name.has(location_name):
			push_warning("Unknown location '%s' referenced by '%s'." % [location_name, owner_name])
			continue

		var location_ref: Resource = locations_by_name[location_name]
		if location_ref.resource_path.is_empty():
			push_warning(
				"Location '%s' referenced by '%s' has empty resource_path. "
				+ "It may be embedded instead of linked."
				% [location_name, owner_name]
			)

		result.append(location_ref)

	return result


# -------------------------------------------------------------------------
# PROPERTY HELPER
# -------------------------------------------------------------------------

func _set_if_exists(object: Object, property_name: String, value: Variant) -> bool:
	for property_info in object.get_property_list():
		if str(property_info.get("name", "")) == property_name:
			object.set(property_name, value)
			return true

	push_warning(
		"Property '%s' does not exist on '%s'. Value was skipped."
		% [property_name, object.get_class()]
	)
	return false


# -------------------------------------------------------------------------
# RESOURCE LOADING AND SAVING
# -------------------------------------------------------------------------

func _load_resource_map(paths_by_name: Dictionary, kind: String) -> Dictionary:
	var result := {}

	for item_name in paths_by_name.keys():
		var path: String = paths_by_name[item_name]
		var loaded := _load_resource(path)
		if loaded == null:
			push_warning("Could not reload %s resource '%s' from %s." % [kind, item_name, path])
			continue

		if loaded.resource_path.is_empty():
			push_warning(
				"Reloaded %s resource '%s' has empty resource_path. "
				+ "External references may not be saved correctly."
				% [kind, item_name]
			)

		result[item_name] = loaded

	return result


func _load_resource(path: String) -> Resource:
	var loaded = ResourceLoader.load(path, "", ResourceLoader.CACHE_MODE_REPLACE)

	if loaded == null:
		loaded = ResourceLoader.load(path)

	if loaded == null:
		return null

	if not loaded is Resource:
		push_warning("Loaded object is not a Resource: %s" % path)
		return null

	return loaded as Resource


func _new_resource(custom_class_name: String) -> Resource:
	var object = ClassDB.instantiate(custom_class_name)

	if object == null:
		push_error(
			"Could not instantiate class '%s'. "
			+ "Make sure the GDExtension is compiled, loaded, and the class is registered."
			% custom_class_name
		)
		return null

	if not object is Resource:
		push_error("Class is not a Resource: %s" % custom_class_name)
		return null

	return object as Resource


func _save_resource(resource: Resource, path: String) -> void:
	var err := ResourceSaver.save(resource, path)
	if err != OK:
		push_error("Could not save resource: %s. Error: %s" % [path, err])


# -------------------------------------------------------------------------
# FILE HELPERS
# -------------------------------------------------------------------------

func _read_json(path: String) -> Dictionary:
	if not FileAccess.file_exists(path):
		push_error("JSON file does not exist: %s" % path)
		return {}

	var text := FileAccess.get_file_as_string(path)
	var parsed = JSON.parse_string(text)

	if parsed == null:
		push_error("Failed to parse JSON: %s" % path)
		return {}

	if typeof(parsed) != TYPE_DICTIONARY:
		push_error("Root JSON value must be a Dictionary/Object.")
		return {}

	return parsed


func _prepare_output_folders() -> void:
	for dir_path in [
		OUTPUT_ROOT,
		EFFECTS_DIR,
		LOCATIONS_DIR,
		ACTIONS_ROOT_DIR,
		FREE_ACTIONS_DIR,
		PREDEFINED_ACTIONS_DIR,
		NPCS_DIR,
	]:
		_make_dir(dir_path)


func _make_dir(path: String) -> void:
	var absolute_path := ProjectSettings.globalize_path(path)
	var err := DirAccess.make_dir_recursive_absolute(absolute_path)
	if err != OK:
		push_error("Could not create folder: %s. Error: %s" % [path, err])


func _safe_file_name(value: String) -> String:
	var result := value.strip_edges().to_lower()
	result = result.replace(" ", "_")
	result = result.replace("/", "_")
	result = result.replace("\\", "_")
	result = result.replace(":", "_")
	result = result.replace("*", "_")
	result = result.replace("?", "_")
	result = result.replace("\"", "_")
	result = result.replace("<", "_")
	result = result.replace(">", "_")
	result = result.replace("|", "_")
	result = result.replace("'", "")
	result = result.replace(",", "_")
	result = result.replace(".", "_")

	if result.is_empty():
		result = "unnamed_resource"

	return result
