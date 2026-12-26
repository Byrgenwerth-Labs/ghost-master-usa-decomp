// TextureMgr.cpp -- the textures of the PS2. Static ones stay in the graphics chip's memory. The others are sent there again in each frame, in turn
// to two buffers: while one is being drawn with, the next texture arrives in the other

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "DisplayMgr.h"
#include "RenderMgr.h"
#include "vif1.h"
#include "BaseTextureMgr.h"
#include "FileMgr.h"
#include "BaseDisplayMgr.h"
#include "TextureMgr.h"
#include "Texture.h"
#include "logging.h"

// How large the packets with the textures of a frame can get, and each of the two buffers
#define DMA_CHAIN_SIZE 0x24000    // our name
#define FIRST_DMA_CHAIN_SIZE 2048    // our name
#define DYNAMIC_BUFFER_SIZE 0x22000    // our name
#define DYNAMIC_BUFFER_PAGES 17    // our name
#define MAX_MIPMAP_TEXTURES 48    // our name

long fb_tex_ids[2] = { -1, -1 };
long fb_render_texture = -1;

/*
================
TextureMgr::init
================
*/
bool TextureMgr::init(lbool alloc_dyn_buffs)
{
    if (!BaseTextureMgr::init()) {
        return false;
    }

    m_dynamic_tex_buffer_address[0].actual_address = m_dynamic_tex_buffer_address[1].actual_address = m_dynamic_tex_buffer_address[0].block_address
            = m_dynamic_tex_buffer_address[1].block_address = 0;

    m_which_seq_fill = 0;
    m_which_vram_buff = 0;

    // addresses past the cache: 0x20000000
    m_dma_chain[0] = (QWdata *) ((u_int) dbg_malloc(64, DMA_CHAIN_SIZE, 117, __FILE__, "Tex-Mgr::dma1") & 0x0FFFFFFF | 0x20000000);
    m_dma_chain[1] = (QWdata *) ((u_int) dbg_malloc(64, DMA_CHAIN_SIZE, 119, __FILE__, "Tex-Mgr::dma2") & 0x0FFFFFFF | 0x20000000);

    m_first_dma_chain[0] = (QWdata *) ((u_int) dbg_malloc(64, FIRST_DMA_CHAIN_SIZE, 122, __FILE__, "Tex-Mgr::dma3") & 0x0FFFFFFF | 0x20000000);
    m_first_dma_chain[1] = (QWdata *) ((u_int) dbg_malloc(64, FIRST_DMA_CHAIN_SIZE, 124, __FILE__, "Tex-Mgr::dma4") & 0x0FFFFFFF | 0x20000000);

    m_first_texture = true;
    m_last_tex_upload_regs_p = NULL;
    m_last_texture_id = -1;

    if (alloc_dyn_buffs) {
        allocate_dynamic_buffers();
    }

    reset_texture_list();

    fb_tex_ids[0] = create_frame_buffer_texture(0);
    fb_tex_ids[1] = create_frame_buffer_texture(1);

    fb_render_texture = create_render_texture(256, 256, 0);

    return true;
}

/*
================
TextureMgr::allocate_dynamic_buffers
================
*/
void TextureMgr::allocate_dynamic_buffers()
{
    m_dynamic_tex_buffer_address[0].actual_address = (int) texture_heap.allocate("dynamic buf0", DYNAMIC_BUFFER_SIZE);
    m_dynamic_tex_buffer_address[1].actual_address = (int) texture_heap.allocate("dynamic buf1", DYNAMIC_BUFFER_SIZE);
    m_dynamic_tex_buffer_address[0].block_address = m_dynamic_tex_buffer_address[0].actual_address >> 8;
    m_dynamic_tex_buffer_address[1].block_address = m_dynamic_tex_buffer_address[1].actual_address >> 8;
}

