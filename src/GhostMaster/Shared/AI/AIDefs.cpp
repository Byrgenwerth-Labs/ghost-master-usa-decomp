// AIDefs.cpp -- which thinking a person or ghost of a level gets

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "MiniFindpath.h"
#include "entity.h"
#include "SceneGraph.h"
#include "logging.h"

static ai_def_t ai_definition_table[] = {
    { "Human", AI_DEF_HUMAN },
    { "ClatterClaws", AI_DEF_CLATTERCLAWS },
    { "Boo", AI_DEF_BOO },
    { "CogJammer", AI_DEF_COGJAMMER },
    { "Banzai", AI_DEF_BANZAI },
    { "Moonscream", AI_DEF_MOONSCREAM },
    { "Stormtalon", AI_DEF_STORMTALON },
    { "Wendel", AI_DEF_WENDEL },
    { "Brigit", AI_DEF_BRIGIT },
    { "Raindancer", AI_DEF_RAINDANCER },
    { "Darkling", AI_DEF_DARKLING },
    { "Aether", AI_DEF_AETHER },
    { "Whisperwind", AI_DEF_WHISPERWIND },
    { "Quiver", AI_DEF_QUIVER },
    { "Painter", AI_DEF_PAINTER },
    { "BlueMurder", AI_DEF_BLUEMURDER },
    { "TerrorEyes", AI_DEF_TERROREYES },
    { "Electrospasm", AI_DEF_ELECTROSPASM },
    { "Lucky", AI_DEF_LUCKY },
    { "Harriet", AI_DEF_HARRIET },
    { "Wisakejack", AI_DEF_WISAKEJACK },
    { "Ghost", AI_DEF_GHOST },
    { "Weatherwitch", AI_DEF_WEATHERWITCH },
    { "Scarecrow", AI_DEF_SCARECROW },
    { "Whirlweird", AI_DEF_WHIRLWEIRD },
    { "Knuckles", AI_DEF_KNUCKLES },
    { "Shivers", AI_DEF_SHIVERS },
    { "Sparkle", AI_DEF_SPARKLE },
    { "BlackCrow", AI_DEF_BLACKCROW },
    { "WindWalker", AI_DEF_NIGHTSTALKER },
    { "BlairWisp", AI_DEF_BLAIRWISP },
    { "Static", AI_DEF_STATIC },
    { "DayDreamer", AI_DEF_DAYDREAMER },
    { "Flash", AI_DEF_FLASH },
    { "StayKold", AI_DEF_STAYKOLD },
    { "Darkling_Big", AI_DEF_DARKLING_BIG },
    { "Ghastly", AI_DEF_GHASTLY },
    { NULL, AI_DEF_NULL }
};

/*
================
create_new_ai

Makes the thinking with this name and gives it to the actor. Every ghost but StayKold and the big darkling thinks alike
================
*/
BaseAI *create_new_ai(const char *ai_name_p, Actor *actor_p)
{
    BaseAI *ai_p = NULL;
    ai_def_e ai_def = get_ai_def_from_name(ai_name_p);
    Sector *sector_p = actor_p->get_tracker().get_current_sector();

    switch (ai_def) {
    case AI_DEF_HUMAN:
        ai_p = new AIHuman(sector_p->m_floor, sector_p->m_room);
        break;
    case AI_DEF_CLATTERCLAWS:
    case AI_DEF_BOO:
    case AI_DEF_COGJAMMER:
    case AI_DEF_BANZAI:
    case AI_DEF_MOONSCREAM:
    case AI_DEF_STORMTALON:
    case AI_DEF_WENDEL:
    case AI_DEF_BRIGIT:
    case AI_DEF_RAINDANCER:
    case AI_DEF_DARKLING:
    case AI_DEF_AETHER:
    case AI_DEF_WHISPERWIND:
    case AI_DEF_QUIVER:
    case AI_DEF_PAINTER:
    case AI_DEF_BLUEMURDER:
    case AI_DEF_TERROREYES:
    case AI_DEF_ELECTROSPASM:
    case AI_DEF_LUCKY:
    case AI_DEF_HARRIET:
    case AI_DEF_WISAKEJACK:
    case AI_DEF_WEATHERWITCH:
    case AI_DEF_SCARECROW:
    case AI_DEF_WHIRLWEIRD:
    case AI_DEF_KNUCKLES:
    case AI_DEF_SHIVERS:
    case AI_DEF_SPARKLE:
    case AI_DEF_BLACKCROW:
    case AI_DEF_NIGHTSTALKER:
    case AI_DEF_BLAIRWISP:
    case AI_DEF_STATIC:
    case AI_DEF_DAYDREAMER:
    case AI_DEF_FLASH:
    case AI_DEF_GHASTLY:
        ai_p = new AIGhost;
        break;
    case AI_DEF_STAYKOLD:
        ai_p = new AIStayKold;
        break;
    case AI_DEF_DARKLING_BIG:
        ai_p = new AIDarkling;
        break;
    case AI_DEF_NULL:
    default:
        SHUT_DOWN_WITH(393, "Cannot find AI definition for %s!", ai_name_p);
        break;
    }
    if (!ai_p) {
        SHUT_DOWN_WITH(399, "Unable to get memory for AI '%s'!", ai_name_p);
    }
    ai_p->set_name(ai_name_p);
    ai_p->set_parent_actor(actor_p);
    return ai_p;
}

/*
================
get_ai_def_from_name

AI_DEF_NULL for a name that isn't in the table. Capital and small letters are the same
================
*/
ai_def_e get_ai_def_from_name(const char *ai_name_p)
{
    ai_def_s *ai_def_p = ai_definition_table;

    while (ai_def_p->ai_name_p) {
        if (strcasecmp(ai_def_p->ai_name_p, ai_name_p) == 0) {
            return ai_def_p->ai_def_type;
        }
        ai_def_p++;
    }
    return AI_DEF_NULL;
}
