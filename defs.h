#ifndef DEFS_H
#define DEFS_H

#include "common.h"
#include "tools.h"
#include <stdbool.h>

/* --- DEFS --- */

#define MAGIC "BLDG"
#define ROOM_RECORD_SIZE 28
#define ROOM_NAME_MAX 24
#define HUNTER_RECORD_SIZE 24
#define HUNTER_INITIAL_CAPACITY 5
#define TURN_COUNT_MAX 200

/* --- STRUCTS AND ENUMS --- */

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

enum Device {
	DEV_NONE = -1,
	DEV_EMF = 0,
	DEV_RADIO = 1,
	DEV_TEMP = 2,
	DEV_PRINT = 3,
	DEV_WRITING = 4,
	NUM_DEVICES = 5
};

typedef struct Van {
	int devices[NUM_DEVICES];
	EvidenceByte case_board;
} Van;

typedef struct Room {
	char name[ROOM_NAME_MAX];
	uint32_t connections;
	int connections_count;
	int index;
	bool has_ghost;
	int hunter_count;
	EvidenceByte evidence;
	Van *van;
	struct Room *connections_arr[BLDG_MAX_ROOMS];
} Room;

typedef struct TrailNode {
	Room *room;
	struct TrailNode *next;
} TrailNode;

typedef struct Trail {
	TrailNode *head;
	int count;
} Trail;

typedef struct Hunter {
	char name[HUNTER_RECORD_SIZE];
	int id;
	int fear;
	int device;
	Room *location;
	Trail *trail;
	struct Recorder rec;
	bool heading_back;
	int remaining_turns;
	EvidenceByte evidence;
	enum ExitReason exit_reason;
} Hunter;

typedef struct Building {
	Room rooms[BLDG_MAX_ROOMS];
	Room *entry;
	int room_count;
	Hunter **hunters;
	int hunters_count;
	int hunters_capacity;
	Van van;
} Building;

typedef struct Ghost {
	enum GhostType type;
	Room *location;
	int turns_left;
	struct Recorder rec;
} Ghost;

/* --- FUNCTIONS --- */

// building.c
int building_load(Building *building, const char *path);
void building_print(const Building *building);
void building_cleanup(Building *building);
int load_header(FILE *fp, Building *building, struct Header *header);
int load_rooms(FILE *fp, Building *building);
int connect_rooms(Building *building);
int hunters_load(Building *building, const char *path);
int resize_hunters(Building *building);
int new_hunter(Hunter **new_hunter, FILE *fp, int id);

// hunter.c
int hunter_turn(Building *building, Hunter *hunter, Ghost ghost, int fear_max);
int van_report(Van *van, Hunter *hunter);
int van_return(Van *van, Hunter *hunter);
int van_take(Van *van, Hunter *hunter);

// trail.c
int trail_add(Trail *t, Room *r);
Room *trail_pop(Trail *t);
int trail_clear(Trail *t);
int trail_init(Trail **t, Building *building);
void trail_cleanup(Trail *t);

//room.c
int room_enter(Room *room, struct Recorder *rec, bool is_ghost,
	       bool is_returning);
int room_leave(Room *room, struct Recorder *rec, bool is_ghost);
int room_exit(Room *room, struct Recorder *rec, bool is_ghost,
	      enum ExitReason reason_for_leaving);
int room_haunt(Room *room, struct Recorder *rec, EvidenceByte evidence_bit);
int room_search(Room *room, struct Recorder *rec, enum Device device,
		EvidenceByte *found_bit);

//ghost.c
int ghost_place(Ghost *ghost, Building *building);
int ghost_haunt(Ghost *ghost);
int ghost_move(Ghost *ghost);
int ghost_turn(Ghost *ghost);

#endif
