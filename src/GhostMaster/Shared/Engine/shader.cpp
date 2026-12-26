// shader.cpp -- shaders: layers of textures that move, turn, grow and fade with time, and their files, which are texts

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "logging.h"
#include "AppTimer.h"
#include "FileMgr.h"
#include "Parse.h"
#include "shader.h"

/*
================
ShaderXform::unit

Resets the transform to the identity: no shift, unit scale and no rotation
================
*/
void ShaderXform::unit()
{
    m_translate_wave[0].init(WAVETYPE_FLAT, 0.0f, 0.0f, 0.0f, 0.0f);
    m_translate_wave[1].init(WAVETYPE_FLAT, 0.0f, 0.0f, 0.0f, 0.0f);
    m_scale_wave[0].init(WAVETYPE_FLAT, 0.0f, 0.0f, 0.0f, 1.0f);
    m_scale_wave[1].init(WAVETYPE_FLAT, 0.0f, 0.0f, 0.0f, 1.0f);
    m_rotate_wave.init(WAVETYPE_FLAT, 0.0f, 0.0f, 0.0f, 0.0f);

    m_translate[0] = m_translate[1] = m_rotate = 0.0f;
    m_scale[0] = m_scale[1] = 1.0f;
}

/*
================
ShaderXform::is_unit

Tells whether the transform stays at the identity for all times
================
*/
bool ShaderXform::is_unit()
{
    if (m_translate_wave[0].is_constant(0.0f)
            && m_translate_wave[1].is_constant(0.0f)
            && m_scale_wave[0].is_constant(1.0f)
            && m_scale_wave[1].is_constant(1.0f)
            && m_rotate_wave.is_constant(0.0f)) {
        return true;
    }
    return false;
}

/*
================
ShaderXform::set

Builds the texture transform matrix for the current translation, rotation and scale, rotating around the centre of the texture
================
*/
void ShaderXform::set()
{
    m_vu_info.make_id();
    m_vu_info.translate(0.5f, 0.5f);
    m_vu_info.rotate(m_rotate * 360.0f);
    m_vu_info.scale(m_scale[0], m_scale[1]);
    // BUG: divides the y translation by m_scale[0] instead of m_scale[1]
    m_vu_info.translate(-0.5f + m_translate[0] / m_scale[0], -0.5f + m_translate[1] / m_scale[0]);
}

/*
================
ShaderXform::animate

Evaluates the translation, scale and rotation waveforms at time t
================
*/
void ShaderXform::animate(float t)
{
    m_translate[0] = m_translate_wave[0].get_at(t);
    m_translate[1] = m_translate_wave[1].get_at(t);

    m_scale[0] = m_scale_wave[0].get_at(t);
    m_scale[1] = m_scale_wave[1].get_at(t);

    m_rotate = m_rotate_wave.get_at(t);
}

/*
================
ShaderXform::deserialise

Reads a transform's waveforms from a text file
================
*/
void ShaderXform::deserialise(FILE *file_p)
{
    fscanf(file_p, "ShaderXform ( translate = ");
    m_translate_wave[0].deserialise(file_p);
    fscanf(file_p, " , ");
    m_translate_wave[1].deserialise(file_p);
    fscanf(file_p, " ) , ");

    fscanf(file_p, " scale = ( ");
    m_scale_wave[0].deserialise(file_p);
    fscanf(file_p, " , ");
    m_scale_wave[1].deserialise(file_p);
    fscanf(file_p, " ) , ");

    fscanf(file_p, " rotate = ");
    m_rotate_wave.deserialise(file_p);
    fscanf(file_p, " ) ) ");
}

