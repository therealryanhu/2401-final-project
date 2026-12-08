#include "common.h"
#include "defs.h"
#include <stdlib.h>

int trail_init(Trail **t, Building *building)
{
	if (t == NULL || building == NULL)
		return C_ERR_BAD_ARG;

	*t = malloc(sizeof(Trail));
	if (*t == NULL)
		return C_ERR_ALLOC;

	(*t)->head = NULL;
	(*t)->count = 0;

	int err = trail_add(*t, building->entry);
	if (err != C_OK) {
		free(*t);
		*t = NULL;
		return err;
	}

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

Room *trail_pop(Trail *t)
{
	if (t == NULL || t->head == NULL)
		return NULL;

	TrailNode *temp = t->head;
	Room *room = temp->room;

	t->head = temp->next;
	free(temp);
	t->count--;

	return room;
}

int trail_clear(Trail *t)
{
	if (t == NULL)
		return C_ERR_BAD_ARG;

	while (t->head != NULL) {
		TrailNode *temp = t->head;
		t->head = temp->next;
		free(temp);
	}

	t->count = 0;

	return C_OK;
}

void trail_cleanup(Trail *t)
{
	if (t == NULL)
		return;

	trail_clear(t);
	free(t);
}