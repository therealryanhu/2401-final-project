/* Main simulation loop */

#include "common.h"
#include "tools.h"
#include <stdbool.h>
#include <stdio.h>

#include "defs.h"
#include <string.h>

/*
This function is a helper function, used to calculate the hunters that are
done their remaining turns already.
*/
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

void print_actual_ghost(enum GhostType ghost)
{
	if (ghost == GH_POLTERGEIST) {
		printf("You found a poltergeist...\n");
	} else if (ghost == GH_NAPPA) {
		printf("You found a nappa...\n");
	} else if (ghost == GH_WISP) {
		printf("You found a wisp...\n");
	} else if (ghost == GH_BANSHEE) {
		printf("You found a banshee...\n");
	} else if (ghost == GH_BULLIES) {
		printf("You found the bullies...\n");
	} else if (ghost == GH_PHANTOM) {
		printf("You found a phantom...\n");
	} else if (ghost == GH_WRAITH) {
		printf("You found a wraith...\n");
	} else if (ghost == GH_SHADE) {
		printf("You found a shade...\n");
	} else if (ghost == GH_PERONA) {
		printf("You found a perona...\n");
	} else if (ghost == GH_SPIRIT) {
		printf("You found a spirit...\n");
	} else {
		printf("this is not a ghost... very spooky...\n");
	}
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

	// no threaded
	if (config.threaded) {
		fprintf(stderr, "threads not implemented\n");
		return 1;
	}

	/*
	This is the main loop of the program, where the loop runs until either the ghost leaves the building
	or the hunters run out of remaining turns.
	*/
	while (ghost.location != NULL || hunters_active_helper(&building) > 0) {
		if (ghost.location != NULL) {
			err = ghost_turn(&ghost);
			if (err != C_OK)
				return printerr(
					"There was an error on the ghosts turn.\n",
					err);
		}

		for (int i = 0; i < building.hunters_count; i++) {
			if (building.hunters[i]->remaining_turns <= 0) {
				continue;
			}

			err = hunter_turn(&building, building.hunters[i], ghost,
					  config.fear_max);
			if (err != C_OK) {
				return printerr(
					"There was an error on the hunters turn.\n",
					err);
			}
		}
	}

	// To close the recorders
	recorder_close(&ghost.rec);
	for (int i = 0; i < building.hunters_count; i++) {
		recorder_close(&building.hunters[i]->rec);
	}

	//Print the results
	building_print(&building);

	// each hunters' exit reason
	printf("Each hunters' exit reason:\n");
	for (int i = 0; i < building.hunters_count; i++) {
		printf("%d. ", building.hunters[i]->id);
		printf("%s: ", building.hunters[i]->name);
		printf("%s\n",
		       exit_reason_to_string(building.hunters[i]->exit_reason));
	}

	// identified ghost
	enum GhostType identifed_ghost;

	printf("Identified ghost: ");
	if (evidence_identifies_ghost(building.van.case_board,
				      &identifed_ghost)) {
		printf("%s\n", ghost_to_string(identifed_ghost));
		print_actual_ghost(identifed_ghost);
	} else {
		printf("No ghost identified.\n");
	}

	// building cleanup
	building_cleanup(&building);

	return C_OK;
}
