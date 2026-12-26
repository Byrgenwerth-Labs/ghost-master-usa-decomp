// ParseDma.cpp -- finds the vertices of a mesh in the packets with which it's sent to vector unit 1: verts, normals, picture coordinates and colours

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "logging.h"

// The manual's names. What a DMA tag says about the place of its data and of the next tag
#define DMA_ID_REFE 0    // our name
#define DMA_ID_CNT 1    // our name
#define DMA_ID_REF 3    // our name
#define DMA_ID_REFS 4    // our name
#define DMA_ID_RET 6    // our name

// Commands for the way to the vector unit. An unpack has the format of its data in the lowest four bits
#define VIF_MSCALF 0x15    // our name
#define VIF_MSCNT 0x17    // our name
#define VIF_UNPACK 0x60    // our name
#define UNPACK_V2_16 5    // our name
#define UNPACK_V2_8 6    // our name
#define UNPACK_V3_16 9    // our name
#define UNPACK_V3_8 10    // our name
#define UNPACK_V4_32 12    // our name

/*
================
parse_dma_s::skip_nops
================
*/
void parse_dma_s::skip_nops()
{
    while (dma_pos_p < dma_end_p && dma_pos_p->cmd == 0) {
        dma_pos_p++;
    }
}

/*
================
parse_dma_s::start_tag

Begins with the commands behind the next DMA tag. Returns NULL if that isn't one of the kind that is asked for
================
*/
source_chain_dma_tag_s *parse_dma_s::start_tag(ulong dma_id)
{
    current_tag_p = (source_chain_dma_tag_s *) dma_base_p;

    if (current_tag_p->id != dma_id) {
        current_tag_p = NULL;
        return NULL;
    }

    dma_pos_p = (vif_code_s *) dma_base_p;

    // a tag that only refers to its data has two commands in itself
    if (dma_id == DMA_ID_REF || dma_id == DMA_ID_REFS || dma_id == DMA_ID_REFE) {
        dma_ulong_size = 2;
    } else {
        dma_ulong_size = current_tag_p->qwc * 4;
    }

    dma_end_p = dma_pos_p + dma_ulong_size + 2;
    dma_pos_p += 2;
    return current_tag_p;
}

/*
================
parse_dma_s::end_tag

The next tag stands at the next multiple of 16
================
*/
void parse_dma_s::end_tag()
{
    dma_base_p = (ulong *) ((int) (dma_pos_p + 3) & ~0xC);
    dma_pos_p = dma_end_p = NULL;
    current_tag_p = NULL;
}

/*
================
get_vert_info_from_dma_start

Points the handle to a mesh's packets. After that each call of get_vert_info_from_object_dma finds one strip
================
*/
void get_vert_info_from_dma_start(parse_dma_s &handle, void *dma_p, lbool skinned)
{
    handle.verts_p = NULL;
    handle.normals_p = NULL;
    handle.uvs_p = NULL;
    handle.colours_p = NULL;
    handle.dma_base_p = (ulong *) ((ulong) dma_p & 0x0FFFFFFF);
    handle.num_verts = 0;
    handle.skinned = skinned;

    handle.header_p = NULL;

    handle.dma_pos_p = (vif_code_s *) handle.dma_base_p;
    handle.dma_end_p = NULL;

    handle.current_tag_p = NULL;

    handle.skin_mat_pal_size = 0;
    handle.skin_mat_pal_p = NULL;

    if (skinned) {
        handle.start_tag(DMA_ID_CNT);
    } else {
        handle.start_tag(DMA_ID_RET);
    }

    handle.skip_nops();
}

/*
================
skip_cmd

Goes behind the next command, if it's this one
================
*/
lbool skip_cmd(parse_dma_s &handle, int cmd)
{
    if (handle.dma_pos_p->cmd != cmd) {
        return 0;
    }
    handle.dma_pos_p++;
    return 1;
}

/*
================
find_next_unpack
================
*/
lbool find_next_unpack(parse_dma_s &handle)
{
    handle.skip_nops();

    while (handle.dma_pos_p < handle.dma_end_p) {
        if ((handle.dma_pos_p->cmd & VIF_UNPACK) == VIF_UNPACK) {
            return 1;
        }

        handle.dma_pos_p++;
    }
    return 0;
}

/*
================
dma_error
================
*/
void dma_error(char *string_p)
{
    char error[512];

    sprintf(error, "Parse Dma Error: %s", string_p);

    SHUT_DOWN(error, 246)
}

