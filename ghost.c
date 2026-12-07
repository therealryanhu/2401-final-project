#include "common.h"
#include "defs.h"
#include "tools.h"
#include <stdint.h>
#include <stdio.h>

/*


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

int ghost_turn() {
    if () {
        return C_ERR_BAD_ARG;
    }

    return C_OK;
}//end of ghost_turn method

int ghost_haunt() {
    if () {
        return C_ERR_BAD_ARG;
    }

    return C_OK;

}//end of ghost_haunt method

int ghost_move() {
    if () {
        return C_ERR_BAD_ARG;
    }

    return C_OK;

}//end of ghost_move method