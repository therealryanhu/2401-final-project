/*
Delete this tester at the end
To compile: gcc -std=c17 -Wall -Wextra -pthread -g -c ro
om.c
To test: gcc -std=c17 -Wall -Wextra -pthread -g -o test_room test_room.c room.c tools.c
./test_room
To remove non-needed files after: rm -f test_room rec-g0.bin rec-h0.bin
*/

#include <assert.h>
#include <stdio.h>
#include "defs.h"

int main(void)
{
	Room room = {0};   //every field starts at 0 to act like a newly loaded room
	room.index = 3;

	struct Recorder g, h;
	int err;

	err = recorder_open(&g, ENTITY_GHOST, 0);
	assert(err == C_OK);
	err = recorder_open(&h, ENTITY_HUNTER, 0);
	assert(err == C_OK);

	//entering
	assert(room_enter(&room, &h, 0, 0) == C_OK);
	assert(room.hunter_count == 1);
	assert(room_enter(&room, &g, 1, 0) == C_OK);
	assert(room.has_ghost == 1);

	//haunting sets bits without erasing earlier ones
	assert(room_haunt(&room, &g, EV_EMF) == C_OK);
	assert(room.evidence == EV_EMF);
	assert(room_haunt(&room, &g, EV_RADIO) == C_OK);
	assert(room.evidence == (EV_EMF | EV_RADIO));

	//searching
	uint32_t found;
	assert(room_search(&room, &h, DEV_EMF, &found) == C_OK);
	assert(found == EV_EMF);                  //This means if evidence is present
	assert(room_search(&room, &h, DEV_TEMP, &found) == C_OK);
	assert(found == 0);                       //This means if evidence is absent
	assert(room_search(&room, &h, DEV_NONE, &found) == C_ERR_BAD_ARG);

	//leaving and exiting
	assert(room_leave(&room, &h, 0) == C_OK);
	assert(room.hunter_count == 0);
	assert(room_exit(&room, &g, 1, 0) == C_OK);
	assert(room.has_ghost == 0);

	//bad arguments are rejected
	assert(room_enter(NULL, &h, 0, 0) == C_ERR_BAD_ARG);
	assert(room_haunt(&room, NULL, EV_EMF) == C_ERR_BAD_ARG);

	recorder_close(&g);
	recorder_close(&h);
	puts("room.c: all checks passed");
	return 0;
}