/*
================
get_vert_info_from_object_dma

Finds the next strip of a mesh: where its vertices, normals, picture coordinates and colours are, and how many. Returns 0 behind the last one.
A skinned mesh has the numbers of its bones as well, and a tag for each of their matrices
================
*/
lbool get_vert_info_from_object_dma(parse_dma_s &handle)
{
    ulong unpack_mode;
    int qwc;

    handle.verts_p = NULL;
    handle.normals_p = NULL;
    handle.uvs_p = NULL;
    handle.colours_p = NULL;
    handle.num_verts = 0;

    handle.skin_mat_pal_size = 0;
    handle.skin_mat_pal_p = NULL;

    handle.skip_nops();

    if (!find_next_unpack(handle)) {
        return 0;
    }

    unpack_mode = handle.dma_pos_p->cmd & 0xF;
    qwc = handle.dma_pos_p->num;
    handle.header_p = (ulong *) (handle.dma_pos_p + 1);

    // two quadwords in front of the vertices
    if (unpack_mode == UNPACK_V4_32) {
        handle.verts_p = (Vec4 *) (handle.dma_pos_p + 9);
        handle.num_verts = qwc - 2;
        handle.dma_pos_p += qwc * 4 + 1;
    } else {
        dma_error("Didn't Find 'V4_32'");
    }

    if (handle.skinned) {
        int ul_size;

        if (!find_next_unpack(handle)) {
            dma_error("Didn't Find Skin Matrix Indeces Unpack");
        }

        unpack_mode = handle.dma_pos_p->cmd & 0xF;
        qwc = handle.dma_pos_p->num;
        if (unpack_mode != UNPACK_V2_8) {
            dma_error("Didn't Find 'V2_8'");
        }

        const int byte_size = qwc * 2;    // our name
        ul_size = byte_size / 4 + 1;
        handle.dma_pos_p += ul_size;
        if (byte_size & 3) {
            handle.dma_pos_p++;
        }

        handle.end_tag();

        // the matrices
        while (handle.start_tag(DMA_ID_REF)) {
            if (handle.skin_mat_pal_size == 0) {
                handle.skin_mat_pal_p = (ulong *) handle.current_tag_p;
            }
            handle.skin_mat_pal_size++;
            handle.end_tag();
        }

        handle.start_tag(DMA_ID_CNT);
        handle.skip_nops();

        if (!skip_cmd(handle, VIF_MSCALF)) {
            dma_error("Missing MSCALF");
        }
        if (!skip_cmd(handle, VIF_MSCALF)) {
            dma_error("Missing MSCALF");
        }
    }

    if (!find_next_unpack(handle)) {
        dma_error("Didn't Find UV/Normal Unpack");
    }

    unpack_mode = handle.dma_pos_p->cmd & 0xF;
    qwc = handle.dma_pos_p->num;
    if (unpack_mode == UNPACK_V2_16) {
        int ul_size = qwc + 1;

        handle.uvs_p = (packed_uv_s *) (handle.dma_pos_p + 1);
        handle.dma_pos_p += ul_size;
    }

    if (find_next_unpack(handle)) {
        unpack_mode = handle.dma_pos_p->cmd & 0xF;
        qwc = handle.dma_pos_p->num;
        if (unpack_mode == UNPACK_V3_16) {
            int qw_size;
            int ul_size;

            handle.normals_p = (packed_normal_s *) (handle.dma_pos_p + 1);

            qw_size = qwc * 6;
            ul_size = qw_size / 4 + 1;
            handle.dma_pos_p += ul_size;
            if (qw_size & 3) {
                handle.dma_pos_p++;
            }
        } else {
            dma_error("Didn't Find 'V3_16'");
        }
    } else {
        dma_error("Didn't Find Normal Unpack");
    }

    if (find_next_unpack(handle)) {
        unpack_mode = handle.dma_pos_p->cmd & 0xF;
        qwc = handle.dma_pos_p->num;
        if (unpack_mode == UNPACK_V3_8) {
            int ul_size;

            handle.colours_p = (packed_colour_s *) (handle.dma_pos_p + 1);

            const int byte_size = qwc * 3;    // our name
            ul_size = byte_size / 4 + 1;
            handle.dma_pos_p += ul_size;
            if (byte_size & 3) {
                handle.dma_pos_p++;
            }
        } else {
            dma_error("Didn't Find 'V3_8'");
        }
    } else {
        dma_error("Didn't Find Colour Unpack");
    }

    handle.skip_nops();
    if (!skip_cmd(handle, VIF_MSCNT)) {
        dma_error("Missing MSCNT");
    }
    handle.skip_nops();

    return 1;
}
