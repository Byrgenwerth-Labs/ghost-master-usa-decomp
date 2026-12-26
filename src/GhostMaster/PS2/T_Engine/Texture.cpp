// Texture.cpp -- a picture in the memory of the main processor, on its way to the graphics chip: makes smaller versions of it (mipmaps), works out
// the chip's registers for it, and sends it there

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Texture.h"
#include "BaseTexture.h"
#include "Vector.h"
#include "logging.h"

// indexed by tex_pixel_mode_e: how the graphics chip calls it, and the least width of a texture that isn't static
int gs_modes[6] = { 0, SCE_GS_PSMT4, SCE_GS_PSMT8, SCE_GS_PSMCT16, SCE_GS_PSMCT24, SCE_GS_PSMCT32 };
int gs_mode_min_width[6] = { 0, 256, 128, 0, 0, 0 };

gs_tex1_reg_s mip_tex1_list[4];

/*
================
Texture::init

Marks the texture static if asked, works out its graphics chip registers, and turns the file's offsets for pixel and palette data into pointers
================
*/
bool Texture::init(u_int gs_address, bool is_static_texture)
{
    m_mip_data_p = NULL;
    if (is_static_texture) {
        m_flags |= 4;
    }

    setup_gs_registers(gs_address, "Poo");

    if (!(m_flags & 8)) {
        m_texture_data_p = (ubyte *) (this + 1);
        m_palette_data_p = m_texture_data_p + (ulong) m_palette_data_p;
    }

    return true;
}

/*
================
blend_32bit

Averages four 32-bit colours channel by channel
================
*/
ulong blend_32bit(ulong c1, ulong c2, ulong c3, ulong c4)
{
    ulong a = ((c1 >> 24) + (c2 >> 24) + (c3 >> 24) + (c4 >> 24)) >> 2;
    ulong r = (((c1 >> 16) & 0xFF) + ((c2 >> 16) & 0xFF) + ((c3 >> 16) & 0xFF) + ((c4 >> 16) & 0xFF)) >> 2;
    ulong g = (((c1 >> 8) & 0xFF) + ((c2 >> 8) & 0xFF) + ((c3 >> 8) & 0xFF) + ((c4 >> 8) & 0xFF)) >> 2;
    ulong b = ((c1 & 0xFF) + (c2 & 0xFF) + (c3 & 0xFF) + (c4 & 0xFF)) >> 2;

    if (a > 255) {
        a = 255;
    }
    if (r > 255) {
        r = 255;
    }
    if (g > 255) {
        g = 255;
    }
    if (b > 255) {
        b = 255;
    }

    return (a << 24) | (r << 16) | (g << 8) | b;
}

/*
================
find_pixel

Looks for a colour in the first max_clut_size colours of a table, as far as they are used. Returns the place of the one that is most like it. If none is
like it, the colour itself should get a free place
================
*/
long find_pixel(ulong *clut_p, uword *clut_used_tab, long max_clut_size, long &clut_size, ulong colour)
{
    long closest_i = 0;
    float min_dist = 100000.0f;
    Vec4 float_col((colour >> 24) & 0xFF, (colour >> 16) & 0xFF, (colour >> 8) & 0xFF, colour & 0xFF);
    int last_free = -1;
    long i;
    float dist_max;

    for (i = 0; i < max_clut_size; i++) {
        if (!clut_used_tab[i]) {
            last_free = -1;    // BUG: i was meant, so a free place is never found
        } else {
            ulong colour2 = clut_p[i];

            if (colour2 == colour) {
                return i;
            }

            Vec4 float_col2((colour2 >> 24) & 0xFF, (colour2 >> 16) & 0xFF, (colour2 >> 8) & 0xFF, colour2 & 0xFF);

            float_col2 -= float_col;
            dist_max = sqrtf(float_col2.x * float_col2.x + float_col2.y * float_col2.y + float_col2.z * float_col2.z + float_col2.w * float_col2.w);
            if (dist_max < min_dist) {
                min_dist = dist_max;
                closest_i = i;
            }
        }
    }

    if (max_clut_size == 16) {
        dist_max = 20.0f;
    } else {
        dist_max = 15.0f;
    }

    if (min_dist > dist_max && last_free != -1) {
        closest_i = last_free;
        clut_p[closest_i] = colour;
        clut_used_tab[closest_i]++;
        clut_size++;
    }
    return closest_i;
}

