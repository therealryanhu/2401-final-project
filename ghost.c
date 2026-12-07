#include "common.h"
#include "defs.h"
#include "tools.h"

/*
Ghost           EMF Radio Temperature Fingerprints Writing
Poltergeist                    ✓           ✓         ✓
Nappa                 ✓        ✓           ✓
Wisp             ✓             ✓           ✓
Banshee               ✓                    ✓         ✓
Bullies          ✓                         ✓         ✓
Phantom          ✓    ✓                    ✓
Wraith                ✓        ✓                     ✓
Shade            ✓             ✓                     ✓
Perona           ✓    ✓        ✓
Spirit           ✓    ✓                              ✓
*/

int ghost_place(Ghost *ghost, Building *building) {
    if (ghost == NULL || building == NULL) {
        return C_ERR_BAD_ARG;
    }

    ghost -> turns_left = TURN_COUNT_MAX;
    ghost -> type = ghost_random();

    if (building -> room_count < 2) {
        return C_ERR_NOT_FOUND;
    }

    ghost -> location = &(building -> rooms[tools_rand_int(0, building -> room_count)]);

    while (ghost -> location == building -> entry) {
        ghost -> location = &(building -> rooms[tools_rand_int(0, building -> room_count)]);
    }

    if (recorder_open(&ghost -> rec, ENTITY_GHOST, 0) != C_OK) {
        return C_ERR_IO;
    }

    ghost -> location -> has_ghost = 1;

    record_event(&(ghost -> rec), REC_INIT, ghost -> location -> index, ghost -> type);

    return C_OK;
}//end of ghost_place method

int ghost_turn(Ghost *ghost) {
    if (ghost == NULL || ghost -> location == NULL) {
        return C_ERR_BAD_ARG;
    }

    if (ghost -> turns_left > 0) {
        int rand_action = tools_rand_int(0, 100);

        if (rand_action >= 90) {
            //idle turn (do nothing)
        }
        else if (rand_action >= 55) {
            if (ghost_haunt(ghost) != C_OK) {
                return C_ERR_BAD_ARG;
            }
        }
        else {
            if (ghost_move(ghost) != C_OK) {
                return C_ERR_BAD_ARG;
            }
        }

        ghost -> turns_left--;

        record_end_turn(&ghost -> rec);
    }
    else {
        int result = room_exit(ghost -> location, &ghost -> rec, 1, 0);
        if (result != C_OK) {
            return C_ERR_BAD_ARG;
        }

        ghost -> location = NULL;
    }

    return C_OK;
}//end of ghost_turn method

int ghost_haunt(Ghost *ghost) {
    if (ghost == NULL || ghost -> location == NULL) {
        return C_ERR_BAD_ARG;
    }
    
    uint32_t bit;

    do {
        int bit_index = tools_rand_int(0, EVIDENCE_TYPE_COUNT);
        bit = evidence_from_index(bit_index);
    } while ((ghost -> type & bit) == 0); 

    int result = room_haunt((ghost -> location), (&ghost -> rec), bit);
    
    return result;

}//end of ghost_haunt method

int ghost_move(Ghost *ghost) {
    if (ghost == NULL || ghost -> location == NULL) {
        return C_ERR_BAD_ARG;
    }

    if (ghost -> location -> connections_count == 0) {
        return C_ERR_NOT_FOUND;
    }

    if (ghost -> location -> hunter_count > 0) {
        return C_OK;
    }

    int rand_index = tools_rand_int(0 , ghost -> location -> connections_count);
    
    Room *old_room = ghost -> location;

    if (room_leave(old_room, &ghost -> rec, 1) != C_OK) {
        return C_ERR_BAD_ARG;
    }

    ghost -> location = ghost -> location -> connections_arr[rand_index];

    int result = room_enter(ghost -> location, &ghost -> rec, 1, 0);

    return result;
}//end of ghost_move method