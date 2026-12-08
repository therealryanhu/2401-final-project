#include "common.h"
#include "defs.h"
#include "tools.h"
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

int hunter_turn(Building *building, Hunter *hunter, Ghost ghost, int fear_max)
{
	if (building == NULL || hunter == NULL)
		return C_ERR_BAD_ARG;

	int err;

	// Fear: rises if the ghost is here
	if (hunter->location == ghost.location)
		hunter->fear++;

	// Leave? Dawn, or too afraid?
	if (hunter->fear >= fear_max || hunter->remaining_turns == 0)
		room_leave(hunter->location, &hunter->rec, false);

	// At the van? With no device, or heading back?

	hunter->remaining_turns--;
	return C_OK;
}

int van_report(Van *van, Hunter *hunter)
{
	if (van == NULL || hunter == NULL)
		return C_ERR_BAD_ARG;

	van->case_board |= hunter->evidence;
	hunter->evidence = EV_NONE;

	return C_OK;
}

int van_return(Van *van, Hunter *hunter)
{
	if (van == NULL || hunter == NULL)
		return C_ERR_BAD_ARG;

	if (hunter->device < 0 || hunter->device > NUM_DEVICES - 1)
		return C_ERR_OUT_OF_RANGE;

	van->devices[hunter->device]++;
	hunter->device = DEV_NONE;

	return C_OK;
}

int van_take(Van *van, Hunter *hunter)
{
	if (van == NULL || hunter == NULL)
		return C_ERR_BAD_ARG;

	for (int i = 0; i < NUM_DEVICES; i++) {
		if (van->devices[i] > 0) {
			hunter->device = i;
			van->devices[i]--;

			return C_OK;
		}
	}

	return C_ERR_NOT_FOUND;
}