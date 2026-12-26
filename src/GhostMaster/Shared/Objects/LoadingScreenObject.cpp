// LoadingScreenObject.cpp -- the screen shown while a level loads

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "objectmgr.h"
#include "Object.h"
#include "LoadingScreenObject.h"
#include "../UI/Items/Item.h"
#include "game.h"
#include "ItemText.h"
#include "List.h"
#include "MiniFindpath.h"

LoadingScreenObject *LoadingScreenObject::m_g_loading_screen_p = NULL;
Runtimeinfo LoadingScreenObject::m_classLoadingScreenObject = { "LoadingScreenObject", &LayoutObject::m_classLayoutObject };

/*
================
LoadingScreenObject::get_runtime_info
================
*/
Runtimeinfo *LoadingScreenObject::get_runtime_info() const
{
    return &m_classLoadingScreenObject;
}

/*
================
LoadingScreenObject::LoadingScreenObject

There is only one: another that is still there is removed
================
*/
LoadingScreenObject::LoadingScreenObject() : LayoutObject(NULL)
{
    if (m_g_loading_screen_p) {
        printf("ERROR: Loading Screen Object Previously Not Freed!\n");
        object_mgr.remove_object(m_g_loading_screen_p, __FILE__, 68, 0);
        m_g_loading_screen_p = NULL;
    }

    m_g_loading_screen_p = this;
    set_obj_flag(OBJ_FLAG_NOT_PAUSABLE);
}

/*
================
LoadingScreenObject::~LoadingScreenObject
================
*/
LoadingScreenObject::~LoadingScreenObject()
{
    remove_loading_screen();
    m_g_loading_screen_p = NULL;
}

/*
================
LoadingScreenObject::init

Chooses the picture for the level, and writes the level's name at the bottom
================
*/
lbool LoadingScreenObject::init()
{
    static char loading_text[128];
    char *text_p;
    Label *label_p;

    switch (game.get_level_number()) {
    case LEVEL_HAUNTING101:
        set_loading_screen("StandAloneTex\\101Loading");
        break;

    case LEVEL_SUMMONERS_FOLLY:
        set_loading_screen("StandAloneTex\\SummonersLoading");
        break;

    case LEVEL_FRAT_BOYZ:
        set_loading_screen("StandAloneTex\\Frat_Loading");
        break;

    case LEVEL_FREE_WILLY_AND_BILLY:
        set_loading_screen("StandAloneTex\\FreeWilly&Billy");
        break;

    case LEVEL_GHOST_BREAKERS:
        set_loading_screen("StandAloneTex\\Police2_Loading");
        break;

    case LEVEL_CALAMITYVILLE_HORROR:
        set_loading_screen("StandAloneTex\\Calamity_Loading");
        break;

    case LEVEL_A_BARRACKS_TOO_FAR:
        set_loading_screen("StandAloneTex\\Military_Base_Loading");
        break;

    case LEVEL_DEADFELLAS:
    case LEVEL_ON_THE_BRIDGE:
        set_loading_screen("StandAloneTex\\Yatch_Loading");
        break;

    default:
        set_loading_screen("StandAloneTex\\Main_Loader");
        break;
    }

    set_background_image(m_loading_screen_name_p, 2, 4);

    text_p = game_text.get("TEXT_ID_LOADING");
    sprintf(loading_text, text_p, game_text.get(level_data[game.get_level_number()].name_p));

    label_p = new Label(RawText(loading_text), NULL);
    add(label_p);
    label_p->set_flag(ITEM_OWN_PLACE);
    label_p->set_scale(1.25f);
    label_p->set_align_centre();
    label_p->set_pos(0.0f, 420.0f, 0.0f);

    return true;
}

/*
================
LoadingScreenObject::shutdown
================
*/
void LoadingScreenObject::shutdown()
{
}

/*
================
LoadingScreenObject::execute
================
*/
void LoadingScreenObject::execute()
{
    LayoutObject::execute();
}

/*
================
LoadingScreenObject::render
================
*/
void LoadingScreenObject::render()
{
    LayoutObject::render();
}

/*
================
LoadingScreenObject::set_loading_screen

The picture that init shows
================
*/
void LoadingScreenObject::set_loading_screen(char *name_p)
{
    m_loading_screen_name_p = name_p;
}
