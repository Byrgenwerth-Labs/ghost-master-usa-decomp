// fxscript.cpp -- the scripts of effects: compiles them, and carries them out as an object of the level

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "FxScript.h"
#include "Matrix.h"
#include "Vector.h"
#include "Parse.h"
#include "ResourceMgr.h"
#include "geom3d.h"
#include "objectmgr.h"
#include "AppTimer.h"
#include "FileMgr.h"
#include "logging.h"

lbool compile_fx_scripts = 0;                           // compiles the text anew before each effect
static char *fxscript_keywords[11] = {
    "Template", "ShakeOn", "ShakeOff", "SetOffset", "SetLoop", "Loop", "Delay", "RandomDelay", "PlaySfx", "End",
    NULL
};
Runtimeinfo FxScript::m_classFxScript = { "FxScript", &Object::m_classObject };

FxScriptResourceSet fx_script_resources;

/*
================
FxScript::get_runtime_info
================
*/
Runtimeinfo *FxScript::get_runtime_info() const
{
    return &m_classFxScript;
}

/*
================
init_effect

Starts the effect of a script at a place, turned to dir_p if there is one
================
*/
obj_handle init_effect(char *name_p, Vec3 &pos, Vec3 *dir_p)
{
    FxScript *fx_p = new FxScript;                        // our name

    fx_p->set_name(name_p);
    object_mgr.add_object(fx_p);
    fx_p->init(name_p, pos, dir_p);
    return fx_p->get_handle();
}

/*
================
preload_fx_script

Loads a script and all its templates before the level begins. They stay in memory
================
*/
void preload_fx_script(char *name_p)
{
    char absolute_filename[256];

    sprintf(absolute_filename, "GFX\\%s%s", name_p, ".FXS");

    Resource &res = fx_script_resources.load(absolute_filename);    // our name

    res.zero_used_count();
    res.set_free_strategy(RES_FREE_NEVER);

    FxScript script;

    script.init(res);
    script.load_all_resources();
}

/*
================
FxScript::load_all_resources

Goes through the script once without carrying it out, and loads its templates
================
*/
void FxScript::load_all_resources()
{
    FxScriptObjFile *file_p = (FxScriptObjFile *) m_resource_p->get_address();
    Vec3 origin;
    lbool exit = 0;

    m_matrix.get_translation(origin);
    origin += get_current_offset();
    do {
        const fxscript_keyword_e instruction = get_next_instruction();    // our name

        switch (instruction) {
        case FX_SCR_TEMPLATE: {
            Matrix mat = m_matrix;

            mat.set_translation(origin);

            char filename[256];

            sprintf(filename, "Templates\\%s.txt", file_p->get_resource_name(get_int()));
            preloading_from_fx_script = 1;

            Resource &res = template_resources.load(filename);    // our name

            preloading_from_fx_script = 0;
            res.zero_used_count();
            res.set_free_strategy(RES_FREE_NEVER);
            break;
        }
        case FX_SCR_LOOP:
        case FX_SCR_END:
            exit = 1;
            break;
        case FX_SCR_DELAY:
            get_float();
            break;
        case FX_SCR_RND_DELAY:
            get_float();
            get_float();
            break;
        case FX_SCR_SHAKE_ON:
            get_float();
            break;
        case FX_SCR_SHAKE_OFF:
            break;
        case FX_SCR_SET_OFFSET:
            get_vec4();
            break;
        case FX_SCR_SET_LOOP:
            get_int();
            break;
        case FX_SCR_PLAY_SFX:
            get_int();
            break;
        default:
            SHUT_DOWN("Code Me Please (load_all_resources)!", 218);
            break;
        }
    } while (!exit);
}

/*
================
FxScript::free_resources
================
*/
void FxScript::free_resources()
{
}

/*
================
init_effect
================
*/
obj_handle init_effect(char *name_p, Matrix &matrix)
{
    FxScript *fx_p = new FxScript;                        // our name

    fx_p->set_name(name_p);
    object_mgr.add_object(fx_p);
    fx_p->init(name_p, matrix);
    return fx_p->get_handle();
}

