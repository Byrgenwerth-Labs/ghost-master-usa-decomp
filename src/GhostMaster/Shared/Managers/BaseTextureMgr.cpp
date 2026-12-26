// BaseTextureMgr.cpp -- the table of the textures: each file is loaded once and counted. A nelly is a sprite whose pictures are textures of their own

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "logging.h"
#include "FileMgr.h"
#include "BaseTextureMgr.h"

unsigned int BaseTextureMgr::m_sprite_caps_table[7] =
        { 0x10000000, 0x3000011F, 0x3000001F, 0x4000001D, 0x5000001D, 0x60000019, 0x70000019 };

/*
================
BaseTextureMgr::init
================
*/
bool BaseTextureMgr::init()
{
    init_textures();
    m_error_tex_id = load_error_texture();
    return true;
}

/*
================
BaseTextureMgr::shutdown
================
*/
bool BaseTextureMgr::shutdown()
{
    shutdown_textures();
    return true;
}

/*
================
BaseTextureMgr::init_textures
================
*/
void BaseTextureMgr::init_textures()
{
    ulong texture_id;
    texture_info_s *tex_info_p;

    memset(m_texture_table, 0, sizeof(m_texture_table));

    tex_info_p = m_texture_table;
    for (texture_id = 0; texture_id < 640; texture_id++) {
        strcpy(tex_info_p->filename, "EMPTY");
        tex_info_p++;
    }
}

/*
================
BaseTextureMgr::shutdown_textures
================
*/
void BaseTextureMgr::shutdown_textures()
{
    ulong texture_id;

    for (texture_id = 0; texture_id < 640; texture_id++) {
        free_texture(texture_id);
    }
}

/*
================
BaseTextureMgr::get_texture_id_by_filename

-1 when the file isn't loaded
================
*/
int BaseTextureMgr::get_texture_id_by_filename(char *filename_p)
{
    ulong texture_id;
    texture_info_s *tex_info_p;

    tex_info_p = m_texture_table;
    for (texture_id = 0; texture_id < 640; texture_id++) {
        if (tex_info_p->load_count && !strcasecmp(filename_p, tex_info_p->filename)) {
            return texture_id;
        }
        tex_info_p++;
    }
    return -1;
}

/*
================
BaseTextureMgr::get_filename_by_texture_id
================
*/
char *BaseTextureMgr::get_filename_by_texture_id(ulong tex_id)
{
    return m_texture_table[tex_id].filename;
}

/*
================
BaseTextureMgr::get_free_texture_id

Stops the game when the table is full
================
*/
ulong BaseTextureMgr::get_free_texture_id()
{
    ulong texture_id;
    texture_info_s *tex_info_p;

    tex_info_p = m_texture_table;
    for (texture_id = 0; texture_id < 640; texture_id++) {
        if (!tex_info_p->load_count) {
            return texture_id;
        }
        tex_info_p++;
    }
    SHUT_DOWN("Ran out of texture slots", 243)
    return (ulong) -1;
}

/*
================
BaseTextureMgr::get_resource_info

Counts the textures that stay in the graphics chip's memory and those that are sent there when they are needed
================
*/
void BaseTextureMgr::get_resource_info(int &num_static, int &num_dynamic)
{
    ulong texture_id;
    texture_info_s *tex_info_p;

    num_static = num_dynamic = 0;

    tex_info_p = m_texture_table;
    for (texture_id = 0; texture_id < 640; texture_id++) {
        if (tex_info_p->load_count) {
            if (tex_info_p->static_tex) {
                num_static++;
            } else {
                num_dynamic++;
            }
        }
        tex_info_p++;
    }
}

// The files that always stay in the graphics chip's memory. There are none
char *static_textures[1] = { NULL };

/*
================
forced_static

True for a file of the table static_textures. name_p can have a directory in front
================
*/
static lbool forced_static(char *name_p)
{
    char *root_p;
    char **n_p;

    root_p = strrchr(name_p, '\\');
    if (!root_p) {
        root_p = name_p;
    } else {
        root_p++;
    }

    n_p = static_textures;
    while (*n_p) {
        if (!strcasecmp(root_p, *n_p)) {
            return 1;
        }
        n_p++;
    }
    return 0;
}