/*
================
TextureMgr::free_dynamic_buffers
================
*/
void TextureMgr::free_dynamic_buffers()
{
    if (m_dynamic_tex_buffer_address[0].actual_address) {
        texture_heap.free((void *) m_dynamic_tex_buffer_address[0].actual_address);
    }
    if (m_dynamic_tex_buffer_address[1].actual_address) {
        texture_heap.free((void *) m_dynamic_tex_buffer_address[1].actual_address);
    }

    m_dynamic_tex_buffer_address[0].actual_address = m_dynamic_tex_buffer_address[1].actual_address = m_dynamic_tex_buffer_address[0].block_address
            = m_dynamic_tex_buffer_address[1].block_address = 0;
}

/*
================
TextureMgr::shutdown
================
*/
bool TextureMgr::shutdown()
{
    dbg_free(m_dma_chain[0]);
    dbg_free(m_dma_chain[1]);
    dbg_free(m_first_dma_chain[0]);
    dbg_free(m_first_dma_chain[1]);

    texture_heap.free((void *) m_dynamic_tex_buffer_address[0].actual_address);
    texture_heap.free((void *) m_dynamic_tex_buffer_address[1].actual_address);

    if (!BaseTextureMgr::shutdown()) {
        return false;
    }
    return true;
}

/*
================
TextureMgr::load_texture_into_slot

Takes over a texture that is in memory: makes its smaller versions if the scene wants them, and works out its registers. A static one is sent to
the graphics chip at once and then destroyed. A texture to draw into only gets its place there, and a frame buffer has one already
================
*/
ulong TextureMgr::load_texture_into_slot(char *filename_p, Texture *texture_p, ulong flags, ulong texture_id, lbool static_tex, char *root_name_p)
{
    long is_render_target = flags & TEXTURE_RENDER_TARGET;
    long is_frame_buffer = flags & (TEXTURE_FRAME_BUFFER_0 | TEXTURE_FRAME_BUFFER_1);
    long fb = -1;

    if (is_frame_buffer) {
        fb = flags & TEXTURE_FRAME_BUFFER_0 ? 0 : 1;
    }

    if (!is_render_target && !is_frame_buffer) {
        if (!root_name_p) {
            char *ext_p = strchr(filename_p, '.');
            if (ext_p) {
                strcpy(ext_p, ".TEX");
            }

            char new_filename[256];

            // BUG: root_name_p points to it after its block has ended
            sprintf(new_filename, "%s", filename_p);
            strupr(&new_filename[6]);
            root_name_p = strrchr(new_filename, '\\') + 1;
        }
    } else {
        root_name_p = filename_p;
    }

    texture_info_s *tex_p = &m_texture_table[texture_id];

    tex_p->handle.texture_p = texture_p;
    tex_p->handle.num_levels = 1;

    texture_p->init(m_dynamic_tex_buffer_address[m_which_vram_buff].block_address, static_tex != 0);

    int levels = needs_mipmaps(root_name_p);
    if (levels > 1) {
        if (texture_p->generate_mipmaps(root_name_p, levels, DYNAMIC_BUFFER_SIZE)) {
            tex_p->handle.num_levels = texture_p->get_num_levels();
        }
    }

    FlushCache(0);

    tex_p->handle.pages_used = texture_p->get_pages_used();
    tex_p->flags = flags;
    if (texture_p->test_flag(TEXDATA_ALPHA)) {
        tex_p->flags |= TEXTURE_WITH_ALPHA;
    }

    strcpy(tex_p->filename, root_name_p);
    tex_p->width = texture_p->get_width();
    tex_p->height = texture_p->get_height();

    if (!static_tex) {
        if (tex_p->handle.pages_used > DYNAMIC_BUFFER_PAGES) {
            SHUT_DOWN_WITH(326, "Texture '%s' too big for DYNAMIC VRAM buffer!\n", filename_p)
        }
    } else {
        ulong release_address = 0;
        ulong address;

        if (!is_render_target && !is_frame_buffer) {
            address = (ulong) texture_heap.allocate(root_name_p, display_mgr.tex_pages_to_bytes(tex_p->handle.pages_used));
        } else if (is_frame_buffer) {
            address = display_mgr.get_buffer_gs_base_pointer(fb) * 32;
        } else {
            // the chip can only draw to addresses that are multiples of 32 KB
            release_address = (ulong) texture_heap.allocate(root_name_p, display_mgr.tex_pages_to_bytes(tex_p->handle.pages_used) + 0x8000);
            address = release_address + 0x7FFF;
            address &= ~0x7FFF;
        }

        tex_p->handle.static_vram_address = address;

        if (is_frame_buffer) {
            texture_p->setup_gs_registers(address, tex_p->filename);
        } else {
            texture_p->send_to_gs_memory(address >> 8, 1);
        }

        tex_p->handle.GsTex0 = texture_p->get_tex0();
        tex_p->handle.GsTex1 = texture_p->get_tex1();

        if (!is_render_target && !is_frame_buffer) {
            texture_p->destroy(0);
            tex_p->handle.texture_p = NULL;
        } else {
            tex_p->handle.texture_p = (Texture *) release_address;
        }
    }

    return texture_id;
}

