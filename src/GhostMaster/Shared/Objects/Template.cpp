// Template.cpp -- objects of the level described in text files: their class, name and values

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Matrix.h"
#include "Vector.h"
#include "BaseBody.h"
#include "entity.h"
#include "Actor.h"
#include "ShockWave.h"
#include "Object.h"
#include "FileMgr.h"
#include "List.h"
#include "Parse.h"
#include "ResourceMgr.h"
#include "geom3d.h"
#include "MiniFindpath.h"
#include "logging.h"

// Which classes an object of a class is, too: a command is allowed when its base_class is among them
base_class_e hero_hierachy[5] = { BC_ENTITY, BC_BODY, BC_ACTOR, BC_HERO, BC_ERROR };
base_class_e enemy_hierachy[5] = { BC_ENTITY, BC_BODY, BC_ACTOR, BC_ENEMY, BC_ERROR };
base_class_e prop_hierachy[5] = { BC_ENTITY, BC_BODY, BC_ACTOR, BC_PROP, BC_ERROR };
base_class_e psys_hierachy[3] = { BC_ENTITY, BC_PSYS, BC_ERROR };
base_class_e light_hierachy[3] = { BC_ENTITY, BC_LIGHT, BC_ERROR };
base_class_e shockwave_hierachy[4] = { BC_ENTITY, BC_GFXSYS, BC_SHOCKWAVE, BC_ERROR };
base_class_e sphere_hierachy[4] = { BC_ENTITY, BC_GFXSYS, BC_SPHERE, BC_ERROR };
static t_class_t valid_classes[8] = {
    { "Hero", hero_hierachy },
    { "Enemy", enemy_hierachy },
    { "Prop", prop_hierachy },
    { "ParticleSystem", psys_hierachy },
    { "DynamicLight", light_hierachy },
    { "Shockwave", shockwave_hierachy },
    { "Sphere", sphere_hierachy }
};
command_t command_type_list[23] = {
    { "Class", BC_ERROR },
    { "Name", BC_ERROR },
    { "HitPoints", BC_BODY },
    { "CollisionRadius", BC_ENTITY },
    { "Scale", BC_ENTITY },
    { "Shadow", BC_BODY },
    { "SetAI", BC_ACTOR },
    { "SetAIGroupID", BC_ACTOR },
    { "TurnRate", BC_ACTOR },
    { "ShockwaveTexture", BC_SHOCKWAVE },
    { "ShockwaveBlendMode", BC_SHOCKWAVE },
    { "ShockwaveInnerRadius", BC_SHOCKWAVE },
    { "ShockwaveOuterRadius", BC_SHOCKWAVE },
    { "ShockwaveInnerHeight", BC_SHOCKWAVE },
    { "ShockwaveOuterHeight", BC_SHOCKWAVE },
    { "ShockwaveLife", BC_SHOCKWAVE },
    { "ShockwaveDeltaRot", BC_SHOCKWAVE },
    { "ShockwaveNumSegments", BC_SHOCKWAVE },
    { "ShockwaveColour", BC_SHOCKWAVE },
    { "ShockwaveSetFlag", BC_SHOCKWAVE },
    { "ShockwaveInnerMove", BC_SHOCKWAVE },
    { "ShockwaveOuterMove", BC_SHOCKWAVE },
    { NULL, BC_ERROR }
};

TemplateResourceSet template_resources;

/*
================
init_template

Makes the object of a template at a place and returns its handle
================
*/
obj_handle init_template(char *template_name_p, Matrix &matrix)
{
    char filename[256];

    sprintf(filename, "Templates\\%s.txt", template_name_p);

    TemplateFile temp;

    return temp.parse_me(filename, matrix);
}

/*
================
init_template
================
*/
obj_handle init_template(char *template_name_p, Vec4 *pos_p, Vec4 *dir_p)
{
    char filename[256];

    sprintf(filename, "Templates\\%s.txt", template_name_p);

    TemplateFile temp;

    return temp.parse_me(filename, pos_p, dir_p);
}