/*
================
add_intensity_weighting

Darkens a 32-bit pixel according to its brightness and mipmap level while keeping its alpha channel
================
*/
ulong add_intensity_weighting(ulong pixel, long level)
{
    float r = (float) ((pixel >> 16) & 0xFF);
    float g = (float) ((pixel >> 8) & 0xFF);
    float b = (float) (pixel & 0xFF);
    float i;
    float i2;

    i = (r + g + b) * (1.0f / 3.0f);
    i /= 255.0f;

    if (i > 1.0f) {
        i = 1.0f;
    }

    i2 = i - 0.75f;
    if (i2 < 0.0f) {
        i2 = 0.0f;
    }

    i2 = (float) pow(i2, (float) (level + 1));
    i2 += 0.75f;

    if (i2 > 1.0f) {
        i2 = 1.0f;
    }

    r *= i2;
    g *= i2;
    b *= i2;

    if (r > 255.0f) {
        r = 255.0f;
    }
    if (g > 255.0f) {
        g = 255.0f;
    }
    if (b > 255.0f) {
        b = 255.0f;
    }

    return (pixel & 0xFF000000) | ((ulong) r << 16) | ((ulong) g << 8) | (ulong) b;
}

/*
================
half_texture_image

Makes a picture of half the width and half the height. Each new pixel is mixed from a pixel and the eight round it, and then becomes the colour of the
palette that is most like it. Only for pictures with 16 or 256 colours
================
*/
void half_texture_image(char *name_p, long level, Texture *texture_p, ubyte *dest_p, ubyte *source_p, long source_w, long source_h)
{
    switch (texture_p->get_pixel_mode()) {
    case TEXTURE_PIXEL_MODE_16:
    case TEXTURE_PIXEL_MODE_24:
    case TEXTURE_PIXEL_MODE_32:
        SHUT_DOWN("Write Me!\n", 303)
        // BUG: goes on as if the picture had 256 colours

    case TEXTURE_PIXEL_MODE_8: {
        u_int palette[256];
        ulong *clut_p;
        u_short col_used_table[256];
        long num_cols;
        u_int line1[512];
        u_int line2[512];
        u_int line3[512];
        ubyte *s_p;
        ubyte *d_p;

        // the graphics chip wants the second and the third row of eight colours exchanged
        memset(palette, 0, sizeof(palette));
        clut_p = (ulong *) texture_p->get_palette_data_p();
        for (long i = 0; i < 256; i++) {
            palette[i] = clut_p[((i & 0x8) << 1) | ((i & 0x10) >> 1) | (i & ~0x18)];
        }
        clut_p = palette;

        // BUG: counts the colours of the upper half only
        memset(col_used_table, 0, sizeof(col_used_table));
        for (long i = 0; i < source_w * source_h / 2; i++) {
            col_used_table[source_p[i]]++;
        }

        // leaves out the colours at the end that aren't used
        num_cols = 256;
        for (num_cols--; num_cols > 0; num_cols--) {
            if (col_used_table[num_cols]) {
                num_cols++;
                break;
            }
        }

        s_p = source_p;
        d_p = dest_p;

        ulong src_line_byte_offset = source_w;    // our name

        for (long c = 0; c < source_h >> 1; c++) {
            ulong *l1_p = line1;
            ulong *l2_p = line2;
            ulong *l3_p = line3;

            for (long i = 0; i < source_w; i++) {
                *l1_p++ = clut_p[s_p[i]];
                *l2_p++ = clut_p[s_p[i + src_line_byte_offset]];
                if (c != (source_h >> 1) - 1) {
                    *l3_p++ = clut_p[s_p[i + (src_line_byte_offset << 1)]];
                } else {
                    *l3_p++ = clut_p[s_p[i + src_line_byte_offset]];
                }
            }

            for (long i = 0; i < source_w; i += 2) {
                long i2 = i + 1;
                ulong pixel = line2[i2];

                pixel = blend_32bit(pixel, line1[i2 > 0 ? i2 - 1 : i2], line1[i2], line1[i2 == source_w - 1 ? source_w - 1 : i2 + 1]);
                pixel = blend_32bit(pixel, line2[i2 > 0 ? i2 - 1 : i2], line2[i2 == source_w - 1 ? source_w - 1 : i2 + 1],
                        line3[i2 > 0 ? i2 - 1 : i2]);
                pixel = blend_32bit(pixel, line3[i2], line3[i2 == source_w - 1 ? source_w - 1 : i2 + 1], pixel);

                *d_p++ = find_pixel(clut_p, col_used_table, 256, num_cols, pixel);
            }

            s_p += src_line_byte_offset << 1;
        }

        clut_p = (ulong *) texture_p->get_palette_data_p();
        for (long i = 0; i < 256; i++) {
            clut_p[((i & 0x8) << 1) | ((i & 0x10) >> 1) | (i & ~0x18)] = palette[i];
        }
        break;
    }

    case TEXTURE_PIXEL_MODE_4: {
        u_int palette[16];
        ulong *clut_p;
        u_short col_used_table[16];
        long num_cols;
        u_int line1[512];
        u_int line2[512];
        u_int line3[512];
        ubyte *s_p;
        ubyte *d_p;

        memset(palette, 0, sizeof(palette));
        clut_p = (ulong *) texture_p->get_palette_data_p();
        for (long i = 0; i < 16; i++) {
            palette[i] = clut_p[((i & 0x8) << 1) | ((i & 0x10) >> 1) | (i & ~0x18)];
        }
        clut_p = palette;

        memset(col_used_table, 0, sizeof(col_used_table));
        for (long i = 0; i < source_w * source_h / 2; i++) {
            col_used_table[source_p[i] & 0xF]++;
            col_used_table[source_p[i] >> 4]++;
        }

        num_cols = 16;
        for (num_cols--; num_cols > 0; num_cols--) {
            if (col_used_table[num_cols]) {
                num_cols++;
                break;
            }
        }

        s_p = source_p;
        d_p = dest_p;

        ulong src_line_byte_offset = source_w >> 1;

        for (long c = 0; c < source_h >> 1; c++) {
            ulong *l1_p = line1;
            ulong *l2_p = line2;
            ulong *l3_p = line3;
            ulong index;

            for (long i = 0; i < source_w >> 1; i++) {
                index = s_p[i];
                *l1_p++ = clut_p[index & 0xF];
                *l1_p++ = clut_p[index >> 4];

                index = s_p[i + src_line_byte_offset];
                *l2_p++ = clut_p[index & 0xF];
                *l2_p++ = clut_p[index >> 4];

                if (c != (source_h >> 1) - 1) {
                    index = s_p[i + (src_line_byte_offset << 1)];
                } else {
                    index = s_p[i + src_line_byte_offset];
                }
                *l3_p++ = clut_p[index & 0xF];
                *l3_p++ = clut_p[index >> 4];
            }

            for (long i = 0; i < source_w; i += 2) {
                long i2 = i + 1;
                ulong pixel = line2[i2];

                pixel = blend_32bit(pixel, line1[i2 > 0 ? i2 - 1 : i2], line1[i2], line1[i2 == source_w - 1 ? source_w - 1 : i2 + 1]);
                pixel = blend_32bit(pixel, line2[i2 > 0 ? i2 - 1 : i2], line2[i2 == source_w - 1 ? source_w - 1 : i2 + 1],
                        line3[i2 > 0 ? i2 - 1 : i2]);
                pixel = blend_32bit(pixel, line3[i2], line3[i2 == source_w - 1 ? source_w - 1 : i2 + 1], pixel);

                if (!(i & 2)) {
                    *d_p = find_pixel(clut_p, col_used_table, 16, num_cols, pixel);
                } else {
                    *d_p++ |= find_pixel(clut_p, col_used_table, 16, num_cols, pixel) << 4;
                }
            }

            s_p += src_line_byte_offset << 1;
        }

        clut_p = (ulong *) texture_p->get_palette_data_p();
        for (long i = 0; i < 16; i++) {
            clut_p[((i & 0x8) << 1) | ((i & 0x10) >> 1) | (i & ~0x18)] = palette[i];
        }
        break;
    }
    }
}

