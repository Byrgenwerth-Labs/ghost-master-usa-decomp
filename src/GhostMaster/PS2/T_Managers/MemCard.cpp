// MemCard.cpp -- files and directories on the memory card

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "logging.h"

// Triples of one character and its two-byte Shift-JIS equivalent, terminated by zeros
unsigned char ascii_to_jis_table[276] = {
    ' ', 0x81, 0x40,
    'A', 0x82, 0x60, 'B', 0x82, 0x61, 'C', 0x82, 0x62, 'D', 0x82, 0x63, 'E', 0x82, 0x64, 'F', 0x82, 0x65,
    'G', 0x82, 0x66, 'H', 0x82, 0x67, 'I', 0x82, 0x68, 'J', 0x82, 0x69, 'K', 0x82, 0x6A, 'L', 0x82, 0x6B,
    'M', 0x82, 0x6C, 'N', 0x82, 0x6D, 'O', 0x82, 0x6E, 'P', 0x82, 0x6F, 'Q', 0x82, 0x70, 'R', 0x82, 0x71,
    'S', 0x82, 0x72, 'T', 0x82, 0x73, 'U', 0x82, 0x74, 'V', 0x82, 0x75, 'W', 0x82, 0x76, 'X', 0x82, 0x77,
    'Y', 0x82, 0x78, 'Z', 0x82, 0x79,
    'a', 0x82, 0x81, 'b', 0x82, 0x82, 'c', 0x82, 0x83, 'd', 0x82, 0x84, 'e', 0x82, 0x85, 'f', 0x82, 0x86,
    'g', 0x82, 0x87, 'h', 0x82, 0x88, 'i', 0x82, 0x89, 'j', 0x82, 0x8A, 'k', 0x82, 0x8B, 'l', 0x82, 0x8C,
    'm', 0x82, 0x8D, 'n', 0x82, 0x8E, 'o', 0x82, 0x8F, 'p', 0x82, 0x90, 'q', 0x82, 0x91, 'r', 0x82, 0x92,
    's', 0x82, 0x93, 't', 0x82, 0x94, 'u', 0x82, 0x95, 'v', 0x82, 0x96, 'w', 0x82, 0x97, 'x', 0x82, 0x98,
    'y', 0x82, 0x99, 'z', 0x82, 0x9A,
    '0', 0x82, 0x4F, '1', 0x82, 0x50, '2', 0x82, 0x51, '3', 0x82, 0x52, '4', 0x82, 0x53,
    '5', 0x82, 0x54, '6', 0x82, 0x55, '7', 0x82, 0x56, '8', 0x82, 0x57, '9', 0x82, 0x58,
    0x85, 0x81, 0x63, '#', 0x81, 0xF2, '&', 0x81, 0x95, '%', 0x81, 0x93, '(', 0x81, 0x69, ')', 0x81, 0x6A,
    '!', 0x81, 0x49, '+', 0x81, 0x7B, '-', 0x81, 0x7C, '$', 0x81, 0x90, '.', 0x81, 0x44, '*', 0x81, 0x96,
    '\'', 0x81, 0x66, '=', 0x81, 0x81, '?', 0x81, 0x48, ',', 0x81, 0x43, '<', 0x81, 0x83, '>', 0x81, 0x84,
    '@', 0x81, 0x97, '_', 0x81, 0x51, ':', 0x81, 0x46, ';', 0x81, 0x47, '{', 0x81, 0x6F, '}', 0x81, 0x70,
    0xAB, 0x81, 0xE1, 0xBB, 0x81, 0xE2, 0xA3, 0x81, 0x92, 0xA2, 0x81, 0x91,
    0, 0, 0
};
char xbox_icon_name[256];

MemoryCard memory_card;