/*
================
FxScript::init

Only for preload_fx_script. It clears the whole object, the pointer to its virtual functions as well
================
*/
void FxScript::init(Resource &res)
{
    memset(this, 0, sizeof(FxScript));
    m_resource_p = &res;
    m_pc = ((FxScriptObjFile *) res.get_address())->get_base_pc();
}

/*
================
FxScript::init
================
*/
void FxScript::init(char *name_p, Vec3 &pos, Vec3 *dir_p)
{
    Matrix matrix;

    if (!dir_p) {
        matrix.do_glLoadIdentity();
        matrix.set_translation(pos);
    } else {
        Vec3 side = dir_p->cross(geom3d::up);
        Vec3 new_up = side.cross(*dir_p);

        matrix.set_x_axis(side.unit());
        matrix.set_y_axis(dir_p->unit());
        matrix.set_z_axis(new_up.unit());
        matrix.set_translation(pos);
    }
    init(name_p, matrix);
}

/*
================
FxScript::init

Loads the script and starts it. The axes of the matrix are exchanged with its rows for the templates
================
*/
void FxScript::init(char *name_p, Matrix &matrix)
{
    m_matrix = matrix;

    Matrix temp(m_matrix);
    Vec3 t;

    temp.get_translation(t);
    temp.set_translation(Vec3(0.0f, 0.0f, 0.0f));
    temp.transpose();
    temp.set_translation(t);
    m_matrix = temp;

    strcpy(m_name, name_p);
    if (compile_fx_scripts) {
        compile();
    }

    char absolute_filename[256];

    sprintf(absolute_filename, "GFX\\%s%s", name_p, ".FXS");
    m_resource_p = &fx_script_resources.load(absolute_filename);
    m_pc = ((FxScriptObjFile *) m_resource_p->get_address())->get_base_pc();
    m_loop_offset = m_loop_count = 0;
    m_current_offset.x = m_current_offset.y = m_current_offset.z = 0.0f;
    m_current_offset.w = 1.0f;
    m_num_child_handles = 0;
    m_waiting_to_die = 0;
    set_delay(0.0f);
}

/*
================
FxScript::execute

Carries the script out until the next delay. At its end the object waits until all effects that it made are gone
================
*/
void FxScript::execute()
{
    if (m_waiting_to_die) {
        int i;

        for (i = 0; i < m_num_child_handles; i++) {
            if (object_mgr.get_object_ptr(m_child_handles[i])) {
                break;
            }
        }
        if (i == m_num_child_handles) {
            printf("KILLED FX SCRIPT!\n");
            free_resources();
            fx_script_resources.free(m_resource_p);
            object_mgr.remove_object(this, __FILE__, 409, 0);
        }
        return;
    }
    if (m_delay != 0.0f) {
        m_delay -= app_timer.get_frames_passed();
        if (m_delay > 0.0f) {
            return;
        }
        set_delay(0.0f);
    }

    FxScriptObjFile *file_p = (FxScriptObjFile *) m_resource_p->get_address();
    Vec3 origin;
    lbool exit = 0;

    m_matrix.get_translation(origin);
    origin += get_current_offset();
    do {
        const fxscript_keyword_e instruction = get_next_instruction();    // our name

        switch (instruction) {
        case FX_SCR_TEMPLATE: {
            Matrix mat = m_matrix;

            mat.set_translation(origin);
            m_child_handles[m_num_child_handles++] = init_template(file_p->get_resource_name(get_int()), mat);
            break;
        }
        case FX_SCR_DELAY:
            exit = 1;
            set_delay(get_float());
            break;
        case FX_SCR_RND_DELAY:
            set_delay(get_frandom_number(get_float(), get_float()));
            exit = 1;
            break;
        case FX_SCR_SHAKE_ON:
            get_float();
            break;
        case FX_SCR_SHAKE_OFF:
            break;
        case FX_SCR_SET_OFFSET:
            m_current_offset = get_vec4();
            break;
        case FX_SCR_SET_LOOP:
            m_loop_offset = get_int();
            break;
        case FX_SCR_LOOP: {
            const int count = get_int();                  // our name

            if (m_loop_count == 0) {
                m_loop_count = count;
            } else {
                m_loop_count--;
                if (m_loop_count == 0) {
                    break;
                }
            }
            m_pc = &file_p->get_base_pc()[m_loop_offset];
            break;
        }
        case FX_SCR_PLAY_SFX:
            sound_mgr.play_sfx(get_int(), 1.0f, 0, origin);
            break;
        case FX_SCR_END:
            m_waiting_to_die = 1;
            exit = 1;
            break;
        default:
            SHUT_DOWN("Code Me Please (Execute)!", 562);
            break;
        }
    } while (!exit);
}