/*
================
TextureMgr::load_texture_into_slot

Loads the texture from its file first. The file has the extension .TEX, whatever the name says
================
*/
ulong TextureMgr::load_texture_into_slot(char *filename_p, ulong flags, ulong texture_id, lbool static_tex, Texture *return_texture_p)
{
    char new_filename[256];
    char original_filename[256];
    char *ext_p;
    Texture *texture_p;

    if (strlen(filename_p) > 256) {
        SHUT_DOWN("Tex path too long", 417)
    }

    strcpy(original_filename, filename_p);

    ext_p = strchr(filename_p, '.');
    if (ext_p) {
        *ext_p = 0;
    }

    sprintf(new_filename, "%s%s", filename_p, ".TEX");
    strupr(&new_filename[6]);

    texture_p = NULL;

    if (!file_mgr.load_file(new_filename, 0, (void **) &texture_p, NULL)) {
        return m_error_tex_id;
    }

    if (return_texture_p) {
        memcpy(return_texture_p, texture_p, sizeof(Texture));
    }

    return load_texture_into_slot(filename_p, texture_p, flags, texture_id, static_tex, new_filename);
}

/*
================
TextureMgr::free_the_texture
================
*/
bool TextureMgr::free_the_texture(int texture_id)
{
    Texture *texture_p = m_texture_table[texture_id].handle.texture_p;

    if (m_texture_table[texture_id].static_tex) {
        if (m_texture_table[texture_id].flags & TEXTURE_RENDER_TARGET) {
            // a texture to draw into has the address of its memory here
            texture_heap.free(texture_p);
        } else {
            texture_heap.free((void *) m_texture_table[texture_id].handle.static_vram_address);
        }
    } else {
        texture_p->destroy((m_texture_table[texture_id].flags & 8) != 0);
    }

    m_texture_table[texture_id].handle.texture_p = NULL;

    return true;
}