/*
================
convert_jis_to_ascii

Turns a Shift-JIS text, two bytes for each character, into ASCII. Returns a buffer of its own
================
*/
char *convert_jis_to_ascii(u_char *jis_p)
{
    static unsigned char ascii[512];
    int i;
    u_char *c_p;
    u_char c;
    u_char c2;

    i = 0;
    c_p = jis_p;
    while (c = *c_p++, c2 = *c_p++) {
        int j;

        j = 0;
        while (ascii_to_jis_table[j]) {
            if (ascii_to_jis_table[j + 1] == c && ascii_to_jis_table[j + 2] == c2) {
                ascii[i++] = ascii_to_jis_table[j];
                break;
            }
            j += 3;
        }
        if (!ascii_to_jis_table[j]) {
            printf("JIS Character '0x%02x%02x' Not Found In Shift-JIS Table\n", c, c2);
        }
    }
    ascii[i] = 0;
    return (char *) ascii;
}

/*
================
convert_ascii_to_jis

Turns an ASCII text into Shift-JIS. Returns a buffer of its own
================
*/
u_char *convert_ascii_to_jis(char *string_p)
{
    static unsigned char jis[512];
    int i;
    u_char *c_p;
    u_char c;

    i = 0;
    c_p = (u_char *) string_p;
    while (c = *c_p++) {
        int j;

        j = 0;
        while (ascii_to_jis_table[j]) {
            if (ascii_to_jis_table[j] == c) {
                jis[i++] = ascii_to_jis_table[j + 1];
                jis[i++] = ascii_to_jis_table[j + 2];
                break;
            }
            j += 3;
        }
        if (!ascii_to_jis_table[j]) {
            printf("Character '%c' (0x%02x) Not Found In Shift-JIS Table\n", c, c);
        }
    }
    jis[i] = 0;
    jis[i + 1] = 0;
    return jis;
}

/*
================
MemoryCard::MemoryCard
================
*/
MemoryCard::MemoryCard()
{
    enable_update(false);
    m_busy = 0;
    m_sniffing_port = 0;
    m_port = 0;
    m_slot = 0;
}

/*
================
MemoryCard::read_file

Reads size bytes from a file into data_p. Returns 1 when all of them were there, else 0
================
*/
int MemoryCard::read_file(char *name_p, void *data_p, int size)
{
    int handle;

    handle = memory_card.open(name_p, FM_READ_ONLY);
    if (handle) {
        if (memory_card.read(handle, data_p, size) != size) {
            return 0;
        }
        memory_card.close(handle);
        return 1;
    }
    return 0;
}

/*
================
MemoryCard::write_file

Writes a file with these size bytes. Returns 1, or 0 when it didn't work
================
*/
int MemoryCard::write_file(char *name_p, void *data_p, int size)
{
    int handle;

    handle = memory_card.open(name_p, FM_CREATE_AND_READ_WRITE);
    if (handle) {
        if (!memory_card.write(handle, data_p, size)) {
            return 0;
        }
        return memory_card.close(handle) != 0;
    }
    return 0;
}

/*
================
MemoryCard::set_dir

The directory that the names of files are in from now on, without the product code
================
*/
void MemoryCard::set_dir(char *path_p)
{
    strcpy(m_dir_name, path_p);
}

/*
================
MemoryCard::get_full_path

The directory's name with the product code in front. Returns a buffer of its own
================
*/
char *MemoryCard::get_full_path()
{
    static char full_name[256];

    strcpy(full_name, m_product_code);
    strcat(full_name, m_dir_name);
    return full_name;
}

/*
================
MemoryCard::create_directory

Makes a directory with the files that the console's browser needs. Returns 1, -1 when it is there already, or 0 when it didn't
work
================
*/
int MemoryCard::create_directory(char *name_p)
{
    int res;

    update(true);
    set_dir(name_p);
    sceMcMkdir(m_port, m_slot, get_full_path());
    sync(1);
    res = m_result;
    if (!create_sys_files(name_p)) {
        return 0;
    }
    if (res == -4) {
        printf("Dir '%s' Already Exists\n", get_full_path());
        return -1;
    }
    return m_result == 0;
}

/*
================
MemoryCard::get_year

The year in which the file was last changed, 0 when there is no such file
================
*/
u_int MemoryCard::get_year(char *name_p)
{
    char full_name[256];
    sceMcTblGetDir dir_info;

    update(true);
    sprintf(full_name, "/%s%s/%s", m_product_code, m_dir_name, name_p);
    sceMcGetDir(m_port, m_slot, full_name, 0, 1, &dir_info);
    sync(1);
    if (m_result < 0) {
        return 0;
    }
    if (m_result != 1) {
        return 0;
    }
    return dir_info._Modify.Year;
}

