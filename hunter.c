#include "common.h"
#include "defs.h"
#include "tools.h"
#include <stdint.h>
#include <string.h>
#include <time.h>

/*
Event           Record it                                 arg
REC_INIT        When the entity is placed at the start    The ghost’s type, or 0
REC_LEAVE       As it’s removed from a room               0
REC_ENTER       As it’s added to a room                   1 if a hunter is following its trail back, else 0
REC_READ        As it uses its device in the room         The device
REC_FOUND       When that reading finds evidence          The evidence bit
REC_REPORT      As evidence is added to the case board    The evidence bits
REC_CHECKOUT    Right after it takes a device             The device
REC_RETURN      Right before it gives a device back       The device
REC_EXIT        As it’s removed from its room for the     The hunter’s exit reason
                last time, instead of REC_LEAVE         
*/

int hunter_turn(Building *building, Hunter *hunter, int fear_max)
{
	if (building == NULL || hunter == NULL)
		return C_ERR_BAD_ARG;

	int err;

	// Fear: rises if the ghost is here
	// if (hunter->room == building->ghost.room)
	// 	hunter->fear++;

	// Leave? Dawn, or too afraid?
	if (hunter->fear >= fear_max || hunter->remaining_turns == 0)
		return C_ERR_NOT_IMPLEMENTED; // room_leave();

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