/*
================
TextureMgr::add_texture_to_dma_chain

Adds the packets that send a texture to the graphics chip: for each of its sizes, and for its colours, the registers and a reference to the data.
The last one of them ends the transfer
================
*/
void TextureMgr::add_texture_to_dma_chain(int tex_id)
{
    ps2_tex_table_entry_s &tex = m_texture_table[tex_id].handle;
    Texture *texture_p = tex.texture_p;
    long clutsize = texture_p->get_clut_size();
    long texsize = texture_p->get_size_in_bytes();
    ulong image_address_p = (ulong) texture_p->get_texture_data_p();

    texsize >>= 4;

    for (long i = 0; i < tex.num_levels; i++) {
        m_dma_chain_p->ul64[0] = 0x10000000 | 6;
        m_dma_chain_p->ul64[1] = 0;
        m_dma_chain_p++;

        m_last_tex_upload_regs_p = (sceGsLoadImage *) m_dma_chain_p;
        memcpy(m_dma_chain_p, &tex.tex_upload_regs[i], sizeof(sceGsLoadImage));
        m_dma_chain_p += 6;

        m_dma_chain_p->ui32[0] = 0x30000000 | texsize;
        m_dma_chain_p->ui32[1] = image_address_p;
        m_dma_chain_p->ul64[1] = 0;
        m_dma_chain_p++;

        if (i == 0) {
            image_address_p = (ulong) texture_p->get_mip_texture_data_p();
        } else {
            image_address_p += (ulong) texsize * 16;
        }
        texsize >>= 2;
    }

    if (clutsize) {
        m_dma_chain_p->ul64[0] = 0x10000000 | 6;
        m_dma_chain_p->ul64[1] = 0;
        m_dma_chain_p++;

        m_last_tex_upload_regs_p = (sceGsLoadImage *) m_dma_chain_p;
        memcpy(m_dma_chain_p, &tex.clut_upload_regs, sizeof(sceGsLoadImage));
        m_dma_chain_p += 6;

        m_dma_chain_p->ui32[0] = 0x30000000 | clutsize >> 4;
        m_dma_chain_p->ui32[1] = (ulong) texture_p->get_palette_data_p();
        m_dma_chain_p->ul64[1] = 0;
        m_dma_chain_p++;
    }

    m_last_tex_upload_regs_p->giftag1.EOP = 1;
}

/*
================
TextureMgr::set_tex_upload_regs

Works out the registers for a texture that will be sent to upload_addr, and those for drawing with it. The addresses count blocks of 256 bytes
================
*/
void TextureMgr::set_tex_upload_regs(ps2_tex_table_entry_s *tex_p, unsigned int upload_addr)
{
    Texture *texture_p = tex_p->texture_p;
    long width;
    long height;
    long tbw;
    long page_offset;
    u_long mip_shifts;
    u_long mip_set;

    const int psm = texture_p->get_tex0_psm();    // our name
    width = texture_p->get_width();
    height = texture_p->get_height();
    tbw = texture_p->get_tex0_tbw();
    page_offset = texture_p->get_page_offset() * 32;

    texture_p->set_tex0_tbp0(upload_addr);

    mip_shifts = 0;
    mip_set = 0;

    sceGsSetDefLoadImage(&tex_p->tex_upload_regs[0], upload_addr, tbw, psm, 0, 0, width, height);
    tex_p->tex_upload_regs[0].giftag0.EOP = 0;
    tex_p->tex_upload_regs[0].giftag1.EOP = 0;

    upload_addr += page_offset;

    for (long i = 1; i < tex_p->num_levels; i++) {
        height >>= 1;
        width >>= 1;
        tbw >>= 1;
        if (tbw < 1) {
            tbw = 1;
        }
        page_offset >>= 2;
        if (page_offset < 64) {
            page_offset = 64;
        }

        sceGsSetDefLoadImage(&tex_p->tex_upload_regs[i], upload_addr, tbw, psm, 0, 0, width, height);

        // two sizes have their address and width in 20 bits each
        mip_set |= ((u_long) upload_addr | (u_long) tbw << 14) << mip_shifts;
        mip_shifts += 20;

        upload_addr += page_offset;

        tex_p->tex_upload_regs[i].giftag0.EOP = 0;
        tex_p->tex_upload_regs[i].giftag1.EOP = 0;
    }

    tex_p->GsMipTbp1 = mip_set;

    const int clut_size = texture_p->get_clut_size();    // our name

    if (clut_size) {
        texture_p->set_tex0_cbp(upload_addr);

        sceGsSetDefLoadImage(&tex_p->clut_upload_regs, upload_addr, 1, texture_p->get_tex0_cpsm(), 0, 0, 16, 16);
        tex_p->clut_upload_regs.giftag0.EOP = 0;
        tex_p->clut_upload_regs.giftag1.EOP = 0;
    }

    if ((upload_addr - m_upload_addr) * 4 > DYNAMIC_BUFFER_SIZE) {
        printf("Arse!\n");
    }

    tex_p->GsTex0 = texture_p->get_tex0();
    tex_p->GsTex1 = texture_p->get_tex1();
}