/*
================
MemoryCard::get_date_time

When the file was last changed: month, day, hour and minute, a byte each. 0 when there is no such file
================
*/
u_int MemoryCard::get_date_time(char *name_p)
{
    char full_name[256];
    sceMcTblGetDir dir_info;

    update(true);
    sprintf(full_name, "/%s%s/%s", m_product_code, m_dir_name, name_p);
    // BUG: m_sniffing_port, where get_year takes m_port
    sceMcGetDir(m_sniffing_port, m_slot, full_name, 0, 1, &dir_info);
    sync(1);
    if (m_result < 0) {
        return 0;
    }
    if (m_result != 1) {
        return 0;
    }
    return dir_info._Modify.Min | dir_info._Modify.Hour << 8 | dir_info._Modify.Day << 16 | dir_info._Modify.Month << 24;
}

/*
================
MemoryCard::get_file_size

In bytes, 0 when there is no such file
================
*/
u_int MemoryCard::get_file_size(char *name_p)
{
    sceMcTblGetDir dir_info;

    update(true);
    sceMcGetDir(m_port, m_slot, name_p, 0, 1, &dir_info);
    sync(1);
    if (m_result < 0) {
        return 0;
    }
    if (m_result != 1) {
        return 0;
    }
    return dir_info.FileSizeByte;
}

/*
================
MemoryCard::opened_file_corrupted

True when the file that was opened last was never closed after it was written. A directory always counts as good
================
*/
int MemoryCard::opened_file_corrupted()
{
    ulong a;

    a = m_opened_file_info.AttrFile;
    if (a & 0x20) {
        return 0;
    }
    return !(a & 0x80);
}

/*
================
MemoryCard::initialise

Takes the game's product code from system.cnf, starts the memory card's library and waits until it knows what is in both ports
================
*/
void MemoryCard::initialise()
{
    {
        char buffer[4096];
        char product_code[64];
        FILE *file_p;
        int size;

        file_p = fopen("system.cnf", "rb");
        if (!file_p) {
            SHUT_DOWN("Error Opening 'system.cnf'", 599);
        }
        size = fread(buffer, sizeof(buffer), 1, file_p);
        fclose(file_p);
        buffer[size] = '\0';

        char boot2[32];
        char equals[32];
        char name[32];
        char *mem_p;

        // BOOT2 = cdrom0:\SLUS_204.66;1 becomes BASLUS-20466;1
        sscanf(buffer, "%s%s%s", boot2, equals, name);
        strcpy(product_code, "BA");
        mem_p = strchr(name, '\\');
        strcat(product_code, mem_p + 1);
        mem_p = strchr(product_code, '_');
        *mem_p = '-';
        mem_p = strchr(product_code, '.');
        mem_p[0] = mem_p[1];
        mem_p[1] = mem_p[2];
        mem_p[2] = '\0';
        strcpy(m_product_code, product_code);
    }
    enable_update(true);

    if (sceMcInit() != 0) {
        SHUT_DOWN("'sceMcInit' Failed", 635);
    }

    m_open_files = 0;
    m_dir_name[0] = '\0';
    m_sniffing_port = 0;
    m_slot = 0;
    m_port = 1;
    do {
        update(true);
    } while (card_info[m_port].get_info_ret_val == -1 || card_info[m_port].get_info_ret_val == -2);

    m_port = 0;
    do {
        update(true);
    } while (card_info[m_port].get_info_ret_val == -1 || card_info[m_port].get_info_ret_val == -2);
}

/*
================
MemoryCard::set_port_and_slot

Chooses the card. Returns what the card's library last said about it
================
*/
int MemoryCard::set_port_and_slot(int port, int slot)
{
    int ret = -10;

    m_port = port;
    m_slot = slot;
    if (port != -1 && slot != -1) {
        ret = card_info[port].get_info_ret_val;
    } else {
        char error[256];

        sprintf(error, "Invalid Mem Card Port or Slot (%d,%d)", m_port, m_slot);
        SHUT_DOWN(error, 702);
    }
    return ret;
}