/*
================
preload_template_resource
================
*/
void preload_template_resource(char *filename_p)
{
    TemplateFile temp;

    temp.preload_resources(filename_p);
}

/*
================
TemplateFile::error

Stops the game
================
*/
void TemplateFile::error(char *error_p, char *filename_p, int line_number)
{
    char string[512];

    sprintf(string, "TEMPLATE ERROR: %s", error_p);
    if (filename_p) {
        sprintf(&string[strlen(string)], "\nFile '%s'", filename_p);
    }
    if (line_number) {
        sprintf(&string[strlen(string)], "\nLine %d", line_number);
    }
    SHUT_DOWN(string, 237);
}

/*
================
TemplateFile::object_check

A command needs an object, and one of its class
================
*/
void TemplateFile::object_check(void *object_p, char *filename_p, class_e class_type, keyword_e type)
{
    t_class_s *class_p;
    base_class_e *hier_p;
    base_class_e command_base_class;

    if (!object_p) {
        char string[512];

        sprintf(string, "Trying To Use Command '%s' Before Entity Creation\n'Name' Command Must Come First", command_type_list[type].name_p);
        error(string, filename_p, get_line_number());
    }

    class_p = &valid_classes[class_type];
    hier_p = class_p->hierarchy_p;
    command_base_class = command_type_list[type].base_class;

    while (*hier_p != BC_ERROR) {
        if (*hier_p == command_base_class) {
            break;
        }
        hier_p++;
    }
    if (*hier_p == BC_ERROR) {
        char string[512];

        sprintf(string, "Can't Use Command '%s' On Class '%s'", command_type_list[type].name_p, valid_classes[class_type].name_p);
        error(string, filename_p, get_line_number());
    }
}

/*
================
TemplateFile::parse_me
================
*/
obj_handle TemplateFile::parse_me(char *filename_p, Vec4 *pos_p, Vec4 *dir_p)
{
    Matrix matrix;

    if (!dir_p) {
        matrix.do_glLoadIdentity();
        matrix.set_translation(*pos_p);
    } else {
        Vec3 side = dir_p->cross(geom3d::up);
        Vec3 new_up = side.cross(*dir_p);

        matrix.set_x_axis(side.unit());
        matrix.set_y_axis(dir_p->unit());
        matrix.set_z_axis(new_up.unit());
        matrix.set_translation(*pos_p);
    }
    return parse_me(filename_p, matrix);
}

