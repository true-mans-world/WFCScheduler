@tool
extends EditorScript

# ----------------------------
# CONFIG
# ----------------------------

const INPUT_JSON_PATH := "res://test_scheduler_data.json"
const OUTPUT_ROOT := "res://resources"

# Rename these if your GDExtension classes use different names.
const ACTION_CLASS := "ActionResource"
const NPC_CLASS := "NPCResource"
const LOCATION_CLASS := "LocationResource"
const EFFECT_CLASS := "EffectResource"
const PREDEFINED_ACTION_CLASS := "PredefinedActionResource"

# If your C++ resources store enum values as ints, set these to true.
# If they store roles/effect scopes as strings/StringNames, leave false.
const ROLE_AS_INT := true
const EFFECT_SCOPE_AS_INT := true

# If your ActionResource stores actual references to LocationResource / EffectResource,
# leave these true. If it stores only names/ids, set them false.
const LINK_LOCATIONS_AS_RESOURCES := true
const LINK_EFFECTS_AS_RESOURCES := true
const LINK_ACTIONS_AS_RESOURCES := true

const ROLE_ENUM := {
	"guard": 0,
	"merchant": 1,
	"cook": 2,
	"healer": 3,
	"villager": 4
}

const EFFECT_SCOPE_ENUM := {
	"LOCAL": 0,
	"GLOBAL": 1
}


# ----------------------------
# ENTRY POINT
# ----------------------------

func _run() -> void:
	var data := _read_json(INPUT_JSON_PATH)
	if data.is_empty():
		push_error("Import failed: JSON data is empty.")
		return

	_prepare_output_folders()

	print("_create_effect_resources")
	var effects_by_name := _create_effect_resources(data.get("effects", []))
	print("_create_location_resources")
	var locations_by_name := _create_location_resources(data.get("locations", []))
	print("_create_action_resources")
	var actions_by_name := _create_action_resources(
		data.get("actions", []),
		effects_by_name,
		locations_by_name
	)
	print("_create_npc_resources")
	var npcs_by_name := _create_npc_resources(
		data.get("npcs", []),
		effects_by_name,
		actions_by_name
	)

	print("")
	print("Scheduler test resources generated successfully.")
	print("Effects: ", effects_by_name.size())
	print("Locations: ", locations_by_name.size())
	print("Actions: ", actions_by_name.size())
	print("NPCs: ", npcs_by_name.size())
	print("Output folder: ", OUTPUT_ROOT)


# ----------------------------
# RESOURCE CREATION
# ----------------------------

func _create_effect_resources(effects_data: Array) -> Dictionary:
	var result := {}

	for effect_data in effects_data:
		var effect := _new_resource(EFFECT_CLASS)
		if effect == null:
			continue

		var effect_name: String = effect_data.get("name", "")
		var scope_value = _effect_scope_value(effect_data.get("scope", "LOCAL"))

		_set_any(effect, ["effect_name"], effect_name)
		_set_any(effect, ["scope"], scope_value)

		var path := "%s/effects/%s.tres" % [OUTPUT_ROOT, _safe_file_name(effect_name)]
		_save_resource(effect, path)

		result[effect_name] = effect

	return result


func _create_location_resources(locations_data: Array) -> Dictionary:
	var result := {}

	for location_data in locations_data:
		var location := _new_resource(LOCATION_CLASS)
		if location == null:
			continue

		var location_name: String = location_data.get("name", "")
		var capacity: int = int(location_data.get("maximum_people_capacity", 1))

		_set_any(location, ["display_name"], location_name)
		_set_any(location, ["max_people"], capacity)

		var path := "%s/locations/%s.tres" % [OUTPUT_ROOT, _safe_file_name(location_name)]
		_save_resource(location, path)

		result[location_name] = location

	return result


func _create_action_resources(
	actions_data: Array,
	effects_by_name: Dictionary,
	locations_by_name: Dictionary
) -> Dictionary:
	var result := {}

	for action_data in actions_data:
		var action := _new_resource(ACTION_CLASS)
		if action == null:
			continue

		var action_name: String = action_data.get("name", "")

		_set_any(action, ["display_name"], action_name)
		_set_any(action, ["category"], action_data.get("category", ""))

		_set_any(
			action,
			["allowed_roles"],
			_role_array(action_data.get("allowed_roles", []))
		)
		
		_set_any(
			action,
			["possible_locations"],
			_location_array(action_data.get("possible_locations", []), locations_by_name)
		)

		_set_any(
			action,
			["required_effects"],
			_effect_array(action_data.get("required_effects", []), effects_by_name)
		)
		
		_set_any(
			action,
			["produced_effects"],
			_effect_array(action_data.get("produced_effects", []), effects_by_name)
		)

		_set_any(
			action,
			["removed_effects"],
			_effect_array(action_data.get("removed_effects", []), effects_by_name)
		)

		var path := "%s/actions/%s.tres" % [OUTPUT_ROOT, _safe_file_name(action_name)]
		_save_resource(action, path)
		
		result[action_name] = action

	return result