short mip_k_value = -100;
long num_mipmap_textures_loaded = 0;

/*
================
Texture::generate_mipmaps

Builds smaller versions of the texture down to 8x8 pixels, up to four levels in all, if they fit within the given byte limit.
Returns 1 on success and 0 otherwise
================
*/
lbool Texture::generate_mipmaps(char *name_p, long num_levels, long max_out_data_in_bytes)
{
    long sizes[8];
    long size;
    long new_data_size;
    long w;
    long h;
    long i;

    m_num_levels = 1;

    if (num_levels < 2) {
        return 0;
    }

    if (num_levels > 4) {
        num_levels = 4;
    }

    size = m_texture_size_in_bytes;
    new_data_size = 0;

    w = m_width;
    h = m_height;

    for (i = 0; i < num_levels; i++) {
        if (w < 8 || h < 8) {
            break;
        }

        sizes[i] = size;

        if (i) {
            new_data_size += size;
        }

        size >>= 2;
        w >>= 1;
        h >>= 1;
    }

    if (i >= 2) {
        ubyte *new_data_p;
        ubyte *sour_p;
        ubyte *dest_p;

        num_levels = i;
        if (new_data_size > max_out_data_in_bytes) {
            return 0;
        }

        new_data_p = (ubyte *) dbg_malloc(0, new_data_size, 585, __FILE__, "MIPMAP");
        if (!new_data_p) {
            return 0;
        }

        total_mipmap_memory += new_data_size;

        w = m_width;
        h = m_height;

        sour_p = m_texture_data_p;
        dest_p = new_data_p;

        for (i = 1; i < num_levels; i++) {
            half_texture_image(name_p, i, this, dest_p, sour_p, w, h);
            sour_p = dest_p;
            dest_p += sizes[i];
            w >>= 1;
            h >>= 1;
        }

        m_mip_data_p = new_data_p;

        m_tex1.lcm = 0;
        m_tex1.mxl = num_levels - 1;
        m_tex1.mmag = 1;
        m_tex1.mmin = 5;
        m_tex1.mtba = 0;
        m_tex1.k = mip_k_value;

        m_flags |= TEXDATA_MIPMAPS;
        m_num_levels = num_levels;

        num_mipmap_textures_loaded++;

        return 1;
    }

    return 0;
}

