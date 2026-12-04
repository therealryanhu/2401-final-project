#include <stdio.h>

#include "defs.h"

/* A starting point: change this file however you like. */
int main(int argc, char *argv[])
{
	struct Config config;
	if (tools_parse_args(argc, argv, &config) != C_OK)
		return 1;

	// TODO: load the building, then the crew, then place the ghost.
	struct Building *building;
	building_load(building, config.building);
	hunters_load(building, config.crew);
	/* place ghost here */

	// TODO: run the drill: sequential, or threaded with --threaded.
	if (config.threaded)
		return 1;

	// TODO: print the results.
	building_print(building);

	// building cleanup
	building_cleanup(building);

	return 0;
}