/*
================
BaseTextureMgr::inc_load_count

One more user of a texture that is loaded already. False when it isn't
================
*/
lbool BaseTextureMgr::inc_load_count(int tex_id)
{
    if (is_valid_texture(tex_id)) {
        m_texture_table[tex_id].load_count++;
        return 1;
    }
    return 0;
}

/*
================
BaseTextureMgr::load_texture

Makes an entry for a picture that is in the memory already. filename_p is its name in the table
================
*/
ulong BaseTextureMgr::load_texture(char *filename_p, Texture *texture_p, int flags)
{
    ulong texture_id;
    char new_name[256];
    char *dot_p;

    strcpy(new_name, filename_p);

    dot_p = strrchr(new_name, '.');
    if (dot_p) {
        strcpy(dot_p, ".tex");
    } else {
        strcat(new_name, ".tex");
    }
    strrchr(new_name, '\\');    // the result isn't used, and neither is new_name

    texture_id = get_texture_id_by_filename(filename_p);
    if (texture_id != -1) {
        return texture_id;
    }

    texture_id = get_free_texture_id();
    texture_id = load_texture_into_slot(filename_p, texture_p, flags, texture_id, 0, NULL);
    if (texture_id == m_error_tex_id) {
        m_texture_table[texture_id].load_count++;
    } else {
        m_texture_table[texture_id].load_count = 1;
    }
    m_texture_table[texture_id].flags |= 8;
    return texture_id;
}

/*
================
BaseTextureMgr::load_texture

Loads a texture file, or counts one user more when it is loaded already. The ending of the name is made .tex. static_tex keeps the texture in
the graphics chip's memory for good. return_header_p, if it isn't NULL, gets the file's head
================
*/
ulong BaseTextureMgr::load_texture(char *filename_p, int flags, bool static_tex, Texture *return_header_p)
{
    ulong texture_id;
    char new_name[256];
    char *dot_p;

    strcpy(new_name, filename_p);

    dot_p = strrchr(new_name, '.');
    if (dot_p) {
        strcpy(dot_p, ".tex");
    } else {
        strcat(new_name, ".tex");
    }

    if (forced_static(new_name)) {
        static_tex = true;
    }

    texture_id = get_texture_id_by_filename(new_name);
    if (texture_id != -1) {
        if (static_tex) {
            if (!m_texture_table[texture_id].static_tex) {
                SHUT_DOWN_WITH(515, "Trying to load texture %s as STATIC when it already exists as DYNAMIC!", new_name)
            }
        }

        if (return_header_p) {
            FILE *file_p;

            file_p = fopen(new_name, "rb");
            if (file_p) {
                fread(return_header_p, sizeof(Texture), 1, file_p);
                fclose(file_p);
            }
        }

        m_texture_table[texture_id].load_count++;
        return texture_id;
    }

    texture_id = get_free_texture_id();
    texture_id = load_texture_into_slot(new_name, flags, texture_id, static_tex, return_header_p);
    if (texture_id == m_error_tex_id) {
        m_texture_table[texture_id].load_count++;
    } else {
        m_texture_table[texture_id].load_count = 1;
        if (static_tex) {
            m_texture_table[texture_id].static_tex = 1;
        }
    }
    return texture_id;
}

/*
================
BaseTextureMgr::free_texture

One user less; the last one frees it. True when it was freed. The texture for errors stays, and so do those that a level loaded ahead
of their use and those of the shock waves
================
*/
lbool BaseTextureMgr::free_texture(ulong texture_id)
{
    texture_info_s *tex_info_p;

    if (texture_id == m_error_tex_id) {
        return 0;
    }

    tex_info_p = &m_texture_table[texture_id];
    if (tex_info_p->flags & (TEXTURE_PRELOADED | TEXTURE_SHOCK_WAVE)) {
        return 0;
    }
    if (!tex_info_p->load_count) {
        return 0;
    }

    if (--tex_info_p->load_count == 0) {
        free_the_texture(texture_id);
        strcpy(tex_info_p->filename, "EMPTY");
        tex_info_p->width = 0;
        tex_info_p->height = 0;
        tex_info_p->flags = 0;
        tex_info_p->static_tex = 0;
        return 1;
    }
    return 0;
}