/*
================
ShaderXform::deserialise

Reads a transform's waveforms from a text parser
================
*/
void ShaderXform::deserialise(BaseParser &parser)
{
    parser.skip_word("ShaderXform");
    parser.skip_white_spaces();
    parser.skip_separator('(');
    parser.skip_white_spaces();
    parser.skip_word("translate");
    parser.skip_white_spaces();
    parser.skip_separator('=');
    parser.skip_white_spaces();

    m_translate_wave[0].deserialise(parser);

    parser.skip_white_spaces();
    parser.skip_separator(',');
    parser.skip_white_spaces();

    m_translate_wave[1].deserialise(parser);

    parser.skip_white_spaces();
    parser.skip_separator(')');
    parser.skip_white_spaces();

    parser.skip_white_spaces();
    parser.skip_separator(',');
    parser.skip_white_spaces();

    parser.skip_white_spaces();
    parser.skip_word("scale");

    parser.skip_white_spaces();
    parser.skip_separator('=');
    parser.skip_white_spaces();
    parser.skip_separator('(');
    parser.skip_white_spaces();

    m_scale_wave[0].deserialise(parser);

    parser.skip_white_spaces();
    parser.skip_separator(',');
    parser.skip_white_spaces();

    m_scale_wave[1].deserialise(parser);

    parser.skip_white_spaces();
    parser.skip_separator(')');
    parser.skip_white_spaces();

    parser.skip_white_spaces();
    parser.skip_separator(',');
    parser.skip_white_spaces();

    parser.skip_white_spaces();
    parser.skip_word("rotate");
    parser.skip_white_spaces();
    parser.skip_separator('=');
    parser.skip_white_spaces();
    m_rotate_wave.deserialise(parser);

    parser.skip_white_spaces();
    parser.skip_separator(')');
    parser.skip_white_spaces();
    parser.skip_separator(')');
    parser.skip_white_spaces();
}

/*
================
ShaderXform::serialise

Writes a transform's waveforms to a text file, indented by indent tabs
================
*/
void ShaderXform::serialise(FILE *file_p, int indent)
{
    char tabbage[17] = "\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t";
    tabbage[indent] = '\0';

    fprintf(file_p, "ShaderXform (");

    fprintf(file_p, "\n%s\ttranslate=", tabbage);
    m_translate_wave[0].serialise(file_p);
    fprintf(file_p, " , ");
    m_translate_wave[1].serialise(file_p);
    fprintf(file_p, " ),");

    fprintf(file_p, "\n%s\tscale=( ", tabbage);
    m_scale_wave[0].serialise(file_p);
    fprintf(file_p, " , ");
    m_scale_wave[1].serialise(file_p);
    fprintf(file_p, " ),");

    fprintf(file_p, "\n%s\trotate=", tabbage);
    m_rotate_wave.serialise(file_p);
    fprintf(file_p, " )");

    fprintf(file_p, "\n%s)", tabbage);
}

/*
================
ShaderLayer::init

Sets a shader layer to its defaults under parent_p: identity transform and full intensity and alpha
================
*/
void ShaderLayer::init(Shader *parent_p)
{
    m_parent_p = parent_p;
    m_texture_type = 1;
    m_tex_id = 0;
    m_texcoord_type = 0;
    m_blend_type = 2;
    m_flags = 0;
    m_transform.unit();
    m_intensity_wave.init(WAVETYPE_FLAT, 0.0f, 0.0f, 0.0f, 1.0f);
    m_alpha_wave.init(WAVETYPE_FLAT, 0.0f, 0.0f, 0.0f, 1.0f);
}

/*
================
ShaderLayer::compile

Notes in the flags whether the layer has a transform at all: one without is never animated
================
*/
void ShaderLayer::compile()
{
    if (m_transform.is_unit()) {
        m_flags &= ~2;
    } else {
        m_flags |= 2;
    }
}

/*
================
ShaderLayer::set

Makes the layer's matrix for the vector unit, if it has a transform. The rest does nothing on the PS2
================
*/
void ShaderLayer::set(bool to_screen)
{
    if (m_flags & 2) {
        m_transform.set();
    }

    switch (m_texture_type) {
    case 0:
        break;
    case 1:
        if (m_parent_p->m_has_colours) {
            printf("Shader Has Colours\n");
        }
        break;
    }

    float x_plane[4] = { 0.01f, 0.0f, 0.0f, 0.0f };    // never read
    float y_plane[4] = { 0.0f, 0.01f, 0.0f, 0.0f };    // never read
    float z_plane[4] = { 0.0f, 0.0f, 0.01f, 0.0f };    // never read
}

/*
================
ShaderLayer::animate

Sets the transform, the intensity and the alpha to what their waves have at the time t
================
*/
void ShaderLayer::animate(float t)
{
    if (m_flags & 2) {
        m_transform.animate(t);
    }

    m_transform.m_vu_info.set_intensity(m_intensity_wave.get_at(t));
    m_transform.m_vu_info.set_alpha(m_alpha_wave.get_at(t));
}

