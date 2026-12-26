// Scenes.cpp -- example for match: initial values that only one of the two has. Nothing else is wrong with these variables
#include "library.h"
#include "functions.h"
#include "globals.h"

float ghost_place_distance = 0.0f;                        //! VALUE ghost_place_distance: has no initial value in the original, not even 0
Sector *room_to_sector[64][64];
Scene *current_scene_p;                                   //! VALUE current_scene_p: has an initial value in the original: 0 or NULL

Sector *get_sector_from_floor_and_room(int floor, int room)
{
    return room_to_sector[floor][room];
}