/*
================
FxScriptResourceSet::load_file
================
*/
void *FxScriptResourceSet::load_file(char *filename_p, Resource *resource_p)
{
    int handle = file_mgr.open_file(filename_p, FM_READ_ONLY);
    FxScriptObjFile *file_p;

    if (handle < 0) {
        char error[256];

        sprintf(error, "Error opening  Effects Script '%s'", filename_p);
        shut_down_game(error);
    }

    const int size = file_mgr.get_file_size(handle);      // our name

    file_p = (FxScriptObjFile *) dbg_malloc(0, size, 594, __FILE__, NULL);
    file_mgr.read_file(handle, file_p, size);
    file_mgr.close_file(handle);
    file_p->m_base_pc_p = (ulong *) &file_p[1];         // the numbers stand behind the head
    resource_p->set_address(file_p);
    resource_p->set_size(size);
    return resource_p->get_address();
}

/*
================
FxScriptResourceSet::free_file
================
*/
void FxScriptResourceSet::free_file(void *address_p)
{
    dbg_free(address_p);
}

/*
================
FxScript::compile

Compiles the script's text into the file that load_file reads. The text goes through the preprocessor first
================
*/
lbool FxScript::compile()
{
    char in_name[256];

    sprintf(in_name, "GFX\\%s%s", m_name, ".TXT");

    void *obj_file_p = dbg_malloc(0, 8192, 653, __FILE__, NULL);
    int handle = file_mgr.open_file(in_name, FM_READ_ONLY);

    if (handle < 0) {
        char error[256];

        sprintf(error, "Error opening  Effects Script %s\n", in_name);
        shut_down_game(error);
    }

    const int size = file_mgr.get_file_size(handle);      // our name
    char *text_file_p = (char *) dbg_malloc(0, size, 671, __FILE__, NULL);

    file_mgr.read_file(handle, text_file_p, size);
    file_mgr.close_file(handle);

    PreprocFile preproc;
    char *preproc_buffer_p = (char *) dbg_malloc(0, size * 8, 683, __FILE__, NULL);
    ulong preproc_size = preproc.parse_me(text_file_p, size, preproc_buffer_p, size * 8);

    dbg_free(text_file_p);
    if (!preproc_size) {
        char error[256];

        sprintf(error, "Error Opening Pre-Processor File For Effects Script %s\n", in_name);
        shut_down_game(error);
    }

    FxScriptFile file;

    if (!file.init(preproc_buffer_p, preproc_size, 0)) {
        SHUT_DOWN("Can't Init Fx Script Parser ", 704);
    }
    file.parse_me(in_name, (ulong *) obj_file_p);
    dbg_free(preproc_buffer_p);
    dbg_free(obj_file_p);
    return 1;
}