/*
================
ShaderLayer::serialise

Writes the layer as text, indented by as many tabs. Both deserialise functions read it
================
*/
void ShaderLayer::serialise(FILE *file_p, int indent)
{
    char tabbage[17] = "\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t";
    tabbage[indent] = '\0';

    fprintf(file_p, "ShaderLayer (");

    fprintf(file_p, "\n%s\ttexture_type=0x%02X", tabbage, m_texture_type);
    fprintf(file_p, "\n%s\ttexcoord_type=0x%02X", tabbage, m_texcoord_type);
    fprintf(file_p, "\n%s\tblend_type=0x%02X", tabbage, m_blend_type);
    fprintf(file_p, "\n%s\tflags=0x%02X", tabbage, m_flags);
    if (m_tex_id) {
        fprintf(file_p, "\n%s\ttexture=%s", tabbage, texture_mgr.get_filename_by_texture_id(m_tex_id));
    } else {
        fprintf(file_p, "\n%s\ttexture=%s", tabbage, "NONE");
    }
    fprintf(file_p, "\n%s\tintensity = ", tabbage);
    m_intensity_wave.serialise(file_p);
    fprintf(file_p, "\n%s\talpha = ", tabbage);
    m_alpha_wave.serialise(file_p);
    fprintf(file_p, "\n%s\ttransform=", tabbage);
    m_transform.serialise(file_p, indent + 1);
    fprintf(file_p, "\n%s)", tabbage);
}

/*
================
ShaderLayer::deserialise

Reads what serialise wrote, and loads the texture
================
*/
void ShaderLayer::deserialise(FILE *file_p)
{
    ulong temp;

    fscanf(file_p, "ShaderLayer (");

    fscanf(file_p, " texture_type = 0x%02X", &temp);
    m_texture_type = temp;
    fscanf(file_p, " texcoord_type = 0x%02X", &temp);
    m_texcoord_type = temp;
    fscanf(file_p, " blend_type = 0x%02X", &temp);
    m_blend_type = temp;
    fscanf(file_p, " flags = 0x%02X", &temp);
    m_flags = temp;

    {
        char tex_fname[256];

        fscanf(file_p, " texture = %s ", tex_fname);
        if (m_texture_type == 0) {
            m_tex_id = texture_mgr.load_texture(tex_fname, 0x40000001, false, NULL);
        } else {
            m_tex_id = 0;
        }
    }

    fscanf(file_p, " intensity = ");
    m_intensity_wave.deserialise(file_p);

    fscanf(file_p, " alpha = ");
    m_alpha_wave.deserialise(file_p);

    fscanf(file_p, " transform = ");
    m_transform.deserialise(file_p);
    fscanf(file_p, " ) ");
}

/*
================
ShaderLayer::deserialise

The same from a parser
================
*/
void ShaderLayer::deserialise(BaseParser &parser)
{
    ulong temp;

    parser.skip_word("ShaderLayer");
    parser.skip_white_spaces();
    parser.skip_separator('(');
    parser.skip_white_spaces();

    parser.skip_word("texture_type");
    parser.skip_white_spaces();
    parser.skip_separator('=');
    parser.skip_white_spaces();
    parser.get_next_hex_int(temp, 2);
    parser.skip_white_spaces();
    m_texture_type = temp;

    parser.skip_word("texcoord_type");
    parser.skip_white_spaces();
    parser.skip_separator('=');
    parser.skip_white_spaces();
    parser.get_next_hex_int(temp, 2);
    parser.skip_white_spaces();
    m_texcoord_type = temp;

    parser.skip_word("blend_type");
    parser.skip_white_spaces();
    parser.skip_separator('=');
    parser.skip_white_spaces();
    parser.get_next_hex_int(temp, 2);
    parser.skip_white_spaces();
    m_blend_type = temp;

    parser.skip_word("flags");
    parser.skip_white_spaces();
    parser.skip_separator('=');
    parser.skip_white_spaces();
    parser.get_next_hex_int(temp, 2);
    parser.skip_white_spaces();
    m_flags = temp;

    parser.skip_word("texture");
    parser.skip_white_spaces();
    parser.skip_separator('=');
    parser.skip_white_spaces();
    {
        char tex_fname[32];

        parser.get_next_word(tex_fname);
        parser.skip_white_spaces();
        if (m_texture_type == 0) {
            m_tex_id = texture_mgr.load_texture(tex_fname, 0x40000001, false, NULL);
        } else {
            m_tex_id = 0;
        }
    }

    parser.skip_word("intensity");
    parser.skip_white_spaces();
    parser.skip_separator('=');
    parser.skip_white_spaces();
    m_intensity_wave.deserialise(parser);

    parser.skip_word("alpha");
    parser.skip_white_spaces();
    parser.skip_separator('=');
    parser.skip_white_spaces();
    m_alpha_wave.deserialise(parser);

    parser.skip_word("transform");
    parser.skip_white_spaces();
    parser.skip_separator('=');
    parser.skip_white_spaces();
    m_transform.deserialise(parser);

    parser.skip_white_spaces();
    parser.skip_separator(')');
    parser.skip_white_spaces();
}

