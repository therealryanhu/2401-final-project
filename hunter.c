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

	int err = C_OK;
	Van *van = &building->van;

	// Fear: rises if the ghost is here
	if (hunter->location == ghost.location)
		hunter->fear++;

	// Leave? Dawn, or too afraid?
	if (hunter->fear >= fear_max)
		hunter->exit_reason = EXIT_AFRAID;
	if (hunter->remaining_turns <= 0)
		hunter->exit_reason = EXIT_DAWN;

	if (hunter->exit_reason != EXIT_NONE) {
		err = room_exit(hunter->location, &hunter->rec, false,
				hunter->exit_reason);
		if (err != C_OK) {
			return err;
		}
		hunter->remaining_turns = 0;
		return C_OK;
	}

	// At the van? With no device, or heading back?
	if (hunter->location == building->entry) {
		// reset trail
		trail_clear(hunter->trail);
		if (err != C_OK)
			return err;

		// report
		if (hunter->evidence != EV_NONE) {
			err = van_report(van, hunter);
			if (err != C_OK) {
				return err;
			}
		}

		// identify ghosts
		enum GhostType *identified_ghost = NULL;
		if (evidence_identifies_ghost(van->case_board,
					      identified_ghost)) {
			// solved
			hunter->exit_reason = EXIT_EVIDENCE;
			err = room_exit(hunter->location, &hunter->rec, false,
					hunter->exit_reason);

			if (err != C_OK) {
				return err;
			}
			hunter->remaining_turns = 0;
			return C_OK;
		}

		// return device
		if (hunter->device != DEV_NONE) {
			err = van_return(van, hunter);
			if (err != C_OK) {
				return err;
			}
		}

		// (try to) take device
		err = van_take(van, hunter);
		if (err != C_OK) {
			if (err == C_ERR_NOT_FOUND) {
				goto END_SUCCESS;
			}
			return err;
		}

		hunter->heading_back = false;
	}
	// check device before searching
	if (hunter->device == DEV_NONE)
		goto END_SUCCESS;

	if (hunter->device < DEV_EMF || hunter->device >= NUM_DEVICES)
		return C_ERR_BAD_INPUT;

	// seach
	EvidenceByte found_bit = EV_NONE;
	fprintf(stderr, "[READ] Hunter %d: device %d, room %d\n", hunter->id,
		hunter->device, hunter->location->index);
	err = room_search(hunter->location, &hunter->rec, hunter->device,
			  &found_bit);

	if (err != C_OK)
		return err;

	if (found_bit != EV_NONE) {
		hunter->evidence |= found_bit;
		hunter->heading_back = true;
	}

	// get next room
	Room *next_room;
	if (hunter->heading_back) {
		next_room = trail_pop(hunter->trail);

		// no more rooms to retrace
		if (next_room == NULL) {
			goto END_SUCCESS;
		}
	} else {
		int room_id =
			tools_rand_int(0, hunter->location->connections_count);
		next_room = hunter->location->connections_arr[room_id];
	}

	// move to next room
	if (next_room != NULL) {
		if (!hunter->heading_back &&
		    hunter->location != building->entry) {
			err = trail_add(hunter->trail, hunter->location);
			if (err != C_OK)
				return err;
		}

		if (next_room == hunter->location) {
			fprintf(stderr,
				"Hunter attempting to move into its current room!\n");
			fprintf(stderr, "Heading back: %d\n",
				hunter->heading_back);
			fprintf(stderr, "Trail count: %d\n",
				hunter->trail->count);
		}

		err = room_leave(hunter->location, &hunter->rec, false);
		if (err != C_OK)
			return err;

		hunter->location = next_room;

		err = room_enter(hunter->location, &hunter->rec, false,
				 hunter->heading_back);
		if (err != C_OK)
			return err;
	}

END_SUCCESS:
	hunter->remaining_turns--;
	record_end_turn(&hunter->rec);
	return err;
}

int van_report(Van *van, Hunter *hunter)
{
	if (van == NULL || hunter == NULL)
		return C_ERR_BAD_ARG;

	EvidenceByte old = van->case_board;
	van->case_board |= hunter->evidence;
	hunter->evidence = EV_NONE;

	if (van->case_board != old)
		record_event(&hunter->rec, REC_REPORT, hunter->location->index,
			     van->case_board);

	return C_OK;
}

int van_return(Van *van, Hunter *hunter)
{
	if (van == NULL || hunter == NULL)
		return C_ERR_BAD_ARG;

	if (hunter->device == DEV_NONE)
		return C_ERR_BAD_ARG;

	if (hunter->device < DEV_NONE || hunter->device >= NUM_DEVICES)
		return C_ERR_OUT_OF_RANGE;

	fprintf(stderr, "[RETURN] Hunter %d: device %d\n", hunter->id,
		hunter->device);
	record_event(&hunter->rec, REC_RETURN, hunter->location->index,
		     evidence_from_index(hunter->device));

	van->devices[hunter->device]++;
	hunter->device = DEV_NONE;

	return C_OK;
}

int van_take(Van *van, Hunter *hunter)
{
	if (van == NULL || hunter == NULL)
		return C_ERR_BAD_ARG;

	if (hunter->device != DEV_NONE)
		return C_ERR_BAD_ARG;

	for (int i = DEV_NONE + 1; i < NUM_DEVICES; i++) {
		if (van->devices[i] > 0) {
			hunter->device = i;
			van->devices[i]--;

			record_event(&hunter->rec, REC_CHECKOUT,
				     hunter->location->index,
				     evidence_from_index(hunter->device));
			return C_OK;
		}
	}

	return C_ERR_NOT_FOUND;
}