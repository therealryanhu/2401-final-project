#include "common.h"
#include "defs.h"
#include "tools.h"
#include <stdint.h>
#include <stdio.h>

/*
Event          Who          Record it                                 arg
REC_INIT       Both         When the entity is placed at the start    The ghost’s type, or 0
REC_LEAVE      Both         As it’s removed from a room               0
REC_ENTER      Both         As it’s added to a room                   1 if a hunter is following its trail back, else 0
REC_HAUNT      Ghost        As evidence is added to the room          The evidence bit
REC_READ       Hunter       As it uses its device in the room         The device
REC_FOUND      Hunter       When that reading finds evidence          The evidence bit
REC_REPORT     Hunter       As evidence is added to the case board    The evidence bits
REC_CHECKOUT   Hunter       Right after it takes a device             The device
REC_RETURN     Hunter       Right before it gives a device back       The device
REC_EXIT       Both         As it’s removed from its room for the     The hunter’s exit reason
                            last time, instead of REC_LEAVE         
*/

int room_enter(Room *room, struct Recorder *rec, int is_ghost, int is_returning) {
    
    if (room == NULL || rec == NULL) {
        return C_ERR_BAD_ARG;
    }
    
    if (is_ghost) {
        room -> has_ghost = 1;
    }
    else {
        room -> hunter_count++;
    }

    record_event(rec, REC_ENTER, room -> index, is_returning ? 1 : 0);
    
    return C_OK;
}//end of room_enter method


int room_leave(Room *room, struct Recorder *rec, int is_ghost) {
    
    if (room == NULL || rec == NULL) {
        return C_ERR_BAD_ARG;
    }

    if (is_ghost) {
        room -> has_ghost = 0;
    }
    else if (room -> hunter_count > 0) {
        room -> hunter_count--;
    }
    
    record_event(rec, REC_LEAVE, room -> index, 0);
    
    return C_OK;
}//end of room_leave method

int room_haunt(Room *room, struct Recorder *rec, uint32_t evidence_bit) {
    
    if (room == NULL || rec == NULL) {
        return C_ERR_BAD_ARG;
    }

    room -> evidence |= evidence_bit;
    
    record_event(rec, REC_HAUNT, room -> index, evidence_bit);

    return C_OK;
}//end of room_haunt method

int room_search(Room *room, struct Recorder *rec, enum Device device, uint32_t *found_bit) {
    
    if (room == NULL || rec == NULL || found_bit == NULL) {
        return C_ERR_BAD_ARG;
    }

    *found_bit = 0;

    uint32_t bit = (uint32_t)evidence_from_index((int)device);
    if (bit == EV_NONE) {
        return C_ERR_BAD_ARG;
    }

    record_event(rec, REC_READ, room -> index, device);

    if (room -> evidence & bit) {
        *found_bit = bit;
        record_event(rec, REC_FOUND, room -> index, bit);
    }
    
    return C_OK;
}//end of room_search method

int room_exit(Room *room, struct Recorder *rec, int is_ghost, int reason_for_leaving) {
    
    if (room == NULL || rec == NULL) {
        return C_ERR_BAD_ARG;
    }
    
    if (is_ghost) {
        room -> has_ghost = 0;
    }
    else if (room -> hunter_count > 0) {
        room -> hunter_count--;
    }
    record_event(rec, REC_EXIT, room -> index, reason_for_leaving);

    return C_OK;
}//end of room_exit method

