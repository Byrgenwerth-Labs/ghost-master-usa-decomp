// Numbers whose meaning the code shows. The debug info has no names for them, because macros leave none: all names in this file are ours. By hand
#ifndef NAMES_H
#define NAMES_H

// GeometryObject::m_flags: an object of the level
#define GEOM_HIDDEN 1                       // the level doesn't draw it. A GeomObj sets this, and draws the object itself
#define GEOM_LOCKED 0x80                    // a door
#define GEOM_STAYS_OPEN 0x100               // a door that must not close by itself
#define GEOM_DEPTH_FIRST 0x200              // meshes with BLEND_MODE_ALPHA are drawn with BLEND_MODE_DEPTH_FIRST, so nothing of the object shows through itself
#define GEOM_PROG_ADDED 0x400               // a door that the program made, see Scene::delete_all_prog_added_doors
#define GEOM_KINETIC 0x800                  // Kinesis can move it: its name ends in _KIN

// GeomObj::m_geom_flags
#define GEOMOBJ_KEEPS_HIDDEN 1              // the level doesn't draw the object again when the GeomObj goes
#define GEOMOBJ_ON_ITS_WAY 2                // follows a path

// BaseBody::m_flags
#define BODY_TRANSPARENT 1
#define BODY_LIT 0x10
#define BODY_NO_LEVEL_LIGHTS 0x20           // the lights of the level don't light it
#define BODY_NO_MOVING_LIGHTS 0x40          // neither do those that move about, but for its own

// DynamicLight::init
#define LIGHT_NOT_IN_LIST 0x80000000        // it lights only what it belongs to

// CutsceneCamera::m_cut_flags: how a scene ends, and what the screen does. 8 is set by set_from_dest
#define CSC_WITH_SPEECH 1                   // ends with the speech
#define CSC_TIMED 2                         // ends after m_cut_timer
#define CSC_SKIPPABLE 4                     // ends when the player presses the cross
#define CSC_MOVES 8                         // the camera moves towards a second place
#define CSC_FADE_IN 0x10
#define CSC_FADE_OUT 0x20
#define CSC_FADES (CSC_FADE_IN | CSC_FADE_OUT)
#define CSC_MORTAL_EXIT 0x40                // somebody leaves the level

// ghost_s::hand_flags: what the hand on the panel points at, in the tutorial. The highest bits have nothing to do with it: they tell the two ghosts
// of the last level that they were hit
#define HAND_POWER_1 1
#define HAND_POWER_2 2
#define HAND_POWER_3 4
#define HAND_POWER_4 8
#define HAND_MOVE 0x10
#define HAND_GO_TO 0x20
#define HAND_BENCH 0x40
#define HAND_PLACE 0x80
#define HAND_GHOST 0x100
#define DARKLING_HIT 0x10000000
#define STAYKOLD_HIT_1 0x20000000           // one for each of up to three beams
#define STAYKOLD_HIT_2 0x40000000
#define STAYKOLD_HIT_3 0x80000000

// human_s::carrying_objects
#define CARRY_KEY 1
#define CARRY_AXE 8
#define CARRY_EVIDENCE 0x20

// HumanData::m_flags. FreeWillyAndBilly.cpp has more of them
#define HUMAN_FOLLOWS_OBJECT 1
#define HUMAN_FOLLOWS_HUMAN 2
#define HUMAN_FOLLOWS_WAYPOINT 4            // goes where the other one is going
#define HUMAN_IS_FOLLOWED 8

// sm_type_e: the highest bits of a message say who may send it
#define MSG_IS_SYSTEM 0x80000000
#define MSG_IS_GAME 0x40000000

// Item::m_flags, for everything on the screen
#define ITEM_ALIGN_RIGHT 1                  // LayoutMgr::m_flags has the first three as well
#define ITEM_ALIGN_CENTRE 2
#define ITEM_ALIGN_MASK 3
#define ITEM_ALIGN_FREELY 4                 // the alignment starts from the item's own place
#define ITEM_HIDDEN 8
#define ITEM_DISABLED 0x10
#define ITEM_LIGHTS_UP 0x20                 // its colour goes towards that of the focus
#define ITEM_FLASHES 0x40
#define ITEM_ANIM_POS 0x100                 // is moving, turning, changing its size
#define ITEM_ANIM_ROT 0x200
#define ITEM_ANIM_SCALE 0x400
#define ITEM_ANIM_MASK 0x700
#define ITEM_CHANGED 0x800                  // has another place, angle or size than in the last frame
#define ITEM_NO_LAYOUT 0x1000               // the layout manager leaves it alone
#define ITEM_OWN_PLACE 0x2000               // the layout manager only aligns it
#define ITEM_NO_FOCUS 0x4000                // can't be chosen
#define ITEM_REMOVE 0x8000                  // goes when nobody is in the middle of the list
#define ITEM_BEHIND 0x10000                 // drawn behind the others
#define ITEM_NO_VIEWPORT 0x20000            // doesn't fade at the edges of the part that is seen
#define ITEM_REALIGN 0x40000                // its alignment is worked out next time
#define IMAGE_WAVY 0x1000000
#define IMAGE_OVERRIDE_UVS 0x2000000        // see Image::set_image_override_uvs
#define MENU_HAS_FOCUS_INDICATORS 0x2000000 // two hands point at the item with the focus, which is larger than the others
#define MENU_NO_SCROLL 0x4000000