/*
================
MemoryCard::card_exists

True when there is a PlayStation 2 card in the port
================
*/
int MemoryCard::card_exists()
{
    return card_info[m_port].type == 2;
}

/*
================
MemoryCard::get_free

The free space in KB, as update last read it. The slot isn't looked at
================
*/
int MemoryCard::get_free(int port, int slot)
{
    return card_info[port].free;
}

/*
================
MemoryCard::get_free_in_bytes
================
*/
int MemoryCard::get_free_in_bytes(int port, int slot)
{
    return card_info[port].free * 2048;
}

/*
================
MemoryCard::format

Formats the card. Returns 1, or 0 when it didn't work or when the card was formatted already
================
*/
int MemoryCard::format(int port, int slot)
{
    set_port_and_slot(port, slot);
    update(true);
    if (card_info[m_port].formatted) {
        return 0;
    }
    sceMcFormat(m_port, m_slot);
    sync(1);
    if (m_result < 0) {
        return 0;
    }
    update(true);
    return card_info[m_port].formatted;
}

/*
================
MemoryCard::delete_file

Deletes a file, or a directory with all that is in it. Returns 1, or 0 when it didn't work
================
*/
int MemoryCard::delete_file(int port, int slot, char *name_p)
{
    char full_name[256];

    set_port_and_slot(port, slot);
    update(true);
    sprintf(full_name, "/%s%s", m_product_code, name_p);
    sceMcDelete(m_port, m_slot, full_name);
    sync(1);
    if (m_result == -2) {
        return 0;
    }
    if (m_result == -6) {
        mc_search_handle_s finddata;

        if (find_first_file(m_port, m_slot, finddata, full_name, "*")) {
            if (finddata.dir_info.EntryName[0] != '.' && finddata.dir_info.EntryName[1] != '.') {
                char full_name2[256];

                sprintf(full_name2, "%s/%s", full_name, finddata.dir_info.EntryName);
                sceMcDelete(m_port, m_slot, full_name2);
                sync(1);
            }
            while (find_next_file(finddata)) {
                if (finddata.dir_info.EntryName[0] != '.' && finddata.dir_info.EntryName[1] != '.') {
                    char full_name2[256];

                    sprintf(full_name2, "%s/%s", full_name, finddata.dir_info.EntryName);
                    sceMcDelete(m_port, m_slot, full_name2);
                    sync(1);
                }
            }
            sceMcDelete(m_port, m_slot, full_name);
            sync(1);
        }
    }
    if (m_result < 0) {
        return 0;
    }
    return 1;
}

/*
================
MemoryCard::get_opened_file_size

The size of the file that was opened last
================
*/
int MemoryCard::get_opened_file_size()
{
    return m_opened_file_info.FileSizeByte;
}

/*
================
MemoryCard::open

Opens a file in the directory of set_dir. Returns its handle plus one, 0 when it didn't work
================
*/
int MemoryCard::open(char *name_p, int type)
{
    char full_name[256];

    update(true);
    sprintf(full_name, "/%s%s/%s", m_product_code, m_dir_name, name_p);
    if (!(type & FM_CREATE_FILE)) {
        sceMcGetDir(m_port, m_slot, full_name, 0, 1, &m_opened_file_info);
        sync(1);
        if (m_result < 0) {
            return 0;
        }
        if (m_result != 1) {
            return 0;
        }
    }
    sceMcOpen(m_port, m_slot, full_name, type);
    sync(1);
    if (m_result < 0) {
        scePrintf("'sceMcOpen' Returned %d\n", m_result);
        return 0;
    }
    m_open_files++;
    return m_result + 1;
}

/*
================
MemoryCard::directory_exists

Also makes it the directory of set_dir when it is there
================
*/
int MemoryCard::directory_exists(char *dir_name_p)
{
    char full_name[256];

    update(true);
    sprintf(full_name, "/%s%s", m_product_code, dir_name_p);
    sceMcOpen(m_port, m_slot, full_name, FM_READ_ONLY);
    sync(1);
    if (m_result < 0) {
        printf("%s Does Not Exist\n", full_name);
        return 0;
    }
    sceMcClose(m_result);
    sync(1);
    set_dir(dir_name_p);
    return 1;
}

