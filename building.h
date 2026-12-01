#ifndef BLDG_H
#define BLDG_H

#include "tools.h"
#include <stdint.h>
#include <stdio.h>

#define MAGIC "BLDG"
#define ROOM_RECORD_SIZE 28
#define ROOM_NAME_MAX 24
#define HUNTER_RECORD_SIZE 24
#define HUNTER_INITIAL_CAPACITY 5

struct Header {
	char magic[4];
	uint8_t version;
	uint8_t entry_room;
	uint16_t room_count;
	uint8_t emf_devices;
	uint8_t radio_devices;
	uint8_t temperature_devices;
	uint8_t fingerprint_devices;
	uint8_t writing_devices;
	uint8_t reserved[3];
};

struct Room {
	char name[ROOM_NAME_MAX];
	uint32_t connections;
	int connections_count;
	int index;
	struct Van *van;
	struct Room *connections_arr[BLDG_MAX_ROOMS];
};

struct Van {
	int emf_devices;
	int radio_devices;
	int temperature_devices;
	int fingerprint_devices;
	int writing_devices;
	// case board goes here
};

struct Building {
	struct Room rooms[BLDG_MAX_ROOMS];
	struct Room *entry;
	int room_count;
	struct Van van;
	struct Hunter **hunters;
	int hunters_count;
	int hunters_capacity;
};

struct Hunter {
	char name[HUNTER_RECORD_SIZE];
};

int building_load(struct Building *building, const char *path);
void building_print(const struct Building *building);
void building_cleanup(struct Building *building);
int load_header(FILE *fp, struct Building *building, struct Header *header);
int load_rooms(FILE *fp, struct Building *building);
int connect_rooms(struct Building *building);
int hunters_load(struct Building *building, const char *path);
int resize_hunters(struct Building *building);
// struct Hunter *hunter_create();
// int hunters_append(struct Hunter **hunters, struct Hunter *hunter,
// 		   const char name[HUNTER_RECORD_SIZE]);

#endif