// LayoutMgr::m_flags
#define LAYOUT_CHANGED 4                    // the items get their places anew

// How something is mixed with the picture: bits 20 to 23 of a mesh's flags, the number of a line of blend_mode_table (RenderMgr.cpp)
#define BLEND_MODE_SOLID 0x100000
#define BLEND_MODE_CUTOUT 0x200000               // leaves out what is quite transparent in the texture
#define BLEND_MODE_ADD 0x300000                  // makes the picture brighter
#define BLEND_MODE_SUBTRACT 0x400000             // makes it darker
#define BLEND_MODE_ALPHA 0x500000                // by the alpha of the texture and the colour
#define BLEND_MODE_SHADOW 0x700000               // like BLEND_MODE_ALPHA
#define BLEND_MODE_CUTOUT_ALPHA 0x800000         // both
#define BLEND_MODE_ALPHA_NO_DEPTH 0x900000       // leaves the depth as it was
#define BLEND_MODE_DEPTH_FIRST 0xA00000          // only the depth. For a mesh: then once more with BLEND_MODE_AFTER_DEPTH
#define BLEND_MODE_AFTER_DEPTH 0xB00000          // like BLEND_MODE_ALPHA
#define BLEND_MODE_MASK 0xF00000

// The effects
#define GFX_STARTED 0x80000000              // m_lightray_flags, m_ribbon_flags, m_spline_flags: the first call of the behaviour has been
#define RIBBON_MESSAGE_SENT 1               // m_ribbon_flags
#define RIBBON_HAS_PATH 2                   // m_ribbon_flags: finds its way through the rooms, m_mini_findpath
#define RIBBON_GONE 0x80000000              // Ribbon::m_flags: has arrived, or its target is gone
#define SPLINE_ALWAYS_DRAWN 0x8000000       // m_spline_flags: also when the camera looks elsewhere

// texture_info_s::flags, as load_texture gets them
#define TEXTURE_RENDER_TARGET 0x200              // the program draws into it
#define TEXTURE_WITH_ALPHA 0x400
#define TEXTURE_FRAME_BUFFER_0 0x800             // one of the two pictures for the screen
#define TEXTURE_FRAME_BUFFER_1 0x1000
#define TEXTURE_SHOCK_WAVE 0x40000               // named in a template. It stays when its last user goes
#define TEXTURE_PRELOADED 0x100000               // loaded with the level. It stays, too, until the level ends

// BaseTexture::m_flags
#define TEXDATA_ALPHA 1
#define TEXDATA_MIPMAPS 0x10                     // has smaller versions, in memory of their own
#define TEXDATA_FRAME_BUFFER 0x20                // is a picture for the screen

// Sprite::flags. The highest four bits are the kind: BaseTextureMgr::m_sprite_caps_table has the flags of each kind of particle
#define SPRITE_ANCHOR_TOP 0x20                   // hangs from its place
#define SPRITE_ANCHOR_BOTTOM 0x40                // stands on its place
#define SPRITE_ONE_PICTURE 0x80                  // its picture doesn't change
#define SPRITE_ON_SCREEN 0x100                   // its place is one on the screen, not in the world
#define SPRITE_ANCHOR_CORNER 0x200               // its place is that of its corner, not of its middle
#define SPRITE_KIND_BLUR_1 0x60000000            // the two with motion blur: they need the place of the frame before
#define SPRITE_KIND_BLUR_2 0x70000000
#define SPRITE_KIND_MASK 0xF0000000

// draw_screen_space_strip and draw_world_space_strip
#define STRIP_TEXTURED 1
#define STRIP_ALPHA 2
#define STRIP_GOURAUD 4                          // each corner has a colour of its own
#define STRIP_LINES 8
#define STRIP_ALSO_LINES 0x10                    // the same as STRIP_LINES
#define STRIP_FAN 0x20                           // all triangles have the first corner in common

#endif