/*
================
MemoryCard::exists

True when there is such a file and it isn't damaged
================
*/
int MemoryCard::exists(char *name_p)
{
    int handle;
    int corrupt;

    update(true);
    handle = open(name_p, FM_READ_ONLY);
    if (!handle) {
        return 0;
    }
    corrupt = opened_file_corrupted();
    close(handle);
    return !corrupt;
}

/*
================
MemoryCard::close

Returns 1, or 0 when it didn't work
================
*/
int MemoryCard::close(int handle)
{
    sceMcClose(handle - 1);
    sync(1);
    m_open_files--;
    update(true);
    return m_result == 0;
}

/*
================
MemoryCard::read

Returns the number of bytes read, 0 for a damaged file or when it didn't work
================
*/
int MemoryCard::read(int handle, void *data_p, int size)
{
    if (!(m_opened_file_info.AttrFile & 0x80)) {
        return 0;
    }
    sceMcRead(handle - 1, data_p, size);
    sync(1);
    if (m_result < 0) {
        return 0;
    }
    return m_result;
}

/*
================
MemoryCard::write

Returns 1, or 0 when it didn't work
================
*/
int MemoryCard::write(int handle, void *data_p, int size)
{
    sceMcWrite(handle - 1, data_p, size);
    sync(1);
    if (m_result < 0) {
        return 0;
    }
    return m_result >= 0;
}

/*
================
MemoryCard::create_sys_files

Writes the files that the console's browser needs in a new directory: the empty file with the directory's name, icon.sys with
the title and the lights, and the icon. Leaves those alone that are there
================
*/
bool MemoryCard::create_sys_files(char *filename_p)
{
    sceMcIconSys icon;
    sceVu0IVECTOR bgcolor[4] = {
        { 8, 8, 8, 0 },
        { 8, 8, 8, 0 },
        { 0, 0, 128, 0 },
        { 0, 0, 128, 0 },
    };
    sceVu0FVECTOR lightdir[3] = {
        { 0.5f, 0.5f, 0.5f, 0.0f },
        { 0.0f, -0.4f, -0.1f, 0.0f },
        { -0.5f, -0.5f, 0.5f, 0.0f },
    };
    sceVu0FVECTOR lightcol[3] = {
        { 0.5f, 0.5f, 0.5f, 0.0f },
        { 0.5f, 0.5f, 0.5f, 0.0f },
        { 0.5f, 0.5f, 0.5f, 0.0f },
    };
    sceVu0FVECTOR ambient = { 0.25f, 0.25f, 0.25f, 0.0f };
    char full_name[256];
    char icon_name[256];

    sprintf(icon_name, "%s.icn", "BOO");

    sprintf(full_name, "%s%s", m_product_code, m_dir_name);
    if (!exists(full_name)) {
        int handle = open(full_name, FM_CREATE_AND_READ_WRITE);

        if (!handle) {
            printf("Error Opening MC File '%s'\n", full_name);
            return false;
        }
        close(handle);
    }

    if (!exists("icon.sys")) {
        char save_name[256];

        memset(&icon, 0, sizeof(icon));
        strcpy((char *) icon.Head, "PS2D");
        strcpy(save_name, "Ghost Master");
        strcat(save_name, filename_p);
        strcpy((char *) icon.TitleName, (char *) convert_ascii_to_jis(save_name));
        icon.OffsLF = 24;
        icon.TransRate = 96;
        memcpy(icon.BgColor, bgcolor, sizeof(bgcolor));
        memcpy(icon.LightDir, lightdir, sizeof(lightdir));
        memcpy(icon.LightColor, lightcol, sizeof(lightcol));
        memcpy(icon.Ambient, ambient, sizeof(ambient));
        strcpy((char *) icon.FnameView, icon_name);
        strcpy((char *) icon.FnameCopy, icon_name);
        strcpy((char *) icon.FnameDel, icon_name);
        if (!write_file("icon.sys", &icon, sizeof(icon))) {
            printf("Error Writing MC File 'icon.sys'\n");
            return false;
        }
    }

    if (!exists(icon_name)) {
        sprintf(full_name, "icons\\%s", icon_name);
        if (!copy_file_to_card(full_name, icon_name)) {
            return false;
        }
    }
    return true;
}