/*
================
Texture::destroy_mipmaps

Frees the texture's mipmap data if it has any
================
*/
void Texture::destroy_mipmaps()
{
    if ((m_flags & TEXDATA_MIPMAPS) && m_mip_data_p) {
        dbg_free(m_mip_data_p);
        m_mip_data_p = NULL;
        m_flags &= ~TEXDATA_MIPMAPS;
        num_mipmap_textures_loaded--;
    }
}

/*
================
Texture::destroy

Frees the texture's mipmaps and, unless told not to, the texture itself
================
*/
void Texture::destroy(lbool no_free_tex_data)
{
    destroy_mipmaps();

    if (!no_free_tex_data) {
        dbg_free(this);
    }
}

/*
================
Texture::get_size_pow2

Returns the base-2 logarithm of a texture width or height from 8 to 1024, or stops the game on any other value. BUG: returns 2 for 8 instead of 3
================
*/
int Texture::get_size_pow2(int size)
{
    switch (size) {
    case 8:
        return 2;
    case 16:
        return 4;
    case 32:
        return 5;
    case 64:
        return 6;
    case 128:
        return 7;
    case 256:
        return 8;
    case 512:
        return 9;
    case 1024:
        return 10;
    default:
        shut_down_game("Illegal Texture Size");
        break;
    }
}