func _create_npc_resources(
	npcs_data: Array,
	effects_by_name: Dictionary,
	actions_by_name: Dictionary
) -> Dictionary:
	var result := {}

	for npc_data in npcs_data:
		var npc := _new_resource(NPC_CLASS)
		if npc == null:
			continue

		var npc_name: String = npc_data.get("name", "")

		_set_any(npc, ["display_name"], npc_name)
		_set_any(npc, ["role"], _role_value(npc_data.get("role", "")))

		_set_any(
			npc,
			["current_effects"],
			_effect_array(npc_data.get("effects", []), effects_by_name)
		)

		var predefined_actions := []
		for predefined_data in npc_data.get("predefined_actions", []):
			var predefined := _create_predefined_action_resource(predefined_data, actions_by_name)
			if predefined != null:
				predefined_actions.append(predefined)

		_set_any(
			npc,
			["predefined_actions"],
			predefined_actions
		)

		var path := "%s/npcs/%s.tres" % [OUTPUT_ROOT, _safe_file_name(npc_name)]
		_save_resource(npc, path)

		result[npc_name] = npc

	return result


func _create_predefined_action_resource(
	predefined_data: Dictionary,
	actions_by_name: Dictionary
) -> Resource:
	var predefined := _new_resource(PREDEFINED_ACTION_CLASS)
	if predefined == null:
		return null

	var action_name: String = predefined_data.get("action", "")
	var action_value = action_name

	if LINK_ACTIONS_AS_RESOURCES:
		if not actions_by_name.has(action_name):
			push_warning("Unknown predefined action: %s" % action_name)
			return null

	action_value = actions_by_name[action_name]

	_set_any(predefined, ["action"], action_value)
	_set_any(predefined, ["start_time_slot"], int(predefined_data.get("start_time_slot", 0)))
	_set_any(predefined, ["duration"], int(predefined_data.get("duration", 1)))
	_set_any(predefined, ["repeat_daily"], bool(predefined_data.get("repeat_daily", true)))

	return predefined


# ----------------------------
# CONVERSION HELPERS
# ----------------------------

func _role_value(role_name: String):
	if ROLE_AS_INT:
		if not ROLE_ENUM.has(role_name):
			push_warning("Unknown role: %s" % role_name)
			return -1

		return ROLE_ENUM[role_name]

	return role_name


func _role_array(role_names: Array) -> Array:
	var result := []

	for role_name in role_names:
		result.append(_role_value(str(role_name)))

	return result


func _effect_scope_value(scope_name: String):
	if EFFECT_SCOPE_AS_INT:
		if not EFFECT_SCOPE_ENUM.has(scope_name):
			push_warning("Unknown effect scope: %s" % scope_name)
			return 0

		return EFFECT_SCOPE_ENUM[scope_name]

	return scope_name


func _effect_array(effect_names: Array, effects_by_name: Dictionary) -> Array:
	var result := []

	for effect_name_raw in effect_names:
		var effect_name := str(effect_name_raw)

		if LINK_EFFECTS_AS_RESOURCES:
			if not effects_by_name.has(effect_name):
				push_warning("Unknown effect: %s" % effect_name)
				continue

			result.append(effects_by_name[effect_name])
		else:
			result.append(effect_name)

	return result


func _location_array(location_names: Array, locations_by_name: Dictionary) -> Array:
	var result := []

	for location_name_raw in location_names:
		var location_name := str(location_name_raw)

		if LINK_LOCATIONS_AS_RESOURCES:
			if not locations_by_name.has(location_name):
				push_warning("Unknown location: %s" % location_name)
				continue

			result.append(locations_by_name[location_name])
		else:
			result.append(location_name)

	return result


# ----------------------------
# GENERIC GODOT HELPERS
# ----------------------------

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
	_make_dir(OUTPUT_ROOT)
	_make_dir("%s/effects" % OUTPUT_ROOT)
	_make_dir("%s/locations" % OUTPUT_ROOT)
	_make_dir("%s/actions" % OUTPUT_ROOT)
	_make_dir("%s/npcs" % OUTPUT_ROOT)


func _make_dir(path: String) -> void:
	var absolute_path := ProjectSettings.globalize_path(path)
	var err := DirAccess.make_dir_recursive_absolute(absolute_path)

	if err != OK:
		push_error("Could not create folder: %s. Error: %s" % [path, err])


func _new_resource(custom_class_name: String) -> Resource:
	var object = ClassDB.instantiate(custom_class_name)
	
	if object == null:
		push_error("Could not instantiate class: %s" % custom_class_name)
		return null

	if not object is Resource:
		push_error("Class is not a Resource: %s" % custom_class_name)
		return null

	return object as Resource


func _save_resource(resource: Resource, path: String) -> void:
	var err := ResourceSaver.save(resource, path)

	if err != OK:
		push_error("Could not save resource: %s. Error: %s" % [path, err])


func _set_any(object: Object, possible_names: Array, value) -> void:
	var existing_properties := {}

	for property_info in object.get_property_list():
		existing_properties[property_info.name] = true

	for property_name in possible_names:
		if existing_properties.has(property_name):
			object.set(property_name, value)
			return

	push_warning(
		"None of these properties exist on %s: %s" %
		[object.get_class(), str(possible_names)]
	)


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

	if result.is_empty():
		result = "unnamed_resource"

	return result