/*
================
Shader::init
================
*/
void Shader::init(ulong num_layers)
{
    m_timestamp = 0xFFFFFFFF;
    m_num_layers = num_layers;
    m_layers_p = new ShaderLayer[num_layers];

    for (int i = 0; i < m_num_layers; i++) {
        m_layers_p[i].init(this);
    }
}

/*
================
Shader::compile

Prepares the layers after they were read or changed
================
*/
void Shader::compile()
{
    for (int i = 0; i < m_num_layers; i++) {
        m_layers_p[i].m_flags &= ~1;
        m_layers_p[i].compile();
    }
}

/*
================
Shader::set_first

Begins to draw with this shader: moves it on once in a game loop, and sets the first pass. flags says what the mesh has: 1 normals, 2 colours
================
*/
void Shader::set_first(ulong base_texid, Vec2 *base_texcoords_p, ulong lm_texid, Vec2 *lm_texcoords_p, ulong flags)
{
    if (m_timestamp != app_timer.get_num_gameloops()) {
        animate(app_timer.get_total_time());
        m_timestamp = app_timer.get_num_gameloops();
    }

    m_base_texid = base_texid;
    m_base_texcoords_p = base_texcoords_p;
    m_lm_texid = lm_texid;

    if (flags & 1) {
        m_has_normals = 1;
    } else {
        m_has_normals = 0;
    }

    if (flags & 2) {
        m_has_colours = 1;
    } else {
        m_has_colours = 0;
    }

    m_curr_layer = 0;
    m_curr_pass = 0;
    setup_pass(0);
}

/*
================
Shader::set_next

The next pass, false if there's none. The first bit of a layer's flags says that the layer is drawn together with the one after it
================
*/
bool Shader::set_next()
{
    if (m_layers_p[m_curr_layer].m_flags & 1) {
        m_curr_layer += 2;
    } else {
        m_curr_layer++;
    }

    m_curr_pass++;

    if (m_curr_layer >= m_num_layers) {
        return false;
    }

    setup_pass(m_curr_layer);
    return true;
}

/*
================
Shader::setup_pass
================
*/
void Shader::setup_pass(ulong start_layer)
{
    m_layers_p[start_layer].set(true);
}

/*
================
Shader::add_layer

Returns the number of the new layer, which is the last one
================
*/
ulong Shader::add_layer()
{
    ShaderLayer *old_layers_p = m_layers_p;

    m_num_layers++;
    m_layers_p = new ShaderLayer[m_num_layers];
    if (m_num_layers > 1) {
        memcpy(m_layers_p, old_layers_p, (m_num_layers - 1) * sizeof(ShaderLayer));
        delete [] old_layers_p;
    }

    m_layers_p[m_num_layers - 1].init(this);
    compile();

    return m_num_layers - 1;
}

/*
================
Shader::delete_layer

The last layer that is left isn't deleted but gets its first values again
================
*/
void Shader::delete_layer(ulong layer)
{
    ShaderLayer *old_layers_p;

    if (m_num_layers == 1) {
        m_layers_p[layer].init(this);
        return;
    }

    old_layers_p = m_layers_p;
    m_num_layers--;
    m_layers_p = new ShaderLayer[m_num_layers];

    for (int i = 0; i < m_num_layers; i++) {
        if (i < layer) {
            m_layers_p[i] = old_layers_p[i];
        } else {
            m_layers_p[i] = old_layers_p[i + 1];
        }
    }

    compile();
    delete [] old_layers_p;
}

/*
================
Shader::swap_adjacent_layers
================
*/
void Shader::swap_adjacent_layers(ulong lower_layer)
{
    if (lower_layer >= m_num_layers - 1) {
        return;
    }

    ShaderLayer temp;

    temp = m_layers_p[lower_layer];
    m_layers_p[lower_layer] = m_layers_p[lower_layer + 1];
    m_layers_p[lower_layer + 1] = temp;

    compile();
}

/*
================
Shader::name
================
*/
void Shader::name(const char *filename_p)
{
    strcpy(m_filename, filename_p);
}

/*
================
Shader::name_from_texture

The shader of a texture has its name, in capitals and with ".SHD" behind it
================
*/
void Shader::name_from_texture(const char *tex_filename_p)
{
    char shader_name[256];

    strcpy(shader_name, tex_filename_p);
    strupr(shader_name);
    strcat(shader_name, ".SHD");

    name(shader_name);
}