/*
================
TemplateFile::parse_me

Reads the file and makes the object that it describes. The first word is its class, then its name, then values of that class
================
*/
obj_handle TemplateFile::parse_me(char *filename_p, Matrix &matrix)
{
    Entity *entity_p = NULL;

    if (!open(filename_p)) {
        error("Can't Open Open File", filename_p, 0);
    }

    char name[32] = "";
    char keyword[32];
    keyword_e type;
    class_e class_type = CLASS_ERROR;
    Vec3 pos;

    matrix.get_translation(pos);
    skip_white_spaces();
    if (!is_eof()) {
        if (!get_next_word(keyword)) {
            error(get_last_error_string(), filename_p, get_line_number());
        }
        if (get_token(keyword) != KEY_CLASS) {
            error("Missing Class Keyword", filename_p, get_line_number());
        }
        if (!get_next_word(keyword)) {
            error(get_last_error_string(), filename_p, get_line_number());
        }
        class_type = get_class_token(keyword);
        if (class_type == CLASS_ERROR) {
            char string[512];

            sprintf(string, "Unknown Class Name '%s'", keyword);
            error(string, filename_p, get_line_number());
        }
    } else {
        error("Unexpected EOF", filename_p, get_line_number());
    }
    while (!is_eof()) {
        int int_var;
        float float_var;

        if (!get_next_word(keyword)) {
            error(get_last_error_string(), filename_p, get_line_number());
        }
        skip_white_spaces();
        type = get_token(keyword);
        if (type == KEY_ERROR) {
            char string[512];

            sprintf(string, "Using Unknown Keyword '%s' On Class Name '%s'", keyword, valid_classes[class_type].name_p);
            error(string, filename_p, get_line_number());
        }
        if (type != KEY_NAME) {
            object_check(entity_p, filename_p, class_type, type);
        }
        switch (type) {
        case KEY_NAME:
            if (!get_next_string(name)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            switch (class_type) {
            case CLASS_HERO:
                entity_p = new Hero;
                entity_p->set_name("Hero Object");
                object_mgr.add_object(entity_p);
                break;
            case CLASS_ENEMY:
                entity_p = new Enemy;
                entity_p->set_name("Enemy Object");
                object_mgr.add_object(entity_p);
                break;
            case CLASS_PROP:
                entity_p = new Prop;
                entity_p->set_name("Prop Object");
                object_mgr.add_object(entity_p);
                break;
            case CLASS_PSYS:
                entity_p = (Entity *) object_mgr.get_object_ptr(run_effect(name, pos, (Vec4 *) &geom3d::up));
                break;
            case CLASS_SHOCKWAVE:
                entity_p = new Shockwave;
                entity_p->set_name("Shockwave");
                object_mgr.add_object(entity_p);
                break;
            case CLASS_SPHERE:
                entity_p = new Sphere;
                entity_p->set_name("Sphere");
                object_mgr.add_object(entity_p);
                break;
            default:
                error("Class Type Not Coded Yet!", filename_p, get_line_number());
                break;
            }
            if (!entity_p) {
                char string[512];

                sprintf(string, "Couldn't Create '%s' In Template", keyword);
                error(string, filename_p, get_line_number());
            }
            break;
        case KEY_HITPOINTS:
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((BaseBody *) entity_p)->set_hp(int_var);
            ((BaseBody *) entity_p)->set_max_hp(int_var);
            break;
        case KEY_RADIUS: {
            float f;

            if (!get_next_float(f)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            entity_p->set_collision_radius(f);
            break;
        }
        case KEY_SCALE: {
            float f;

            if (!get_next_float(f)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            entity_p->set_scale(f);
            break;
        }
        case KEY_SHADOW:
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((BaseBody *) entity_p)->create_shadow(SHADOW_TYPE_DISC);
            break;
        case KEY_SETAI:
            if (!get_next_string(keyword)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Actor *) entity_p)->set_ai(keyword);
            break;
        case KEY_SET_AI_GROUP_ID:
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Actor *) entity_p)->set_ai_group_id(int_var);
            break;
        case KEY_TURNRATE:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Actor *) entity_p)->set_turn_rate(float_var);
            break;
        case KEY_SHOCKWAVE_TEXTURE:
            if (!get_next_string(keyword)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            skip_white_spaces();
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->load_texture(keyword, int_var);
            break;
        case KEY_SHOCKWAVE_BLEND_MODE:
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_blend_mode(int_var << 20);
            break;
        case KEY_SHOCKWAVE_INNER_RADIUS:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_start_inner_radius(float_var);
            skip_white_spaces();
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_end_inner_radius(float_var);
            break;
        case KEY_SHOCKWAVE_OUTER_RADIUS:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_start_outer_radius(float_var);
            skip_white_spaces();
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_end_outer_radius(float_var);
            break;
        case KEY_SHOCKWAVE_INNER_HEIGHT:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_start_inner_height(float_var);
            skip_white_spaces();
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_end_inner_height(float_var);
            break;
        case KEY_SHOCKWAVE_OUTER_HEIGHT:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_start_outer_height(float_var);
            skip_white_spaces();
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_end_outer_height(float_var);
            break;
        case KEY_SHOCKWAVE_LIFE:
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_grow_life(int_var);
            skip_white_spaces();
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_stable_life(int_var);
            skip_white_spaces();
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_shrink_life(int_var);
            break;
        case KEY_SHOCKWAVE_DELTA_ROT:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_delta_rotation(float_var);
            break;
        case KEY_SHOCKWAVE_NUM_SEGMENTS:
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_num_segments(int_var);
            break;
        case KEY_SHOCKWAVE_COLOUR:
            int r;
            int g;
            int b;

            if (!get_next_int(r)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            skip_white_spaces();
            if (!get_next_int(g)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            skip_white_spaces();
            if (!get_next_int(b)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_colour(r, g, b);
            break;
        case KEY_SHOCKWAVE_SET_FLAG:
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_shockwave_flag(int_var);
            break;
        case KEY_SHOCKWAVE_INNER_MOVE:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_inner_move_rate(float_var);
            skip_white_spaces();
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_inner_move_decel(float_var);
            break;
        case KEY_SHOCKWAVE_OUTER_MOVE:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_outer_move_rate(float_var);
            skip_white_spaces();
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            ((Shockwave *) entity_p)->set_outer_move_decel(float_var);
            break;
        case KEY_ERROR: {
            char string[256];

            sprintf(string, "Illegal Keyword '%s'", keyword);
            error(string, filename_p, get_line_number());
            break;
        }
        }
        skip_white_spaces();
    }
    close();
    switch (class_type) {
    case CLASS_HERO:
        ((Hero *) entity_p)->init(name, pos, 30.0f);
        break;
    case CLASS_ENEMY:
        ((Enemy *) entity_p)->init(name, pos, 1, 30.0f);
        break;
    case CLASS_PROP:
        ((Prop *) entity_p)->init(name, pos, false);
        break;
    case CLASS_PSYS:
        break;                                          // run_effect has done it
    case CLASS_SHOCKWAVE:
        ((Shockwave *) entity_p)->init(matrix);
        break;
    case CLASS_SPHERE:
        ((Sphere *) entity_p)->init(pos);
        break;
    default:
        error("Class Type Init Call Not Coded Yet!", filename_p, get_line_number());
        break;
    }
    return entity_p->get_handle();
}

/*
================
TemplateFile::get_token
================
*/
keyword_e TemplateFile::get_token(char *keyword_p)
{
    int i = 0;

    while (command_type_list[i].name_p) {
        if (strcmp(keyword_p, command_type_list[i].name_p) == 0) {
            return (keyword_e) i;
        }
        i++;
    }
    return KEY_ERROR;
}

/*
================
TemplateFile::get_class_token
================
*/
class_e TemplateFile::get_class_token(char *keyword_p)
{
    int i = 0;

    while (valid_classes[i].name_p) {
        if (strcmp(keyword_p, valid_classes[i].name_p) == 0) {
            return (class_e) i;
        }
        i++;
    }
    return CLASS_ERROR;
}

/*
================
TemplateFile::open
================
*/
bool TemplateFile::open(char *filename_p)
{
    Resource res = template_resources.load(filename_p);
    char *const text_p = (char *) res.get_address();      // our name

    if (!init(text_p, res.get_size(), 1)) {
        error(get_last_error_string(), filename_p, get_line_number());
    }
    return true;
}

/*
================
TemplateFile::close
================
*/
bool TemplateFile::close()
{
    template_resources.free(get_base_memory());
    destroy();
    return true;
}

lbool preloading_from_fx_script = 0;

/*
================
TemplateResourceSet::load_file

When a script of effects is preloaded, the textures of the template are loaded, too
================
*/
void *TemplateResourceSet::load_file(char *filename_p, Resource *resource_p)
{
    int handle;
    void *mem_p;

    if (strlen(filename_p) >= 256) {
        char err[256];

        sprintf(err, "Template Filename '%s' Too Long!", filename_p);
        SHUT_DOWN(err, 883);
    }

    handle = file_mgr.open_file(filename_p, FM_READ_ONLY);
    if (handle < 0) {
        return NULL;
    }

    const int size = file_mgr.get_file_size(handle);      // our name

    mem_p = dbg_malloc(0, size, 897, __FILE__, NULL);
    resource_p->set_address(mem_p);
    resource_p->set_size(size);

    file_mgr.read_file(handle, mem_p, resource_p->get_size());
    file_mgr.close_file(handle);

    if (preloading_from_fx_script) {
        preload_template_resource(filename_p);
    }
    // BUG: nothing is returned here. BaseResourceSet::load takes the address from the resource and never notices
}

/*
================
TemplateResourceSet::free_file
================
*/
void TemplateResourceSet::free_file(void *address_p)
{
    dbg_free(address_p);
}

/*
================
TemplateFile::preload_resources

Reads the file like parse_me, but makes no object: it only loads the textures
================
*/
void TemplateFile::preload_resources(char *filename_p)
{
    lbool temp = preloading_from_fx_script;

    preloading_from_fx_script = 0;                      // or load_file would call this again

    bool is_open = open(filename_p);                      // our name

    preloading_from_fx_script = temp;
    if (!is_open) {
        error("Can't Open Open File", filename_p, 0);
    }

    char name[32] = "";
    char keyword[32];
    keyword_e type;
    class_e class_type = CLASS_ERROR;

    skip_white_spaces();
    if (!is_eof()) {
        if (!get_next_word(keyword)) {
            error(get_last_error_string(), filename_p, get_line_number());
        }
        if (get_token(keyword) != KEY_CLASS) {
            error("Missing Class Keyword", filename_p, get_line_number());
        }
        if (!get_next_word(keyword)) {
            error(get_last_error_string(), filename_p, get_line_number());
        }
        class_type = get_class_token(keyword);
        if (class_type == CLASS_ERROR) {
            char string[512];

            sprintf(string, "Unknown Class Name '%s'", keyword);
            error(string, filename_p, get_line_number());
        }
    } else {
        error("Unexpected EOF", filename_p, get_line_number());
    }
    while (!is_eof()) {
        int int_var;
        float float_var;

        if (!get_next_word(keyword)) {
            error(get_last_error_string(), filename_p, get_line_number());
        }
        skip_white_spaces();
        type = get_token(keyword);
        if (type == KEY_ERROR) {
            char string[512];

            sprintf(string, "Using Unknown Keyword '%s' On Class Name '%s'", keyword, valid_classes[class_type].name_p);
            error(string, filename_p, get_line_number());
        }
        switch (type) {
        case KEY_NAME:
            if (!get_next_string(name)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        case KEY_HITPOINTS:
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        case KEY_RADIUS: {
            float f;

            if (!get_next_float(f)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        }
        case KEY_SCALE: {
            float f;

            if (!get_next_float(f)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        }
        case KEY_SHADOW:
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        case KEY_SETAI:
            if (!get_next_string(keyword)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        case KEY_SET_AI_GROUP_ID:
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        case KEY_TURNRATE:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        case KEY_SHOCKWAVE_TEXTURE:
            if (!get_next_string(keyword)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            skip_white_spaces();
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            texture_mgr.load_texture(keyword, TEXTURE_SHOCK_WAVE, false, NULL);
            break;
        case KEY_SHOCKWAVE_BLEND_MODE:
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        case KEY_SHOCKWAVE_INNER_RADIUS:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            skip_white_spaces();
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        case KEY_SHOCKWAVE_OUTER_RADIUS:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            skip_white_spaces();
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        case KEY_SHOCKWAVE_INNER_HEIGHT:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            skip_white_spaces();
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        case KEY_SHOCKWAVE_OUTER_HEIGHT:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            skip_white_spaces();
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        case KEY_SHOCKWAVE_LIFE:
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            skip_white_spaces();
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            skip_white_spaces();
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        case KEY_SHOCKWAVE_DELTA_ROT:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        case KEY_SHOCKWAVE_NUM_SEGMENTS:
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        case KEY_SHOCKWAVE_COLOUR:
            int r;
            int g;
            int b;

            if (!get_next_int(r)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            skip_white_spaces();
            if (!get_next_int(g)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            skip_white_spaces();
            if (!get_next_int(b)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        case KEY_SHOCKWAVE_SET_FLAG:
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        case KEY_SHOCKWAVE_INNER_MOVE:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            skip_white_spaces();
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        case KEY_SHOCKWAVE_OUTER_MOVE:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            skip_white_spaces();
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            break;
        case KEY_ERROR: {
            char string[256];

            sprintf(string, "Illegal Keyword '%s'", keyword);
            error(string, filename_p, get_line_number());
            break;
        }
        }
        skip_white_spaces();
    }
    close();
}
