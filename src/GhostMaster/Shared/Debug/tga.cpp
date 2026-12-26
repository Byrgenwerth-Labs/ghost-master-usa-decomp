// tga.cpp -- pictures in Targa files: reading and writing them

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "logging.h"

// The lengths of the structures in the file. The compiler's sizes are larger
#define TGA_EXTENSIONS_SIZE 495    // our name
#define TGA_FOOTER_SIZE 26    // our name

// our name: the original has each exchange on one line, with a block of its own
#define SWAP(a, b) { ubyte temp = a; a = b; b = temp; }

/*
================
flip_vertical_scanline

Turns one column of the picture upside down
================
*/
void flip_vertical_scanline(ubyte *pixel_p, slong width, slong height)
{
    ubyte *p1_p = pixel_p;
    ubyte *p2_p = pixel_p + (width * (height - 1) * 4);

    while (p1_p < p2_p) {
        SWAP(p1_p[0], p2_p[0])
        SWAP(p1_p[1], p2_p[1])
        SWAP(p1_p[2], p2_p[2])
        SWAP(p1_p[3], p2_p[3])

        p1_p += width * 4;
        p2_p -= width * 4;
    }
}

/*
================
flip_horizontal_scanline

Mirrors one row of the picture
================
*/
void flip_horizontal_scanline(ubyte *pixel_p, slong width)
{
    ubyte *p1_p = pixel_p;
    ubyte *p2_p = pixel_p + ((width - 1) * 4);

    while (p1_p < p2_p) {
        SWAP(p1_p[0], p2_p[0])
        SWAP(p1_p[1], p2_p[1])
        SWAP(p1_p[2], p2_p[2])
        SWAP(p1_p[3], p2_p[3])

        p1_p += 4;
        p2_p -= 4;
    }
}

/*
================
flip_image_vertical
================
*/
void flip_image_vertical(ubyte *buffer_p, slong width, slong height)
{
    slong num_lines = width;

    while (num_lines) {
        flip_vertical_scanline(buffer_p, width, height);
        buffer_p += 4;
        num_lines--;
    }
}

/*
================
flip_image_horizontal
================
*/
void flip_image_horizontal(ubyte *buffer_p, slong width, slong height)
{
    slong num_lines = height;

    while (num_lines) {
        flip_horizontal_scanline(buffer_p, width);
        // BUG: a row is width * 4 bytes long
        buffer_p += height * 4;
        num_lines--;
    }
}

/*
================
convert_24bit_tga_to_32bit

The file has blue first, the graphics chip red
================
*/
void convert_24bit_tga_to_32bit(ubyte *out_p, ubyte *in_p, slong width, slong height)
{
    slong num_pixels = width * height;

    while (num_pixels) {
        *out_p++ = in_p[2];
        *out_p++ = in_p[1];
        *out_p++ = in_p[0];
        in_p += 3;
        *out_p++ = 0xFF;
        num_pixels--;
    }
}

/*
================
convert_32bit_tga_to_32bit
================
*/
void convert_32bit_tga_to_32bit(ubyte *out_p, ubyte *in_p, slong width, slong height)
{
    slong num_pixels = width * height;

    while (num_pixels) {
        *out_p++ = in_p[2];
        *out_p++ = in_p[1];
        *out_p++ = in_p[0];
        *out_p++ = in_p[3];
        in_p += 4;
        num_pixels--;
    }
}

/*
================
decode_tga_rle

Unpacks a picture. The highest bit of a control byte says whether one pixel is repeated or that many pixels follow
================
*/
void decode_tga_rle(ubyte *in_p, ubyte *out_p, slong num_pixels, slong bytes_per_pixel)
{
    slong run_count;
    ubyte control_byte;
    slong n;

    while (num_pixels > 0) {
        control_byte = *in_p++;

        if (control_byte & 0x80) {
            run_count = (control_byte & 0x7F) + 1;
            num_pixels -= run_count;
            if (num_pixels < 0) {
                SHUT_DOWN("Bogosity", 221)
            }

            while (run_count) {
                for (n = bytes_per_pixel - 1; n >= 0; n--) {
                    *out_p++ = in_p[n];
                }
                if (bytes_per_pixel == 3) {
                    *out_p++ = 0xFF;
                }
                run_count--;
            }
            in_p += bytes_per_pixel;
        } else {
            run_count = (control_byte & 0x7F) + 1;
            num_pixels -= run_count;
            if (num_pixels < 0) {
                SHUT_DOWN("Bogosity", 239)
            }

            while (run_count) {
                for (n = bytes_per_pixel - 1; n >= 0; n--) {
                    *out_p++ = in_p[n];
                }
                if (bytes_per_pixel == 3) {
                    *out_p++ = 0xFF;
                }
                in_p += bytes_per_pixel;
                run_count--;
            }
        }
    }
}

