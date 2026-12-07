#include "common.h"
#include <stdio.h>

#include "defs.h"

/* A starting point: change this file however you like. */

static int hunters_active_helper(const Building *building)
{
	int count = 0;
	for (int i = 0; i < building->hunters_count; i++) {
		if (building->hunters[i]->remaining_turns > 0) {
			count++;
		}
	}
	return count;
} //end of hunters_active_helper method

int printerr(const char *message, int code)
{
	fprintf(stderr, "%s", message);
	fprintf(stderr, "%s", c_strerror(code));
	fprintf(stderr, "\n");

	return code;
}

int main(int argc, char *argv[])
{
	int err = C_OK;

	struct Config config;
	if (tools_parse_args(argc, argv, &config) != C_OK) {
		fprintf(stderr, "failed to parse args\n");
		return 1;
	}

	//load the building, then the crew, then place the ghost.
	struct Building building;

	if ((err = building_load(&building, config.building)) != C_OK)
		return printerr("There was an error in building_load\n", err);

	if ((err = hunters_load(&building, config.crew)) != C_OK)
		return printerr("There was an error in hunters_load.\n", err);

	struct Ghost ghost;
	if ((err = ghost_place(&ghost, &building)) != C_OK)
		return printerr("There was an error placing the ghost.\n", err);

	//Run the drill: sequential, or threaded with --threaded.
	if (config.threaded) {
		fprintf(stderr, "threads not implemented\n");
		return 1;
	}

	while (ghost.location != NULL || hunters_active_helper(&building) > 0) {
		if (ghost.location == NULL) {
			fprintf(stderr, "ghost location is null\n");
			return 1;
		}

		err = ghost_turn(&ghost);
		if (err != C_OK)
			printerr("There was an error on the ghosts turn.\n",
				 err);

		for (int i = 0; i < building.hunters_count; i++) {
			if (building.hunters[i]->remaining_turns > 0) {
				err = hunter_turn(&building,
						  building.hunters[i],
						  config.fear_max);
				if (err != C_OK)
					printerr(
						"There was an error on the hunters turn.\n",
						err);
			}
		}
	}

	//To close the recorders
	recorder_close(&ghost.rec);
	for (int i = 0; i < building.hunters_count; i++) {
		recorder_close(&building.hunters[i]->rec);
	}

	// TODO: print the results.
	building_print(&building);

	// building cleanup
	building_cleanup(&building);

	return C_OK;
}