/*
================
MemoryCard::valid_type

True for a PlayStation 2 card
================
*/
bool MemoryCard::valid_type()
{
    return card_info[m_port].type == 2;
}

/*
================
MemoryCard::get_type
================
*/
int MemoryCard::get_type()
{
    return card_info[m_port].type;
}

/*
================
MemoryCard::ext_exists

True when the directory has a file with this extension
================
*/
lbool MemoryCard::ext_exists(char *ext_with_dot_p)
{
    char name[64];
    mc_find_data_s dir_info;

    update(true);
    sprintf(name, "%s%s/*%s", m_product_code, m_dir_name, ext_with_dot_p);
    sceMcGetDir(m_port, m_slot, name, 0, 1, &dir_info);
    sync(1);
    if (m_result < 0) {
        return 0;
    }
    return m_result == 1;
}

/*
================
MemoryCard::find_first_savegame
================
*/
int MemoryCard::find_first_savegame(int port, int slot, mc_search_handle_s &handle, char *path_p, char *wildcard_p)
{
    return find_first_file(port, slot, handle, path_p, wildcard_p);
}

/*
================
MemoryCard::get_read_save_name

Returns the title that icon.sys in this directory has, without the words Ghost Master. An empty text when there is none
================
*/
char *MemoryCard::get_read_save_name(char *dir_name_p)
{
    static char ret_name[64];
    int file;
    sceMcIconSys icon;

    ret_name[0] = '\0';
    set_dir(dir_name_p);
    file = memory_card.open("icon.sys", FM_READ_ONLY);
    if (!file) {
        return ret_name;
    }
    if (memory_card.read(file, &icon, sizeof(icon)) != sizeof(icon)) {
        return ret_name;
    }
    memory_card.close(file);
    strcpy(ret_name, convert_jis_to_ascii(&icon.TitleName[24]));
    return ret_name;
}

/*
================
MemoryCard::find_next_savegame
================
*/
lbool MemoryCard::find_next_savegame(mc_search_handle_s &handle)
{
    return find_next_file(handle);
}

/*
================
mc_time_to_local_time

Turns the time of a file into the player's time zone. The clock of the library counts in decimal digits of four bits each
================
*/
void mc_time_to_local_time(mc_time *mc_time_p)
{
    sceCdCLOCK clock;
    int dst;
    int hour;
    int tz;                                         // our name

    clock.hour = mc_time_p->Hour % 10 | mc_time_p->Hour / 10 << 4;
    clock.minute = mc_time_p->Min % 10 | mc_time_p->Min / 10 << 4;
    clock.second = mc_time_p->Sec % 10 | mc_time_p->Sec / 10 << 4;
    sceScfGetGMTfromRTC(&clock);
    dst = sceScfGetSummerTime();
    tz = sceScfGetTimeZone();
    tz /= 60;
    if (dst == 1) {
        tz++;
    }
    hour = (clock.hour & 0xF) + (clock.hour >> 4) * 10;
    hour += tz;
    if (hour < 0) {
        hour += 24;
    }
    if (hour >= 24) {
        hour -= 24;
    }
    clock.hour = (hour % 10 & 0xF) + (hour / 10 << 4);
    mc_time_p->Hour = (clock.hour & 0xF) + (clock.hour >> 4) * 10;
    mc_time_p->Min = (clock.minute & 0xF) + (clock.minute >> 4) * 10;
    mc_time_p->Sec = (clock.second & 0xF) + (clock.second >> 4) * 10;
}

/*
================
MemoryCard::find_first_file

Looks for the first file in path_p that fits the wildcard. Returns whether there is one; handle has its data
================
*/
int MemoryCard::find_first_file(int port, int slot, mc_search_handle_s &handle, char *path_p, char *wildcard_p)
{
    set_port_and_slot(port, slot);
    update(true);
    if (path_p) {
        sprintf(handle.name, "%s%s/%s", m_product_code, path_p, wildcard_p);
    } else {
        sprintf(handle.name, "%s%s", m_product_code, wildcard_p);
    }
    sceMcGetDir(m_port, m_slot, handle.name, 0, 1, &handle.dir_info);
    sync(1);
    if (m_result < 0) {
        return 0;
    }
    if (m_result != 1) {
        return 0;
    }
    mc_time_to_local_time((mc_time *) &handle.dir_info._Modify);
    mc_time_to_local_time((mc_time *) &handle.dir_info._Create);
    return 1;
}