/*
================
Shader::serialise

Writes the shader and its layers as text, indented by as many tabs
================
*/
void Shader::serialise(FILE *file_p, int indent)
{
    compile();

    char tabbage[17] = "\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t";
    tabbage[indent] = '\0';

    fprintf(file_p, "Shader (");
    fprintf(file_p, "\n%s\tnum_layers=%i", tabbage, m_num_layers);
    for (int i = 0; i < m_num_layers; i++) {
        fprintf(file_p, "\n%s\tlayer=", tabbage);
        m_layers_p[i].serialise(file_p, indent + 1);
    }
    fprintf(file_p, "\n%s)\n", tabbage);
}

/*
================
Shader::serialise
================
*/
void Shader::serialise(char *filename_p)
{
    FILE *file_p = fopen(filename_p, "wt");

    serialise(file_p, 0);
    fclose(file_p);
}

/*
================
Shader::serialise

Into the file that has the shader's name
================
*/
void Shader::serialise()
{
    serialise(m_filename);
}

/*
================
Shader::deserialise

Reads what serialise wrote
================
*/
void Shader::deserialise(FILE *file_p)
{
    fscanf(file_p, " Shader ( ");
    fscanf(file_p, " num_layers = %i ", &m_num_layers);

    m_layers_p = new ShaderLayer[m_num_layers];

    for (int i = 0; i < m_num_layers; i++) {
        fscanf(file_p, " layer = ");
        m_layers_p[i].deserialise(file_p);
        m_layers_p[i].m_parent_p = this;
    }

    fscanf(file_p, " ) ");

    compile();
}

/*
================
Shader::buffer_deserialise

The same from a text in memory
================
*/
void Shader::buffer_deserialise(char *buffer_p)
{
    BaseParser parser;

    parser.init(buffer_p, strlen(buffer_p), 0);

    parser.skip_word("Shader");
    parser.skip_white_spaces();

    parser.skip_separator('(');
    parser.skip_white_spaces();

    parser.skip_word("num_layers");
    parser.skip_white_spaces();

    parser.skip_separator('=');
    parser.skip_white_spaces();

    parser.get_next_int(m_num_layers);
    parser.skip_white_spaces();

    m_layers_p = new ShaderLayer[m_num_layers];

    for (int i = 0; i < m_num_layers; i++) {
        parser.skip_white_spaces();
        parser.skip_word("layer");
        parser.skip_white_spaces();
        parser.skip_separator('=');
        parser.skip_white_spaces();

        m_layers_p[i].deserialise(parser);
        m_layers_p[i].m_parent_p = this;
    }

    parser.skip_white_spaces();
    parser.skip_separator(')');
    parser.skip_white_spaces();

    compile();

    parser.destroy();
}

/*
================
Shader::deserialise

The same from a file of that name, which is loaded in one piece
================
*/
void Shader::deserialise(char *filename_p)
{
    int file_handle;
    char *big_buffer_p;

    file_handle = file_mgr.open_file(filename_p, FM_READ_ONLY);

    const int size = file_mgr.get_file_size(file_handle);    // our name
    big_buffer_p = (char *) dbg_malloc(0, size + 1, 1203, __FILE__, NULL);
    file_mgr.read_file(file_handle, big_buffer_p, size);
    file_mgr.close_file(file_handle);

    big_buffer_p[size] = '\0';

    buffer_deserialise(big_buffer_p);
    dbg_free(big_buffer_p);
    name(filename_p);
}

/*
================
Shader::animate_for_this_game_loop

Goes through all passes without drawing: that makes each layer's matrix for this game loop
================
*/
void Shader::animate_for_this_game_loop()
{
    set_first(0, NULL, 0, NULL, 0);
    while (set_next()) {
    }
}

/*
================
Shader::animate
================
*/
void Shader::animate(float t)
{
    for (int i = 0; i < m_num_layers; i++) {
        m_layers_p[i].animate(t);
    }
}

/*
================
shader_exists

Is there a shader for this texture? See name_from_texture
================
*/
bool shader_exists(char *tga_name_p)
{
    char shader_name[256];
    int shader_file;

    strcpy(shader_name, tga_name_p);
    strupr(shader_name);
    strcat(shader_name, ".SHD");

    shader_file = file_mgr.open_file(shader_name, FM_READ_ONLY);
    if (shader_file < 0) {
        return false;
    }

    file_mgr.close_file(shader_file);
    return true;
}

/*
================
init_shaders

Does nothing
================
*/
void init_shaders()
{
}
