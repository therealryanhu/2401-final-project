/* .bldg and .crew file loading, Building and Hunter initialisation */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tools.h"
#include "defs.h"
#include "common.h"

int building_load(Building *building, const char *path)
{
	FILE *fp;
	struct Header header;
	int err = C_OK;

	if (building == NULL || path == NULL)
		return C_ERR_BAD_ARG;

	// open file
	fp = fopen(path, "rb");
	if (fp == NULL)
		return C_ERR_IO;

	// header
	err = load_header(fp, building, &header);
	if (err != C_OK)
		goto FAIL;

	// load rooms
	err = load_rooms(fp, building);
	if (err != C_OK)
		goto FAIL;

	building->entry = &building->rooms[header.entry_room];
	building->entry->van = &building->van;

	// connect rooms
	err = connect_rooms(building);
	if (err != C_OK)
		goto FAIL;

	fclose(fp);
	return C_OK;

FAIL:
	fclose(fp);
	building_cleanup(building);
	return err;
}

int connect_rooms(Building *building)
{
	if (building == NULL)
		return C_ERR_BAD_ARG;

	for (int i = 0; i < building->room_count; i++) {
		int k = 0;

		for (int j = 0; j < building->room_count; j++) {
			if (building->rooms[i].connections & (1u << j)) {
				building->rooms[i].connections_arr[k++] =
					&building->rooms[j];
				building->rooms[i].connections_count++;
			} else {
				building->rooms[i].connections_arr[j] = NULL;
			}
		}
	}

	return C_OK;
}

int load_rooms(FILE *fp, Building *building)
{
	if (fp == NULL || building == NULL)
		return C_ERR_BAD_ARG;

	for (int i = 0; i < building->room_count; i++) {
		if (fread(&building->rooms[i], ROOM_RECORD_SIZE, 1, fp) != 1)
			return C_ERR_BAD_INPUT;

		building->rooms[i].van = NULL;
		building->rooms[i].index = i;
		building->rooms[i].connections_count = 0;
		building->rooms[i].has_ghost = false;
		building->rooms[i].hunter_count = 0;
		building->rooms[i].evidence = EV_NONE;
	}

	return C_OK;
}

int load_header(FILE *fp, Building *building, struct Header *header)
{
	if (fp == NULL || building == NULL || header == NULL)
		return C_ERR_BAD_ARG;

	if (fread(header, sizeof(*header), 1, fp) != 1)
		return C_ERR_BAD_INPUT;

	if (memcmp(header->magic, MAGIC, sizeof(header->magic)) != 0)
		return C_ERR_BAD_INPUT;

	if (header->room_count <= 0 || header->room_count > BLDG_MAX_ROOMS)
		return C_ERR_BAD_INPUT;

	if (header->entry_room >= header->room_count)
		return C_ERR_BAD_INPUT;

	for (int i = 0; i < 3; i++)
		if (header->reserved[i] != 0)
			return C_ERR_BAD_INPUT;

	building->van.devices[DEV_EMF] = header->emf_devices;
	building->van.devices[DEV_PRINT] = header->fingerprint_devices;
	building->van.devices[DEV_RADIO] = header->radio_devices;
	building->van.devices[DEV_TEMP] = header->temperature_devices;
	building->van.devices[DEV_WRITING] = header->writing_devices;

	building->van.case_board = EV_NONE;

	building->room_count = header->room_count;

	return C_OK;
}

void building_print(const Building *building)
{
	if (building == NULL)
		return;

	printf("Building: %d rooms, entry: %s\n", building->room_count,
	       building->entry->name);

	for (int i = 0; i < building->room_count; i++) {
		printf("[%d] %s -> ", building->rooms[i].index,
		       building->rooms[i].name);

		// print connections
		for (int j = 0; j < building->rooms[i].connections_count; j++) {
			printf("%s",
			       building->rooms[i].connections_arr[j]->name);

			if (j + 1 < building->rooms[i].connections_count)
				printf(", ");
		}

		printf("\n");
	}
}

void building_cleanup(Building *building)
{
	if (building == NULL)
		return;

	for (int i = 0; i < building->hunters_count; i++) {
		Hunter *hunter = building->hunters[i];

		if (hunter == NULL)
			continue;

		trail_cleanup(hunter->trail);
		recorder_close(&hunter->rec);

		free(hunter);
	}

	free(building->hunters);

	building->hunters = NULL;
	building->hunters_count = 0;
}

int hunters_load(Building *building, const char *path)
{
	FILE *fp;
	int err = C_OK;

	if (building == NULL || path == NULL)
		return C_ERR_BAD_ARG;

	// open file
	fp = fopen(path, "rb");
	if (fp == NULL)
		return C_ERR_IO;

	// init hunters (excluding fear max)
	building->hunters_count = 0;
	building->hunters_capacity = HUNTER_INITIAL_CAPACITY;
	building->hunters =
		// allocates pointers only !!!
		malloc(building->hunters_capacity * sizeof(*building->hunters));

	if (building->hunters == NULL) {
		fclose(fp);
		return C_ERR_ALLOC;
	}

	// read file
	int i = 0;
	while (1) {
		// resize array if necessary
		if (i == building->hunters_capacity) {
			err = resize_hunters(building);
			if (err != C_OK) {
				break;
			}
		}

		// allocate new hunter
		Hunter *new_hunter = malloc(sizeof(Hunter));
		if (new_hunter == NULL) {
			err = C_ERR_ALLOC;
			break;
		}

		// read hunter name
		int read = fread(new_hunter, 1, HUNTER_RECORD_SIZE, fp);

		if (read == 0) {
			free(new_hunter);

			if (feof(fp))
				break;

			err = C_ERR_IO;
			break;
		}

		if (read < HUNTER_RECORD_SIZE) {
			free(new_hunter);
			err = C_ERR_BAD_INPUT;
			break;
		}

		// initialize hunter
		new_hunter->id = i;
		new_hunter->fear = 0;
		new_hunter->device = DEV_NONE;
		new_hunter->remaining_turns = TURN_COUNT_MAX;
		new_hunter->location = building->entry;
		new_hunter->heading_back = false;
		new_hunter->evidence = EV_NONE;
		new_hunter->exit_reason = EXIT_NONE;

		err = trail_init(&new_hunter->trail, building);
		if (err != C_OK) {
			free(new_hunter);
			break;
		}

		err = recorder_open(&new_hunter->rec, ENTITY_HUNTER,
				    new_hunter->id);
		if (err != C_OK) {
			trail_cleanup(new_hunter->trail);
			free(new_hunter);
			break;
		}

		record_event(&new_hunter->rec, REC_INIT,
			     new_hunter->location->index, 0);

		building->hunters[i] = new_hunter;

		i++;
		building->hunters_count += 1;
	}

	fclose(fp);

	if (err != C_OK) {
		building_cleanup(building);
		return err;
	}

	return C_OK;
}

int resize_hunters(Building *building)
{
	if (building == NULL)
		return C_ERR_BAD_ARG;

	int new_capacity = building->hunters_capacity * 2;

	Hunter **new_hunters = malloc(new_capacity * sizeof(*new_hunters));
	if (new_hunters == NULL)
		return C_ERR_ALLOC;

	memcpy(new_hunters, building->hunters,
	       building->hunters_count * sizeof(*new_hunters));

	free(building->hunters);

	building->hunters = new_hunters;
	building->hunters_capacity = new_capacity;

	return C_OK;
}
