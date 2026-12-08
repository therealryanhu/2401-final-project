#include "common.h"
#include "defs.h"
#include "tools.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/*
This file contains 5 functions that both the ghosts and hunters can use basically as helper methods.
They use these methods to enter and leave rooms, for ghosts to haunt, hunters to search a room, and to leave 
the simulation. 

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

/*
This function allows anyone to enter a room.
First, check if the pointers are null, if so, return C_ERR_BAD_ARG. 
Then, check if it's a ghost, or if it's a hunter. Since there can only be one ghost,
if it is a ghost, then set the room to have a ghost being true. If it's a hunter, then multiple
hunters can technically be in the same room at once so increment the hunter counter in room.
Finally record the event and return C_OK.
*/
int room_enter(Room *room, struct Recorder *rec, bool is_ghost,
	       bool is_returning)
{
	if (room == NULL || rec == NULL) {
		return C_ERR_BAD_ARG;
	}

	if (is_ghost) {
		room->has_ghost = true;
	} else {
		room->hunter_count++;
	}

	record_event(rec, REC_ENTER, room->index, is_returning ? true : false);

	return C_OK;
} //end of room_enter method

/*
This function allows ghosts and hunters to leave a room.
First, check if the pointers are null, if so, return the bad argument flag.
Then, check if it's a ghost or a hunter, and then change the counters/flags accordingly.
Finally, record the event with REC_LEAVE and return C_OK.
*/
int room_leave(Room *room, struct Recorder *rec, bool is_ghost)
{
	if (room == NULL || rec == NULL) {
		return C_ERR_BAD_ARG;
	}

	if (is_ghost) {
		room->has_ghost = false;
	} else if (room->hunter_count > 0) {
		room->hunter_count--;
	}

	record_event(rec, REC_LEAVE, room->index, 0);

	return C_OK;
} //end of room_leave method

/*
This function provides the functionality for ghosts to haunt a room. 
First, check if the parameters are null, if so, return the bad argument flag. 
Then, use the |= operator to to get the evidence bit and put it into the room.
Finally record the event and return C_OK.
*/
int room_haunt(Room *room, struct Recorder *rec, EvidenceByte evidence_bit)
{
	if (room == NULL || rec == NULL) {
		return C_ERR_BAD_ARG;
	}

	room->evidence |= evidence_bit;

	record_event(rec, REC_HAUNT, room->index, evidence_bit);

	return C_OK;
} //end of room_haunt method

/*
This functions allows the hunters to search for evidence in the room.
First, check if all the parameter pointers are null, if so, return C_ERR_BAD_ARG. 
Then, set the found_bit pointer to 0 to initialize it. Next, store the evidence gathered from a
device into bit. If the device doesn't map to a valid evidence bit, return C_ERR_BAD_ARG. Then, after,
record the event. Then check if the room has the same evidence as the bit, 
if so, then record that finding as well. Finally, return C_OK.
*/
int room_search(Room *room, struct Recorder *rec, enum Device device,
		EvidenceByte *found_bit)
{
	if (room == NULL || rec == NULL || found_bit == NULL) {
		return C_ERR_BAD_ARG;
	}

	if (device < DEV_EMF || device >= NUM_DEVICES)
		return C_ERR_BAD_ARG;

	*found_bit = EV_NONE;

	EvidenceByte bit = evidence_from_index(device);
	if (bit == EV_NONE) {
		return C_ERR_BAD_ARG;
	}

	record_event(rec, REC_READ, room->index, device);

	if ((room->evidence & bit) != 0) {
		*found_bit = bit;
		record_event(rec, REC_FOUND, room->index, bit);
	}

	return C_OK;
} //end of room_search method

/*
This function allows both ghosts and hunters to exit the simulation. 
First check if the pointers are null, if so, then return C_ERR_BAD_ARG. 
Then check if it's a ghost or hunter that is calling, and change their state based
on that answer. (decrement hunter_count or turn has_ghost to false). 
Finally, record the event specificall with REC_EXIT and return C_OK.
*/
int room_exit(Room *room, struct Recorder *rec, bool is_ghost,
	      enum ExitReason reason_for_leaving)
{
	if (room == NULL || rec == NULL) {
		return C_ERR_BAD_ARG;
	}

	if (is_ghost) {
		room->has_ghost = false;
	} else if (room->hunter_count > 0) {
		room->hunter_count--;
	}
	record_event(rec, REC_EXIT, room->index, reason_for_leaving);

	return C_OK;
} //end of room_exit method