/*
================
parse_tga_data

Unpacks the contents of a file into a buffer of its own, four bytes for each pixel
================
*/
void parse_tga_data(ubyte *data_p, slong data_size, ubyte **buffer_pp, slong *width_p, slong *height_p)
{
    tga_header_s *header_p = (tga_header_s *) data_p;    // our name
    ubyte *image_info_p;
    ubyte *colourmap_p;
    slong colourmap_size;
    ubyte *image_data_p;

    // the result isn't used
    memcmp(((tga_footer_s *) (data_p + data_size - TGA_FOOTER_SIZE))->signature, "TRUEVISION-XFILE", 16);

    if (header_p->bpp != 24 && header_p->bpp != 32) {
        SHUT_DOWN("Sorry, only 24-bit and 32-bit TGAs supported.", 282)
    }

    switch (header_p->image_type) {
    case 0:
    case 1:
    case 3:
    case 9:
    case 11:
        SHUT_DOWN("Sorry, only 24-bit and 32-bit TGAs supported.", 293)
        break;
    }

    *width_p = header_p->width;
    *height_p = header_p->height;

    image_info_p = data_p + sizeof(tga_header_s);
    colourmap_p = image_info_p + header_p->id_length;
    colourmap_size = (header_p->colourmap_entry_size + 7) / 8 * (header_p->num_colourmap_entries[0] + (header_p->num_colourmap_entries[1] << 8));
    image_data_p = colourmap_p + colourmap_size;

    dbg_allocate_memory_func((void **) buffer_pp, 4 * header_p->width * header_p->height, __FILE__, 308);

    if (header_p->image_type & 8) {
        decode_tga_rle(image_data_p, *buffer_pp, header_p->width * header_p->height, header_p->bpp / 8);
    } else {
        if (header_p->bpp == 32) {
            convert_32bit_tga_to_32bit(*buffer_pp, image_data_p, header_p->width, header_p->height);
        } else {
            convert_24bit_tga_to_32bit(*buffer_pp, image_data_p, header_p->width, header_p->height);
        }
    }

    // where the first pixel stands: 0x10 right, 0x20 at the top
    if (header_p->extra_stuff & 0x10) {
        flip_image_horizontal(*buffer_pp, header_p->width, header_p->height);
    }
    if (!(header_p->extra_stuff & 0x20)) {
        flip_image_vertical(*buffer_pp, header_p->width, header_p->height);
    }
}

/*
================
load_tga

Was to load a file and unpack it into a buffer of its own
================
*/
void load_tga(char *filename_p, ubyte **buffer_pp, slong *width_p, slong *height_p)
{
    ulong file_size;
    void *data_p;

    // BUG: nothing loads the file: data_p and file_size have no values
    parse_tga_data((ubyte *) data_p, file_size, buffer_pp, width_p, height_p);
    dbg_free_memory_func(&data_p);
}

/*
================
save_tga
================
*/
void save_tga(char *filename_p, ubyte *image_p, slong width, slong height)
{
    tga_header_s header;
    tga_extensions_s extensions;
    tga_footer_s footer;
    int file_handle;
    ubyte *converted_image_p;

    header.id_length = 0;
    header.colourmap_type = 0;
    header.image_type = 2;    // colours without a table, not packed

    header.first_colourmap_index[0] = 0;
    header.first_colourmap_index[1] = 0;
    header.num_colourmap_entries[0] = 0;
    header.num_colourmap_entries[1] = 0;
    header.colourmap_entry_size = 0;

    header.x_origin = 0;
    header.y_origin = 0;
    header.width = width;
    header.height = height;
    header.bpp = 32;
    header.extra_stuff = 0x2F;

    memset(&extensions, 0, sizeof(extensions));

    extensions.extension_size = TGA_EXTENSIONS_SIZE;
    strncpy((char *) extensions.author, "Spiral House", 40);
    strcpy((char *) extensions.job_name, "ArkanSaga");
    strncpy((char *) extensions.software_name, "ArkanSaga", 40);
    extensions.software_version[0] = 1;
    extensions.software_version[1] = 0;
    extensions.software_version[2] = ' ';
    extensions.alpha_type = 3;

    footer.extension_offset = width * height * 4 + sizeof(tga_header_s);
    strcpy(footer.signature, "TRUEVISION-XFILE.");
    footer.directory_offset = 0;

    file_handle = file_mgr.open_file(filename_p, FM_CREATE_AND_READ_WRITE);

    if (file_handle < 0) {
        SHUT_DOWN_WITH(494, "Couldn't create file %s to save tga", filename_p)
    }

    if (file_mgr.write_file(file_handle, &header, sizeof(tga_header_s)) != sizeof(tga_header_s)) {
        SHUT_DOWN_WITH(499, "Couldn't write TGA header to file %s", filename_p)
    }

    converted_image_p = (ubyte *) dbg_malloc(0, width * height * 4, 503, __FILE__, NULL);
    convert_32bit_tga_to_32bit(converted_image_p, image_p, width, height);

    if (file_mgr.write_file(file_handle, converted_image_p, width * height * 4) != width * height * 4) {
        SHUT_DOWN_WITH(508, "Couldn't write TGA image to file %s", filename_p)
    }

    dbg_free(converted_image_p);

    if (file_mgr.write_file(file_handle, &extensions, TGA_EXTENSIONS_SIZE) != TGA_EXTENSIONS_SIZE) {
        SHUT_DOWN_WITH(515, "Couldn't write TGA info to file %s", filename_p)
    }

    if (file_mgr.write_file(file_handle, &footer, TGA_FOOTER_SIZE) != TGA_FOOTER_SIZE) {
        SHUT_DOWN_WITH(519, "Couldn't write TGA footer to file %s", filename_p)
    }

    file_mgr.close_file(file_handle);
}

/*
================
fix_image_for_overbrighting

Does nothing on the PS2
================
*/
void fix_image_for_overbrighting(ubyte *image_p, slong width, slong height)
{
}