long k_levels[5] = { 0xFF3000000000L, 0xFF5000000000L, 0xFF7000000000L, 0xFF9000000000L };

/*
================
TextureMgr::add_texture_to_list

Makes this the texture for what is drawn next. A static one only needs its registers. Any other gets a place in the list of those that are sent in
this frame; returns true if it did
================
*/
bool TextureMgr::add_texture_to_list(int tex_id)
{
    if (m_texture_list.num_textures >= 1024) {
        printf("Cant Upload Any More Textures!\n");
        return false;
    }

    if (m_texture_table[tex_id].static_tex) {
        if (tex_id == m_last_texture_id) {
            return false;
        }
        m_last_texture_id = tex_id;

        Vif1_packet &vif = render_mgr.get_vif1_dma();    // our name

        vif.start_tag(1, 0, NULL);
        vif.add_data(0x13000000);    // FLUSHA
        vif.start_direct();
        vif.add_direct_reg(SCE_GS_TEXFLUSH, 0);

        ps2_tex_table_entry_s &tex = m_texture_table[tex_id].handle;
        long tex1 = tex.GsTex1;

        if (tex.num_levels > 1) {
            // the distance at which the smaller versions begin
            tex1 = (tex1 & 0xFFFFFFFF) | k_levels[tex1 >> 2 & 7];
            vif.add_direct_reg(SCE_GS_MIPTBP1_1, tex.GsMipTbp1);
        }
        vif.add_direct_reg(SCE_GS_TEX1_1, tex1);
        vif.add_direct_reg(SCE_GS_TEX0_1, tex.GsTex0);

        vif.set_direct_eop();
        vif.end_direct();
        vif.end_tag();
        return false;
    }

    if (tex_id == m_last_texture_id && !is_static_texture(m_last_texture_id)) {
        return false;
    }
    m_last_texture_id = tex_id;

    if (m_first_texture) {
        m_dma_chain_p = m_first_dma_chain[m_which_seq_fill];
    }

    set_tex_upload_regs(&m_texture_table[tex_id].handle, m_upload_addr);
    add_texture_to_dma_chain(tex_id);

    m_texture_list.texture_ids[m_texture_list.num_textures].id = tex_id | 0x80000000;
    memcpy(m_texture_list.texture_ids[m_texture_list.num_textures].tex_upload_regs, m_texture_table[tex_id].handle.tex_upload_regs,
            m_texture_table[tex_id].handle.num_levels * sizeof(sceGsLoadImage));
    m_texture_list.texture_ids[m_texture_list.num_textures].clut_upload_regs = m_texture_table[tex_id].handle.clut_upload_regs;

    m_texture_list.num_textures++;
    reset_texture_list();

    // the first texture has a chain of its own: it's sent before the drawing begins
    if (m_first_texture) {
        m_dma_chain_p->ui32[0] = 0x70000000;
        m_dma_chain_p->ui32[1] = 0;
        m_dma_chain_p->ul64[1] = 0;
        m_dma_chain_p++;

        m_dma_chain_p = m_dma_chain[m_which_seq_fill];
        m_first_texture = false;
    }

    return true;
}

/*
================
TextureMgr::reset_texture_list

The next texture goes to the other buffer
================
*/
void TextureMgr::reset_texture_list()
{
    m_which_vram_buff ^= 1;
    m_upload_addr = m_dynamic_tex_buffer_address[m_which_vram_buff].block_address;
}

/*
================
TextureMgr::start_texture_dma_chain
================
*/
void TextureMgr::start_texture_dma_chain()
{
    m_dma_chain_p = m_dma_chain[m_which_seq_fill];
    m_texture_list.num_textures = 0;
}