/*
================
MemoryCard::find_next_file

Looks for the next one. Returns whether there is one
================
*/
lbool MemoryCard::find_next_file(mc_search_handle_s &handle)
{
    update(true);
    sceMcGetDir(m_port, m_slot, handle.name, 1, 1, &handle.dir_info);
    sync(1);
    if (m_result < 0) {
        return 0;
    }
    if (m_result != 1) {
        return 0;
    }
    mc_time_to_local_time((mc_time *) &handle.dir_info._Modify);
    mc_time_to_local_time((mc_time *) &handle.dir_info._Create);
    return 1;
}

/*
================
MemoryCard::copy_file_to_card

Copies a file from the disc in pieces of 1 KB. Returns 1, or 0 when it didn't work
================
*/
lbool MemoryCard::copy_file_to_card(char *host_name_p, char *card_name_p)
{
    unsigned char buffer[1024];
    FILE *source_file_p;
    int dest_handle;
    int file_size;

    source_file_p = fopen(host_name_p, "rb");
    if (!source_file_p) {
        printf("File '%s' Not Found\n", host_name_p);
        return 0;
    }
    dest_handle = open(card_name_p, FM_CREATE_AND_READ_WRITE);
    if (!dest_handle) {
        printf("Can't Open Icon File '%s' On Mem Card\n", card_name_p);
        return 0;
    }
    file_size = ffile_size(source_file_p);
    while (file_size) {
        if (file_size >= 1024) {
            fread(buffer, 1024, 1, source_file_p);
            if (!write(dest_handle, buffer, 1024)) {
                printf("MC Write Error\n");
                return 0;
            }
            file_size -= 1024;
        } else {
            fread(buffer, file_size, 1, source_file_p);
            if (!write(dest_handle, buffer, file_size)) {
                printf("MC Write Error\n");
                return 0;
            }
            file_size = 0;
        }
    }
    fclose(source_file_p);
    close(dest_handle);
    return 1;
}

/*
================
MemoryCard::sync

Asks how far the last request to the card is, and waits for its end when block is 1
================
*/
int MemoryCard::sync(int block)
{
    return sceMcSync(!block, &m_cmd, &m_result);
}

/*
================
MemoryCard::enable_update

Lets update ask the cards on its own. BUG: returns nothing
================
*/
lbool MemoryCard::enable_update(lbool enable)
{
    m_update_on = enable;
}

/*
================
MemoryCard::update

Asks the card's library for the state of a port and takes its answer. With blocking it waits for that, else each call does one step
and the two ports take turns. Returns true when an answer has come
================
*/
lbool MemoryCard::update(lbool blocking)
{
    if (blocking) {
        if (m_busy) {
            int result;
            int cmd;

            sceMcSync(blocking == 0, &cmd, &result);
        }
        m_sniffing_port = m_port;
    }

    if ((!m_update_on && !m_busy) || m_sniffing_port == -1) {
        return false;
    }

    card_info_s &ci = card_info[m_sniffing_port];
    int result;
    int cmd;

    if (!m_busy) {
        int ret = sceMcGetInfo(m_sniffing_port, m_slot, &ci.type, &ci.free, &ci.formatted);

        if (ret != 0) {
            if (ret > 0) {
                int cmd;
                int result;

                sceMcSync(blocking == 0, &cmd, &result);
            }
        }
        if (!blocking) {
            m_busy = true;
            return false;
        }
    }

    int sync_ret = sceMcSync(blocking == 0, &cmd, &result);
    if (sync_ret == 0) {
        return false;
    }
    if (sync_ret == -1) {
        m_busy = false;
        return false;
    }
    if (cmd != 1) {                                         // the answer isn't sceMcGetInfo's
        m_busy = false;
        return false;
    }

    ci.get_info_ret_val = result;
    if (ci.type != 2) {
        ci.type = 0;
    }
    m_busy = false;
    m_sniffing_port ^= 1;
    return true;
}