/*
================
BaseTextureMgr::free_texture_by_filename
================
*/
lbool BaseTextureMgr::free_texture_by_filename(char *filename_p)
{
    ulong texture_id;

    texture_id = get_texture_id_by_filename(filename_p);
    if (texture_id == -1) {
        return 0;
    }
    return free_texture(texture_id);
}

/*
================
BaseTextureMgr::dump_texture_info
================
*/
void BaseTextureMgr::dump_texture_info()
{
    texture_info_s *tex_info_p;
    ulong texture_id;

    tex_info_p = m_texture_table;
    for (texture_id = 0; texture_id < 640; texture_id++) {
        if (tex_info_p->load_count) {
            printf("Texture slot %i:\n  Filename=%s\n  load count= %u\n  flags=0x%08X\n  width=%u\n  height=%u", texture_id, tex_info_p->filename,
                    tex_info_p->load_count, tex_info_p->flags, tex_info_p->width, tex_info_p->height);
        }
        tex_info_p++;
    }
}

/*
================
BaseTextureMgr::load_nelly

Loads a sprite with several pictures. Its file is a text: the number of the pictures, their size in pixels, then a line with the texture of each
================
*/
ulong BaseTextureMgr::load_nelly(char *filename_p)
{
    ulong n;
    char sprite_dir[260];
    char full_filename[260];
    int file_handle;
    ulong nelly_id;
    nelly_s *nelly_p;
    char frame_filename[260];
    char *frame_filename_p;
    char *buf;
    char *pos;

    for (n = 0; n < m_num_alloced_nellys; n++) {
        if (!strcasecmp(m_nellys_p[n].name, filename_p)) {
            m_nellys_p[n].num_refs++;
            return n;
        }
    }

    sprintf(sprite_dir, "%s", "SPRITES\\");
    sprintf(full_filename, "%s%s", sprite_dir, filename_p);

    file_handle = file_mgr.open_file(full_filename, FM_READ_ONLY);
    if (file_handle < 0) {
        SHUT_DOWN_WITH(752, "Failed to load nelly '%s'", full_filename)
    }

    n = file_mgr.get_file_size(file_handle);
    buf = (char *) dbg_malloc(0, n + 1, 757, __FILE__, NULL);
    memset(buf, 0, n + 1);
    file_mgr.read_file(file_handle, buf, n);
    file_mgr.close_file(file_handle);

    // the first entry that nobody uses any more, or a new one at the end
    nelly_p = NULL;
    for (nelly_id = 0; nelly_id < m_num_alloced_nellys; nelly_id++) {
        if (!m_nellys_p[nelly_id].num_refs) {
            nelly_p = &m_nellys_p[nelly_id];
            break;
        }
    }
    if (!nelly_p) {
        nelly_id = m_num_alloced_nellys;
        m_num_alloced_nellys++;
        m_nellys_p = (nelly_s *) realloc(m_nellys_p, m_num_alloced_nellys * sizeof(nelly_s));
        nelly_p = &m_nellys_p[nelly_id];
    }

    strcpy(nelly_p->name, filename_p);
    nelly_p->num_refs = 1;
    m_num_used_nellys++;

    sscanf(buf, "%i", &nelly_p->num_frames);
    pos = strchr(buf, '\n');
    pos++;
    if (nelly_p->num_frames > 32) {
        SHUT_DOWN("Sprite frame  has too many frames", 801)
    }

    sscanf(pos, "%i", &nelly_p->uv_size);
    pos = strchr(pos, '\n');
    pos++;
    if ((nelly_p->uv_size & 0xF) || nelly_p->uv_size > 256) {
        SHUT_DOWN("Nelly is too wide, should be a multiple of 16 and <=256", 811)
    }

    strcpy(frame_filename, sprite_dir);
    frame_filename_p = &frame_filename[strlen(frame_filename)];
    for (n = 0; n < nelly_p->num_frames; n++) {
        char full_frame_filename[256];

        sscanf(pos, "%s", frame_filename_p);
        pos = strchr(pos, '\n');
        pos++;

        sprintf(full_frame_filename, "%s%s", "SPRITES\\", frame_filename_p);
        nelly_p->uv_pos[n] = load_texture(full_frame_filename, 0, false, NULL);
    }

    dbg_free(buf);
    return nelly_id;
}