/*
================
TextureMgr::get_current_path3_dma_size_in_bytes
================
*/
int TextureMgr::get_current_path3_dma_size_in_bytes(int &max_size)
{
    max_size = DMA_CHAIN_SIZE;
    return (int) m_dma_chain_p - (int) m_dma_chain[m_which_seq_fill];
}

/*
================
TextureMgr::end_texture_dma_chain
================
*/
void TextureMgr::end_texture_dma_chain()
{
    m_dma_chain_p->ui32[0] = 0x70000000;
    m_dma_chain_p->ui32[1] = 0;
    m_dma_chain_p->ul64[1] = 0;
    m_dma_chain_p++;

    if (m_texture_list.num_textures & 1) {
        m_which_vram_buff = 0;
        m_upload_addr = m_dynamic_tex_buffer_address[0].block_address;
    }
}

/*
================
TextureMgr::start_path3_texture_upload

Sends the first texture and waits for it. The others follow while the frame is drawn
================
*/
void TextureMgr::start_path3_texture_upload()
{
    if (m_texture_list.num_textures == 0) {
        return;
    }

    QWdata *dma_addr_p = m_dma_chain[m_which_seq_fill];

    kick_dma_chain(m_first_dma_chain[m_which_seq_fill], true);
    kick_dma_chain(dma_addr_p, false);
}

/*
================
TextureMgr::kick_dma_chain

Sends a chain straight to the graphics chip, the third of the ways that lead there. After waiting for the first texture it closes that way: from
then on the packets with the drawing open it when a texture is due
================
*/
void TextureMgr::kick_dma_chain(QWdata *address_p, bool wait)
{
    *GIF_MODE = 4;    // textures may be interrupted by the other two ways
    *D_STAT = 1 << SCE_DMA_GIF;

    *D2_QWC = 0;
    *D2_TADR = (u_int) address_p & 0x0FFFFFFF;
    SYNC();
    *D2_CHCR = 0x105;

    if (!wait) {
        return;
    }

    static u_int disable_path3[4] __attribute__((aligned(16))) = { 0x06008000, 0, 0, 0 };

    while ((*D2_CHCR & 0x100) || (*GIF_STAT & 0xC00)) {
    }
    *VIF1_FIFO = *(u_long128 *) disable_path3;
}

/*
================
TextureMgr::swap_dma_buffers
================
*/
void TextureMgr::swap_dma_buffers()
{
    m_which_seq_fill ^= 1;
    m_last_texture_id = -1;
    m_first_texture = true;
}

long num_mipmap_textures = 0;
long total_mipmap_memory = 0;
mipmap_texture_s mipmap_textures[MAX_MIPMAP_TEXTURES];

/*
================
TextureMgr::add_mipmap_levels
================
*/
void TextureMgr::add_mipmap_levels(char *filename, int num_levels)
{
    strcpy(mipmap_textures[num_mipmap_textures].name, filename);
    mipmap_textures[num_mipmap_textures].num_levels = num_levels;
    num_mipmap_textures++;
}

/*
================
load_mipmap_list_file

Reads which textures of a scene get smaller versions, and how many sizes each has: a text with a name and a number for each
================
*/
void load_mipmap_list_file(char *scene_name_p)
{
    char name[256];
    FILE *file_p;

    sprintf(name, "LEVELS\\%s\\MIPMAP.TXT", scene_name_p);
    total_mipmap_memory = 0;
    num_mipmap_textures = 0;

    file_p = fopen(name, "rb");
    if (file_p) {
        char *mem_p;
        char *base_p;
        const int size = file_mgr.get_file_size((int) file_p - 1);    // our name

        base_p = (char *) dbg_malloc(0, size + 1, 1305, __FILE__, NULL);
        mem_p = base_p;
        fread(base_p, size, 1, file_p);
        base_p[size] = 0;
        fclose(file_p);

        while (*mem_p) {
            if (num_mipmap_textures == MAX_MIPMAP_TEXTURES) {
                SHUT_DOWN("Too Many MipMap Textures", 1317)
            }

            char word[64];

            while (*mem_p && *mem_p <= ' ') {
                mem_p++;
            }
            if (*mem_p == 0) {
                break;
            }

            sscanf(mem_p, "%s", word);
            strupr(word);
            strcpy(mipmap_textures[num_mipmap_textures].name, word);
            mem_p += strlen(word);

            while (*mem_p && *mem_p <= ' ') {
                mem_p++;
            }
            if (*mem_p == 0 || sscanf(mem_p, "%s", word) != 1) {
                SHUT_DOWN("Missing Num Levels In MipMap File", 1343)
            }

            sscanf(word, "%d", &mipmap_textures[num_mipmap_textures].num_levels);
            mem_p += strlen(word);
            num_mipmap_textures++;
        }

        dbg_free(base_p);
    }
}