/*
================
FxScriptFile::parse_me

Compiles the text into object_file_p and writes the file with the ending FXS. Each keyword becomes a number, its values stand behind it.
Returns how many numbers there are, the head among them
================
*/
ulong FxScriptFile::parse_me(char *filename_p, ulong *object_file_p)
{
    char keyword[32];
    int int_var;
    float float_var;

    m_base_address_p = object_file_p;
    m_object_file_p = (FxScriptObjFile *) object_file_p;
    memset(m_object_file_p, 0, sizeof(FxScriptObjFile));

    m_base_address_p += sizeof(FxScriptObjFile) / sizeof(ulong);
    m_current_address_p = m_base_address_p;
    m_object_file_p->m_base_pc_p = m_base_address_p;
    m_object_file_p->m_num_resources = 0;
    memset(m_object_file_p->m_resource_filenames, 0, sizeof(m_object_file_p->m_resource_filenames));

    skip_white_spaces();
    while (!is_eof()) {
        fxscript_keyword_e type;

        skip_white_spaces();
        if (!get_next_word(keyword)) {
            error(get_last_error_string(), filename_p, get_line_number());
        }
        type = get_token(keyword);
        write((ulong) type);
        switch (type) {
        case FX_SCR_TEMPLATE:
            if (!get_next_string(keyword)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            write((ulong) m_object_file_p->get_num_resources());
            if (!add_resource_name(keyword)) {
                error("Can't Add Any More Templates To Script", filename_p, get_line_number());
            }
            break;
        case FX_SCR_DELAY:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            write(float_var);
            break;
        case FX_SCR_RND_DELAY:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            write(float_var);
            skip_white_spaces();
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            write(float_var);
            break;
        case FX_SCR_SHAKE_ON:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            write(float_var);
            break;
        case FX_SCR_SHAKE_OFF:
            break;
        case FX_SCR_SET_OFFSET:
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            write(float_var);
            skip_white_spaces();
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            write(float_var);
            skip_white_spaces();
            if (!get_next_float(float_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            write(float_var);
            write(1.0f);
            break;
        case FX_SCR_SET_LOOP:
            write(get_pc_offset() + 1);
            break;
        case FX_SCR_LOOP:
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            write(int_var);
            break;
        case FX_SCR_PLAY_SFX:
            if (!get_next_int(int_var)) {
                error(get_last_error_string(), filename_p, get_line_number());
            }
            write(int_var);
            break;
        case FX_SCR_END:
            break;
        default:
            SHUT_DOWN("Code Me Please (Parser)!", 909);
            break;
        case FX_SCR_END_ERROR: {
            char string[256];

            sprintf(string, "Illegal Keyword '%s'", keyword);
            error(string, filename_p, get_line_number());
            break;
        }
        }
        skip_white_spaces();
        if (type == FX_SCR_END) {
            break;
        }
    }
    m_object_file_p->m_size_in_longs = m_current_address_p - object_file_p;

    char write_name[256];
    char *dot_p;
    int handle;

    strcpy(write_name, filename_p);
    dot_p = strrchr(write_name, '.');
    if (dot_p) {
        *dot_p = 0;
    }
    strcat(write_name, ".FXS");
    handle = file_mgr.open_file(write_name, FM_CREATE_AND_READ_WRITE);
    if (handle < 0) {
        char err[256];

        sprintf(err, "Error Writing Fx Script Obj File '%s'", write_name);
        SHUT_DOWN(err, 954);
    }
    file_mgr.write_file(handle, m_object_file_p, sizeof(FxScriptObjFile));
    file_mgr.write_file(handle, m_object_file_p->m_base_pc_p, m_object_file_p->m_size_in_longs * sizeof(ulong));    // BUG: the head's size too much
    file_mgr.close_file(handle);
    return m_object_file_p->m_size_in_longs;
}

/*
================
FxScriptFile::add_resource_name

0 when there are 16 names
================
*/
lbool FxScriptFile::add_resource_name(char *name_p)
{
    if (m_object_file_p->m_num_resources == 16) {
        return 0;
    }
    strcpy(m_object_file_p->m_resource_filenames[m_object_file_p->m_num_resources], name_p);
    m_object_file_p->m_num_resources++;
    return 1;
}

/*
================
FxScriptFile::error

Stops the game
================
*/
void FxScriptFile::error(char *error_p, char *filename_p, int line_number)
{
    char string[512];

    sprintf(string, "TEMPLATE ERROR: %s", error_p);
    if (filename_p) {
        sprintf(&string[strlen(string)], "\nFile '%s'", filename_p);
    }
    if (line_number) {
        sprintf(&string[strlen(string)], "\nLine %d", line_number);
    }
    SHUT_DOWN(string, 1005);
}

/*
================
FxScriptFile::get_token

FX_SCR_END_ERROR when it is no keyword
================
*/
fxscript_keyword_e FxScriptFile::get_token(char *keyword_p)
{
    int i = 0;

    while (fxscript_keywords[i]) {
        if (strcmp(keyword_p, fxscript_keywords[i]) == 0) {
            return (fxscript_keyword_e) i;
        }
        i++;
    }
    return FX_SCR_END_ERROR;
}