/*
================
Texture::setup_gs_registers

Works out the graphics chip's registers for this texture, which will stand at gs_address, and how much of the chip's memory it takes. Returns the number
of pages of 8 kilobytes, with the one for the colours
================
*/
int Texture::setup_gs_registers(u_int gs_address, char *filename_p)
{
    if (test_flag(4)) {
        m_dest_buffer_width = m_width;
    } else {
        if (m_width < gs_mode_min_width[m_pixel_mode]) {
            m_dest_buffer_width = gs_mode_min_width[m_pixel_mode];
        } else {
            m_dest_buffer_width = m_width;
        }
    }

    m_tex1.lcm = 0;
    m_tex1.mxl = 0;
    m_tex1.mmag = 1;
    m_tex1.mmin = 1;
    m_tex1.mtba = 0;
    m_tex1.l = 0;
    m_tex1.k = 0;

    m_tex0.tbp0 = gs_address;
    m_tex0.tbw = m_dest_buffer_width / 64;
    m_tex0.psm = gs_modes[m_pixel_mode];

    if (m_tex0.tbw == 0) {
        m_tex0.tbw = 1;
    }

    if (m_flags & TEXDATA_FRAME_BUFFER) {
        m_tex0.tw = get_size_pow2(1024);
        m_tex0.th = get_size_pow2(512);
    } else {
        m_tex0.tw = get_size_pow2(m_width);
        m_tex0.th = get_size_pow2(m_height);
    }

    m_tex0.tfx = 0;
    m_tex0.cpsm = 0;
    m_tex0.csm = 0;
    m_tex0.csa = 0;
    m_tex0.cld = 1;
    m_tex0.tcc = 0;

    m_clut_size = 0;
    switch (m_tex0.psm) {
    case SCE_GS_PSMT8:
    case SCE_GS_PSMT4:
        m_clut_size = 256 * 4;
        break;
    }

    m_texture_memory_size_in_bytes = m_dest_buffer_width * m_height;
    switch (m_pixel_mode) {
    case TEXTURE_PIXEL_MODE_32:
    case TEXTURE_PIXEL_MODE_24:
        m_texture_memory_size_in_bytes <<= 2;
        break;
    case TEXTURE_PIXEL_MODE_16:
        m_texture_memory_size_in_bytes <<= 1;
        break;
    case TEXTURE_PIXEL_MODE_8:
        break;
    case TEXTURE_PIXEL_MODE_4:
        m_texture_memory_size_in_bytes >>= 1;
        break;
    }

    m_page_offset = m_texture_memory_size_in_bytes >> 13;
    if (m_page_offset == 0) {
        m_page_offset = 1;
    }

    m_pages_used = m_page_offset;
    if (m_clut_size) {
        m_tex0.cbp = m_tex0.tbp0 + m_page_offset * 32;
        m_pages_used++;
    }
    return m_pages_used;
}

/*
================
Texture::send_to_gs_memory

Points the texture's registers at texAddr in graphics memory and uploads its palette and, when do_upload is set, its pixels
================
*/
void Texture::send_to_gs_memory(u_int texAddr, lbool do_upload)
{
    sceGsLoadImage pTex;

    m_tex0.tbp0 = texAddr;
    m_tex0.cbp = m_tex0.tbp0 + m_page_offset * 32;

    if (m_clut_size) {
        sceGsSetDefLoadImage(&pTex, m_tex0.cbp & 0x3FFF, 1, m_tex0.cpsm, 0, 0, 16, 16);
        FlushCache(0);
        sceGsExecLoadImage(&pTex, (u_long128 *) get_palette_data_p());
        sceGsSyncPath(0, 0);
    }

    sceGsSetDefLoadImage(&pTex, m_tex0.tbp0 & 0x3FFF, m_tex0.tbw, m_tex0.psm, 0, 0, get_width(), get_height());
    FlushCache(0);

    if (do_upload) {
        sceGsExecLoadImage(&pTex, (u_long128 *) get_texture_data_p());
        sceGsSyncPath(0, 0);
    }
}
