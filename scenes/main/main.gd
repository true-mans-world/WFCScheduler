extends Node

func _ready() -> void:
	var gen_seed := randi();
	
	var database := WFCDatabase.new();
	database.load_locations_from_folder("res://resources/locations");
	database.load_effects_from_folder("res://resources/effects");
	database.load_actions_from_folder("res://resources/actions");
	database.load_npcs_from_folder("res://resources/npcs");
	database.load_global_state_from_file("res://resources/predefined_state.tres");
	
	var scheduler_test = WFCScheduleTest.create(database);
	scheduler_test.run_npc_count_tests("res://output/metrics.csv");
	
	#var scheduler := WFCScheduler.create(database);
	#var schedule := scheduler.make_schedule(1, gen_seed);
	
	#var schedule_file := FileAccess.open("res://output/schedule.csv", FileAccess.WRITE);
	#if not schedule_file:
		#push_error("Failed to open file \"res://output/schedule.csv\", Error: %s" % 
			#str(FileAccess.get_open_error()))
	#
	#for n in schedule.get_number_of_npcs():
		#var row = PackedStringArray();
		#for t in schedule.get_number_of_hours():
			#var action := schedule.get(n, t)
			#row.append(action.action.display_name);
		#schedule_file.store_csv_line(row);
	#
	#schedule_file.close();
	get_tree().quit();
