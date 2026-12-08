#include "common.h"
#include "defs.h"
#include "tools.h"

/*
This file contains 4 functions that the ghosts use to be placed down in random rooms, random ghosts being selected to be placed,
the functionality for the ghosts to take their turn, move to different rooms, haunt a room and leave evidence.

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

/*
This function places down a random type of ghost in a random room in the building.
First, check if the parameter pointers are NULL, if so, return the bad argument flag. After that, we assign
the max turn count of ghosts to the ghost, basically assigning the number of turns left. We also assign a random ghost type
to the ghost using ghost_random(). Then we check if the building for the ghost to be placed in has only one room. If it is, 
theres basically been an error so we return C_ERR_NOT_FOUND. Then, assign the ghost's location to be a random room in the building.
Then, enter a while loop where if the ghost's location is equal to the entry of the building, keep rerolling until they are not equal.
Then, open the recorder of the ghost and if that goes wrong return the error flag. Then, switch the location's "has_ghost" field to 1.
This is because 1 means there is a ghost in the room and 0 means there are none. Finally, record the event with REC_INIT and return
C_OK. 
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

/*
This function simulates a turn of the ghost, with their three random options to either be idle, haunt or move.
First, check if the params are null and if the location of the ghost is null, if so, return the bad argument flag.
Then check if the ghost has turns left, if so, roll for a random action for the ghost. I made the chances weighed. (Idle = 10%,
to haunt = 35%, to move = 55% chance). Then based on the chances, call either nothing (staying idle), calling ghost_haunt(), 
or calling ghost_move(). If those had failed, return the bad argument error. After that part, decrement the ghost's amount of 
turns left as they just took up a turn and record the end of the turn. If there are no turns left, then just exit the 
room and check for any errors in the process and return accordingly. Finally, set the location of the ghost to NULL 
and return C_OK once out of the if/else statement.
*/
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

/*
This function provides the ghost's functionality to haunt/leave evidence in the room they're in.
First, check if the parameters or location is NULL, if so, return C_ERR_BAD_ARG. Then declare a bit that will
be used later. Then, enter a do while loop where we first get a random index number, and then assign the bit field
to the evidence bit number at that specific bit index. Keep doing this until the ghost's type & bit are not equal to 0, 
which means that it is a possible piece of evidence for that specific ghost. Then get the result of calling the room_haunt()
and return it.
*/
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

/*
This function lets the ghost move to a connected room when called.
First, we check if the parameter is null or if the location of the ghost is null. In either case,
we return C_ERR_BAD_ARG. Now we check if the location that the ghost is at has connecting rooms. If it doesn't,
something went wrong, so we just need to return C_ERR_NOT_FOUND. We also check if the ghost's current 
location has any hunters in it. If it does, the ghost can't move so we just return C_OK. (This will still 
decrement the ghost's amount of turns left). 
Next, we roll again for a random index to use for the next room the ghost will travel to.
We now store the ghosts current location in an old_room field. Then we check,
when calling to leave the old room with room_leave() if there are any errors in the process.
If so, return the bad argument flag. Then, we set the ghosts location to the new random one.
Finally, we get the result of the ghost entering the room with room_enter and return the result.
*/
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