/*
================
needs_mipmaps

Returns how many sizes the scene's list asks for, 1 if the texture isn't in it
================
*/
int needs_mipmaps(char *name_p)
{
    mipmap_texture_s *rep_p;
    char on[64];
    long i;

    if (num_mipmap_textures == 0) {
        return 1;
    }

    rep_p = mipmap_textures;
    strcpy(on, name_p);
    strupr(on);

    i = num_mipmap_textures;
    while (i--) {
        if (!strcasecmp(on, rep_p->name)) {
            return rep_p->num_levels;
        }
        rep_p++;
    }
    return 1;
}

/*
================
free_mipmap_list_file
================
*/
void free_mipmap_list_file()
{
    num_mipmap_textures = 0;
}

/*
================
TextureMgr::create_render_texture

A texture that the game can draw into. Returns its number
================
*/
long TextureMgr::create_render_texture(long w, long h, long use_alpha_channel)
{
    long texture_id = get_free_texture_id();
    Texture temp;
    ubyte *temp_buffer_p;

    memset(&temp, 0, sizeof(Texture));
    temp.m_width = w;
    temp.m_height = h;
    temp.m_pixel_mode = TEXTURE_PIXEL_MODE_32;
    temp.m_texture_size_in_bytes = w * h * 4;
    temp.m_flags = 8;
    if (use_alpha_channel) {
        temp.m_flags |= 1;
    }

    temp_buffer_p = (ubyte *) dbg_malloc(0, temp.m_texture_size_in_bytes, 1427, __FILE__, NULL);
    temp.m_texture_data_p = temp_buffer_p;
    memset(temp_buffer_p, 0, temp.m_texture_size_in_bytes);

    texture_id = load_texture_into_slot("Render", &temp, TEXTURE_RENDER_TARGET, texture_id, 1, NULL);
    m_texture_table[texture_id].load_count = 1;
    m_texture_table[texture_id].static_tex = 1;

    dbg_free(temp_buffer_p);
    return texture_id;
}

/*
================
TextureMgr::create_frame_buffer_texture

One of the two pictures as a texture. Returns its number
================
*/
int TextureMgr::create_frame_buffer_texture(int frame)
{
    frame &= 1;

    long texture_id = get_free_texture_id();
    Texture temp;

    memset(&temp, 0, sizeof(Texture));
    temp.m_width = display_mgr.get_width();
    temp.m_height = display_mgr.get_height();
    temp.m_pixel_mode = TEXTURE_PIXEL_MODE_32;
    temp.m_texture_size_in_bytes = temp.m_width * temp.m_height * 4;
    temp.m_flags = TEXDATA_FRAME_BUFFER | TEXDATA_ALPHA;

    texture_id = load_texture_into_slot("FrameBuf", &temp, frame ? TEXTURE_FRAME_BUFFER_1 : TEXTURE_FRAME_BUFFER_0, texture_id, 1, NULL);
    m_texture_table[texture_id].load_count = 1;
    m_texture_table[texture_id].static_tex = 1;

    return texture_id;
}

TextureMgr texture_mgr;
