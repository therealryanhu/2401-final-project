#include "common.h"
#include "defs.h"
#include "tools.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
	int err;

	// start recording
	struct Recorder *rec;
	recorder_open(rec, ENTITY_HUNTER, hunter->id);

	record_event(rec, REC_INIT, hunter->location->index, 0);

	return C_OK;
}

int trail_add(Trail *t, Room *r)
{
	if (t == NULL || r == NULL)
		return C_ERR_BAD_ARG;

	TrailNode *new = malloc(sizeof(TrailNode));
	if (new == NULL)
		return C_ERR_ALLOC;

	new->room = r;
	new->next = t->head;

	t->head = new;
	t->count++;

	return C_OK;
}

int trail_remove(Trail *t)
{
	if (t == NULL)
		return C_ERR_BAD_ARG;

	if (t->head == NULL)
		return C_ERR_EMPTY;

	TrailNode *temp = t->head;
	t->head = temp->next;

	free(temp);

	t->count--;

	return C_OK;
}