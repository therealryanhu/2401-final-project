#include <stdio.h>

#include "defs.h"

/* A starting point: change this file however you like. */

static int hunters_active_helper(const Building *building) {
	int count = 0;
	for (int i = 0; i < building -> hunters_count; i++) {
		if (building -> hunters[i] -> remaining_turns > 0) {
			count++;
		}
	}
	return count;
}//end of hunters_active_helper method

int main(int argc, char *argv[])
{
	struct Config config;
	if (tools_parse_args(argc, argv, &config) != C_OK)
		return 1;

	//load the building, then the crew, then place the ghost.
	struct Building building;
	if (building_load(&building, config.building) != C_OK) {
		fprintf(stderr, "There was an error in building_load.\n");
		return 1;
	}
	if (hunters_load(&building, config.crew) != C_OK) {
		fprintf(stderr, "There was an error in hunters_load.\n");
		return 1;
	}

	struct Ghost ghost;
	if (ghost_place(&ghost, &building) != C_OK) {
		fprintf(stderr, "There was an error placing the ghost.\n");
		return 1;
	}

	//Run the drill: sequential, or threaded with --threaded.
	if (config.threaded)
		return 1;

	while (ghost.location != NULL || hunters_active_helper(&building) > 0) {
		if (ghost.location != NULL) {
			if (ghost_turn(&ghost) != C_OK) {
				fprintf(stderr, "There was an error on the ghosts turn.\n");
				return 1;
			}
		}	

		for (int i = 0; i < building.hunters_count; i++) {
			if (building.hunters[i] -> remaining_turns > 0) {
				if (hunter_turn(&building, building.hunters[i], config.fear_max) != C_OK) {
					fprintf(stderr, "There was an error on the hunters turn.\n");
					return 1;
				}
			}
		}
	} 

	//To close the recorders 
	recorder_close(&ghost.rec);
	for (int i = 0; i < building.hunters_count; i++) {
		recorder_close(&building.hunters[i] -> rec);
	}
	

	// TODO: print the results.
	building_print(&building);

	// building cleanup
	building_cleanup(&building);

	return 0;
}