/*
================
BaseTextureMgr::free_nelly

Frees the entry, not the textures of its pictures. Empty entries at the end of the table go, too
================
*/
void BaseTextureMgr::free_nelly(ulong nelly_id)
{
    nelly_s *nelly_p;

    nelly_p = &m_nellys_p[nelly_id];
    nelly_p->num_refs--;
    if (nelly_p->num_refs) {
        return;
    }

    if (nelly_id == m_num_alloced_nellys - 1) {
        if (m_num_alloced_nellys) {
            do {
                m_num_alloced_nellys--;
                nelly_p--;
            } while (!nelly_p->num_refs && m_num_alloced_nellys);
        }
        m_nellys_p = (nelly_s *) realloc(m_nellys_p, m_num_alloced_nellys * sizeof(nelly_s));
    }
    m_num_used_nellys--;
}

/*
================
BaseTextureMgr::get_nelly
================
*/
nelly_s &BaseTextureMgr::get_nelly(int nelly_id)
{
    return m_nellys_p[nelly_id];
}

/*
================
BaseTextureMgr::is_valid_texture
================
*/
bool BaseTextureMgr::is_valid_texture(int tex_id)
{
    if (tex_id < 0 || tex_id >= 640) {
        return false;
    }
    return m_texture_table[tex_id].load_count != 0;
}

/*
================
BaseTextureMgr::get_texture_width
================
*/
int BaseTextureMgr::get_texture_width(int tex_id)
{
    return m_texture_table[tex_id].width;
}

/*
================
BaseTextureMgr::get_texture_height
================
*/
int BaseTextureMgr::get_texture_height(int tex_id)
{
    return m_texture_table[tex_id].height;
}

/*
================
BaseTextureMgr::get_texture_name
================
*/
char *BaseTextureMgr::get_texture_name(int tex_id)
{
    return m_texture_table[tex_id].filename;
}

/*
================
BaseTextureMgr::load_error_texture

The texture that stands for every one that can't be loaded
================
*/
int BaseTextureMgr::load_error_texture()
{
    char error_texture[256];
    int error_tex_id;

    sprintf(error_texture, "%scommon_textures\\error_texture.tex", "LEVELS\\");

    error_tex_id = get_texture_id_by_filename(error_texture);
    if (error_tex_id != 0xFFFFFFFF) {
        return error_tex_id;
    }

    error_tex_id = load_texture(error_texture, 0, false, NULL);
    if (error_tex_id == 0xFFFFFFFF) {
        SHUT_DOWN("Error loading ERROR texture!\n", 1018)
    }
    return error_tex_id;
}

/*
================
BaseTextureMgr::dump_texture_list_to_file

Writes nothing in the release
================
*/
lbool BaseTextureMgr::dump_texture_list_to_file(char *filename_p)
{
    return 1;
}

/*
================
BaseTextureMgr::free_all_preloaded_textures

Frees the textures that a level loaded ahead of their use (that flag protects them from free_texture), however many users they have
================
*/
void BaseTextureMgr::free_all_preloaded_textures()
{
    texture_info_s *tex_info_p;

    tex_info_p = m_texture_table;
    for (long texture_id = 0; texture_id < 640; texture_id++) {
        if (tex_info_p->load_count && (tex_info_p->flags & TEXTURE_PRELOADED)) {
            tex_info_p->load_count = 1;
            tex_info_p->flags &= ~TEXTURE_PRELOADED;
            free_texture(texture_id);
        }
        tex_info_p++;
    }
}
