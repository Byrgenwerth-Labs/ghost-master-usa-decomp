// FileMgr.cpp -- the files of the PS2: most of them are in the game's archive (NobFile.cpp), the others stand on the disc by themselves. The disc is
// read in whole sectors of 2048 bytes; what is left over of the last one waits in the file's own buffer. While multistream_load is set, the sound's
// server on the I/O processor reads the disc for us, because it streams from it at the same time

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "logging.h"
#include "FileMgr.h"
#include "SoundMgr.h"

bool multistream_load = 1;
static ulong sample;

/*
================
FileMgr::is_it_a_nob

Is the file in the archive? It is if its path has one of these folders. Returns its name there, with .RWT if it has no ending, or NULL.
================
*/
char *FileMgr::is_it_a_nob(char *filename_p)
{
    static char nob_name[512];
    static char *poo[10] = {
        "CHARS\\", "GFX\\", "FONTS\\", "FX\\", "LEVELS\\", "PARTICLES\\", "SPRITES\\", "STANDALONETEX\\",
        "TEMPLATES\\", NULL
    };
    char *c_p;
    int i;    // our name

    i = 0;
    while (poo[i]) {
        c_p = strstr(filename_p, poo[i]);
        if (c_p) {
            int l;

            strcpy(nob_name, c_p);

            l = strlen(nob_name) - 1;
            if (nob_name[l] == '.') {
                strcpy(&nob_name[l], ".RWT");
            }
            if (!strchr(nob_name, '.')) {
                strcat(nob_name, ".RWT");
            }
            return nob_name;
        }
        i++;
    }

    return NULL;
}

/*
================
FileMgr::FileMgr

No open files. The disc is read as often as it takes, at the speed that suits it, and sectors have 2048 bytes.
================
*/
FileMgr::FileMgr()
{
    memset(m_file_handles, 0, sizeof(m_file_handles));

    m_read_error_check_enabled = 1;

    m_read_mode.trycount = 255;
    m_read_mode.spindlctrl = 1;
    m_read_mode.datapattern = 0;
    m_read_mode.pad = 0;

    sceFsReset();
}

/*
================
FileMgr::init

Opens the game's archive, GHOST.NOB.
================
*/
void FileMgr::init()
{
    main_nob_p = init_nob_file("Ghost");
}

/*
================
FileMgr::cdvd_error_check

Asks for the last error of the disc drive, prints it, and returns it; 0 is none. from says whether that is after reading or before.
================
*/
int FileMgr::cdvd_error_check(int from)
{
    int ret;

    ret = sceCdGetError();

    if (ret) {
        printf("**** (%s) READ ERROR ****\n", from ? "POST SYNC" : "PRE SYNC");

        switch (ret) {
            case SCECdErFAIL:
                printf("sceCdGetError() function issue failed\n");
                break;

            case SCECdErNO:
                printf("No error\n");
                break;

            case SCECdErEOM:
                printf("Outermost track reached during playback\n");
                break;

            case SCECdErTRMOPN:
                printf("Cover opened during playback\n");
                break;

            case SCECdErREAD:
                printf("Problem occurred during read\n");
                break;

            case SCECdErCUD:
                printf("Not appropriate for disc in drive\n");
                break;

            case SCECdErNORDY:
                printf("Processing command\n");
                break;

            case SCECdErABRT:
                printf("Abort command received\n");
                break;
        }
    }

    return ret;
}

/*
================
FileMgr::cdvd_pre_sync

Waits until the disc drive is ready for a command. Returns whether there was an error.
================
*/
bool FileMgr::cdvd_pre_sync()
{
    sceCdDiskReady(0);
    while (sceCdSync(1)) {
    }

    SOUND_FlushIOPCommand(0);

    sceCdDiskReady(0);
    return cdvd_error_check(1) != 0;
}

/*
================
FileMgr::cdvd_post_sync

Waits until the disc drive has done its command. Returns whether there was an error.
================
*/
bool FileMgr::cdvd_post_sync()
{
    sceCdDiskReady(0);
    while (sceCdSync(1)) {
    }

    SOUND_FlushIOPCommand(0);

    sceCdDiskReady(0);
    return cdvd_error_check(1) != 0;
}

lbool from_root = 0;

/*
================
FileMgr::get_psx2_filename

Makes the name of a file on the disc: the drive in front, only backslashes and capitals, and the version behind it.
It goes to out_name_p or, with NULL, into a buffer that the next call overwrites.
================
*/
char *FileMgr::get_psx2_filename(char *name_p, char *out_name_p)
{
    static char full_name[512];
    char *full_name_p;
    char *c_p;

    if (out_name_p) {
        full_name_p = out_name_p;
    } else {
        full_name_p = full_name;
    }

    if (from_root) {
        strcpy(full_name_p, "host0:\\");
    } else {
        strcpy(full_name_p, "cdrom0:\\");
    }
    strcat(full_name_p, name_p);

    while ((c_p = strchr(full_name_p, '/')) != NULL) {
        *c_p = '\\';
    }
    strcat(full_name_p, ";1");

    strupr(&full_name_p[5]);    // the drive's name stays in small letters

    return full_name_p;
}

/*
================
FileMgr::get_free_handle

Returns the number of an empty entry of the table of open files. With five files open the game stops, so
the missing return at the end does no harm.
================
*/
int FileMgr::get_free_handle()
{
    for (int handle = 0; handle < 5; handle++) {
        if (m_file_handles[handle].flags == FMH_FLAG_FREE) {
            memset(&m_file_handles[handle], 0, sizeof(fm_handle_s));

            m_file_handles[handle].flags = FMH_FLAG_USED;
            return handle;
        }
    }

    SHUT_DOWN("File Manager Out Of Handles", 424)
}

/*
================
FileMgr::free_handle

Empties an entry of the table.
================
*/
void FileMgr::free_handle(int handle)
{
    m_file_handles[handle].flags = FMH_FLAG_FREE;
}

/*
================
strip_double_slashes

Makes one backslash out of two, in place, and clears the rest of the text.
================
*/
void strip_double_slashes(char *name_p)
{
    char *s = name_p;
    char *d = name_p;

    while (*s) {
        *d++ = *s;
        if (s[0] == '\\' && s[1] == '\\') {
            s++;
        }
        s++;
    }
    while (s != d) {
        *d++ = 0;
    }
}

/*
================
FileMgr::open_file

Opens a file for reading, in the archive or on the disc. Returns the number of its handle, or -1. flags isn't looked at.
================
*/
int FileMgr::open_file(char *filename_p, fm_flags_e flags)
{
    int handle = -1;
    char *nob_name_p;

    strupr(filename_p);

    strip_double_slashes(filename_p);

    nob_name_p = is_it_a_nob(filename_p);

    if (nob_name_p) {
        nob_file_s *nob_file_p;

        nob_file_p = open_nob_file_no_shutdown(main_nob_p, nob_name_p);

        if (nob_file_p) {
            handle = get_free_handle();
            fm_handle_s *const handle_p = &m_file_handles[handle];    // our name
            handle_p->flags |= FMH_FLAG_NOB;
            handle_p->nob_file_p = nob_file_p;
        }
    } else {
        filename_p = get_psx2_filename(filename_p, NULL);

        sceCdDiskReady(0);
        cdvd_pre_sync();

        handle = get_free_handle();
        fm_handle_s *const handle_p = &m_file_handles[handle];    // our name

        filename_p += 7;    // without "cdrom0:"

        if (!sceCdSearchFile(&handle_p->cdvd_handle.cdvd_handle, filename_p)) {
            printf("'FileMgr::open_file' Failed To Open '%s'\n", filename_p);
            free_handle(handle);
            handle = -1;
        } else {
            handle_p->cdvd_handle.sector_p = &sector_buffers[handle * 2048];

            handle_p->cdvd_handle.pos_in_sector_p = NULL;
            handle_p->cdvd_handle.left_in_sector = 0;
            handle_p->cdvd_handle.length = handle_p->cdvd_handle.cdvd_handle.size;
            handle_p->cdvd_handle.seek_sector = handle_p->cdvd_handle.cdvd_handle.lsn;
            handle_p->cdvd_handle.lsn = handle_p->cdvd_handle.cdvd_handle.lsn;
        }
    }

    if (handle != -1) {
        m_file_handles[handle].size = _get_file_size(handle);
    }

    return handle;
}

/*
================
FileMgr::read_file

Reads bytes from where the file stands. Returns how many there were.
================
*/
int FileMgr::read_file(int handle, void *buffer_p, int num_bytes)
{
    return real_read_file(handle, buffer_p, num_bytes);
}

/*
================
FileMgr::real_read_file

The same for read_file and for the archive: first what is left in the file's buffer, then whole sectors straight to where they shall go, and then
the start of one more sector by way of the buffer.
================
*/
int FileMgr::real_read_file(int handle, void *buffer_p, int num_bytes)
{
    fm_handle_s &the_handle = m_file_handles[handle];

    if (num_bytes == 0 || the_handle.pos < 0) {
        return 0;
    }

    if (the_handle.pos + num_bytes > the_handle.size) {
        num_bytes = the_handle.size - the_handle.pos;
    }

    if (the_handle.nob_file_p) {
        int ret_size = read_nob_file(buffer_p, num_bytes, 1, the_handle.nob_file_p);
        the_handle.pos += ret_size;
        return ret_size;
    } else {
        char *address_p;
        int ret_size;
        u_int sectors;
        u_int sectors_in_bytes;
        u_int remainder;

        address_p = (char *) buffer_p;
        ret_size = num_bytes;

        if (the_handle.cdvd_handle.pos_in_sector_p) {
            if (the_handle.cdvd_handle.left_in_sector >= num_bytes) {
                if (num_bytes == 1) {
                    *address_p = *the_handle.cdvd_handle.pos_in_sector_p;
                } else {
                    memcpy(address_p, the_handle.cdvd_handle.pos_in_sector_p, num_bytes);
                }
                the_handle.cdvd_handle.left_in_sector -= num_bytes;
                if (the_handle.cdvd_handle.left_in_sector) {
                    the_handle.cdvd_handle.pos_in_sector_p += num_bytes;
                } else {
                    the_handle.cdvd_handle.pos_in_sector_p = NULL;
                }
                the_handle.pos += num_bytes;
                return num_bytes;
            }

            if (the_handle.cdvd_handle.left_in_sector == 1) {
                *address_p = *the_handle.cdvd_handle.pos_in_sector_p;
            } else {
                memcpy(address_p, the_handle.cdvd_handle.pos_in_sector_p, the_handle.cdvd_handle.left_in_sector);
            }
            num_bytes -= the_handle.cdvd_handle.left_in_sector;
            address_p += the_handle.cdvd_handle.left_in_sector;
            the_handle.pos += the_handle.cdvd_handle.left_in_sector;

            the_handle.cdvd_handle.pos_in_sector_p = NULL;
            the_handle.cdvd_handle.left_in_sector = 0;
        }

        sectors = num_bytes / 2048;
        sectors_in_bytes = sectors * 2048;
        remainder = num_bytes - sectors_in_bytes;

        if (sectors) {
            if (multistream_load) {
                if ((u_int) address_p & 63) {    // the sound's server can only write to such an address
                    printf("###MISALIGNED###\n");

                    SOUND_InitWaitUpdate();
                    SOUND_FlushIOPCommand(0);
                    for (int i = 0; i < sectors; i++) {
                        int file_id;
                        int load_stream;

                        FlushCache(0);
                        file_id = SOUND_SetFileInfo(-1, the_handle.cdvd_handle.seek_sector, 2048, 1, 0);
                        SOUND_FlushIOPCommand(0);
                        load_stream = SOUND_LoadFile(SOUND_DEST_EE, SOUND_ANY_STREAM, file_id, (u_int) sector_buffer);
                        SOUND_FlushIOPCommand(0);
                        SOUND_WaitForFileToLoad(load_stream, 1);
                        SOUND_FreeFileID(file_id);
                        SOUND_FlushIOPCommand(0);
                        FlushCache(0);

                        memcpy(address_p, sector_buffer, 2048);
                        address_p += 2048;
                        the_handle.cdvd_handle.seek_sector++;
                    }
                    SOUND_CloseWaitUpdate();
                    SOUND_FlushIOPCommand(0);
                } else {
                    int file_id;
                    int load_stream;

                    FlushCache(0);
                    file_id = SOUND_SetFileInfo(-1, the_handle.cdvd_handle.seek_sector, sectors_in_bytes, 1, 0);
                    SOUND_FlushIOPCommand(0);
                    load_stream = SOUND_LoadFile(SOUND_DEST_EE, SOUND_ANY_STREAM, file_id, (u_int) address_p);
                    SOUND_FlushIOPCommand(0);
                    SOUND_WaitForFileToLoad(load_stream, 0);
                    SOUND_FreeFileID(file_id);
                    SOUND_FlushIOPCommand(0);
                    FlushCache(0);

                    the_handle.cdvd_handle.seek_sector += sectors;
                    address_p += sectors_in_bytes;
                }
            } else {
                cdvd_pre_sync();
                do {
                    sceCdRead(the_handle.cdvd_handle.seek_sector, sectors, address_p, &m_read_mode);
                } while (cdvd_post_sync());
                the_handle.cdvd_handle.seek_sector += sectors;
                address_p += sectors_in_bytes;
                cdvd_post_sync();
            }
        }

        if (remainder) {
            if (multistream_load) {
                int file_id;
                int load_stream;

                FlushCache(0);
                file_id = SOUND_SetFileInfo(-1, the_handle.cdvd_handle.seek_sector, 2048, 1, 0);
                SOUND_FlushIOPCommand(0);
                load_stream = SOUND_LoadFile(SOUND_DEST_EE, SOUND_ANY_STREAM, file_id, (u_int) the_handle.cdvd_handle.sector_p);
                SOUND_FlushIOPCommand(0);
                SOUND_WaitForFileToLoad(load_stream, 0);
                SOUND_FreeFileID(file_id);
                SOUND_FlushIOPCommand(0);
                FlushCache(0);
            } else {
                cdvd_pre_sync();
                do {
                    sceCdRead(the_handle.cdvd_handle.seek_sector, 1, the_handle.cdvd_handle.sector_p, &m_read_mode);
                } while (cdvd_post_sync());
            }
            the_handle.cdvd_handle.seek_sector++;

            if (remainder == 1) {
                *address_p = *the_handle.cdvd_handle.sector_p;
            } else {
                memcpy(address_p, the_handle.cdvd_handle.sector_p, remainder);
            }
            the_handle.cdvd_handle.pos_in_sector_p = the_handle.cdvd_handle.sector_p + remainder;
            the_handle.cdvd_handle.left_in_sector = 2048 - remainder;
        } else {
            the_handle.cdvd_handle.pos_in_sector_p = NULL;
            the_handle.cdvd_handle.left_in_sector = 0;
        }

        the_handle.pos += num_bytes;
        return ret_size;
    }
}

/*
================
FileMgr::close_file

Closes a file. BUG: there is no return, so the result is whatever free_handle left in the register.
================
*/
int FileMgr::close_file(int handle)
{
    fm_handle_s &the_handle = m_file_handles[handle];

    if (the_handle.nob_file_p) {
        close_nob_file(the_handle.nob_file_p);
    } else {
        the_handle.cdvd_handle.sector_p = NULL;
    }

    free_handle(handle);
}

/*
================
FileMgr::_get_file_size

Returns the size of a file from the archive's table or the disc's.
================
*/
int FileMgr::_get_file_size(int handle)
{
    fm_handle_s &the_handle = m_file_handles[handle];

    if (the_handle.nob_file_p) {
        return the_handle.nob_file_p->size_in_bytes;
    }

    return the_handle.cdvd_handle.cdvd_handle.size;
}

/*
================
FileMgr::tell_file

Returns where in the file we are, or -1 if that is outside of it.
================
*/
int FileMgr::tell_file(int handle)
{
    fm_handle_s *const handle_p = &m_file_handles[handle];    // our name
    int pos;

    pos = handle_p->pos;

    if (pos < 0 || pos > handle_p->size) {
        return -1;
    }

    return pos;
}

/*
================
FileMgr::seek_file

Goes to another place in the file; where is one of SEEK_... On the disc this reads the sector with the new place into the file's buffer.
Returns 0, or -1 if the place is outside of the file.
================
*/
int FileMgr::seek_file(int handle, int offset, int where)
{
    fm_handle_s &the_handle = m_file_handles[handle];
    int new_pos;

    new_pos = the_handle.pos;
    switch (where) {
        case SEEK_SET:
            new_pos = offset;
            break;

        case SEEK_CUR:
            new_pos += offset;
            break;

        case SEEK_END:
            new_pos = the_handle.size - 1 + offset;
            break;

        default:
            SHUT_DOWN("Illegal Seek Mode in 'FileMgr::seek_file'", 1046)
            break;
    }

    if (new_pos == the_handle.pos) {
        return 0;
    }
    if (new_pos < 0 || new_pos > the_handle.size) {
        return -1;
    }

    if (the_handle.nob_file_p) {
        int err = -1;

        switch (where) {
            case SEEK_SET:
                err = seek_nob_file_absolute(offset, the_handle.nob_file_p);
                break;

            case SEEK_CUR:
                err = seek_nob_file_relative(offset, the_handle.nob_file_p);
                break;

            case SEEK_END:
                err = seek_nob_file_from_end(offset, the_handle.nob_file_p);
                break;
        }

        if (err) {
            return -1;
        }
        the_handle.pos = new_pos;
    } else {
        int new_sector;

        the_handle.pos = new_pos;
        new_sector = new_pos / 2048;

        the_handle.cdvd_handle.seek_sector = the_handle.cdvd_handle.cdvd_handle.lsn + new_sector;
        the_handle.cdvd_handle.left_in_sector = 2048 - (new_pos - new_sector * 2048);

        if (the_handle.cdvd_handle.left_in_sector != 2048) {
            if (multistream_load) {
                int file_id;
                int load_stream;

                FlushCache(0);
                file_id = SOUND_SetFileInfo(-1, the_handle.cdvd_handle.seek_sector, 2048, 1, 0);
                SOUND_FlushIOPCommand(0);
                load_stream = SOUND_LoadFile(SOUND_DEST_EE, SOUND_ANY_STREAM, file_id, (u_int) the_handle.cdvd_handle.sector_p);
                SOUND_FlushIOPCommand(0);
                SOUND_WaitForFileToLoad(load_stream, 0);
                SOUND_FreeFileID(file_id);
                SOUND_FlushIOPCommand(0);
                FlushCache(0);
            } else {
                cdvd_pre_sync();
                do {
                    sceCdRead(the_handle.cdvd_handle.seek_sector, 1, the_handle.cdvd_handle.sector_p, &m_read_mode);
                } while (cdvd_post_sync());
            }
            the_handle.cdvd_handle.seek_sector++;
            the_handle.cdvd_handle.pos_in_sector_p = the_handle.cdvd_handle.sector_p + the_handle.pos % 2048;
        } else {
            the_handle.cdvd_handle.pos_in_sector_p = NULL;
        }
    }

    return 0;
}

/*
================
FileMgr::write_file

There is nothing to write to on the PS2. BUG: there is no return.
================
*/
int FileMgr::write_file(int handle, void *buffer_p, int size)
{
    shut_down_game("Can't Write Out File In Master Build");
}

/*
================
FileMgr::load_file_pre_alloc

Reads a whole file into memory that the caller has. Returns its size, or 0.
================
*/
int FileMgr::load_file_pre_alloc(char *filename_p, void *data_p)
{
    int file_handle;
    int filesize;

    strupr(filename_p);

    strip_double_slashes(filename_p);

    file_handle = open_file(filename_p, FM_READ_ONLY);
    if (file_handle < 0) {
        return 0;
    }

    filesize = get_file_size(file_handle);

    if (read_file(file_handle, data_p, filesize) != filesize) {
        close_file(file_handle);
        return 0;
    }

    close_file(file_handle);
    return filesize;
}

/*
================
FileMgr::load_file

Reads a whole file into new memory; *data_pp gets the address. header says that the first 16 bytes are left out. Returns the size, or 0.
The memory gets the file's name, unless the caller gives another one: then it gets none.
================
*/
int FileMgr::load_file(char *filename_p, lbool header, void **data_pp, char *heap_mem_name_p)
{
    int file_handle;
    int filesize;
    ubyte *data_p;

    strupr(filename_p);

    strip_double_slashes(filename_p);

    file_handle = open_file(filename_p, FM_READ_ONLY);
    if (file_handle < 0) {
        return 0;
    }

    filesize = get_file_size(file_handle);

    if (header) {
        header_s skip_header;
        read_file(file_handle, &skip_header, sizeof(skip_header));
        filesize -= sizeof(skip_header);
    }

    if (heap_mem_name_p) {
        data_p = (ubyte *) dbg_malloc(0, filesize, 1264, __FILE__, NULL);
    } else {
        data_p = (ubyte *) dbg_malloc(64, filesize, 1287, __FILE__, filename_p);
    }

    if (!data_p) {
        close_file(file_handle);
        printf("\n\n\nUnable to allocate %d bytes for file '%s'!\n", filesize, filename_p);
        return 0;
    }

    if (read_file(file_handle, data_p, filesize) != filesize) {
        close_file(file_handle);
        printf("Error loading data for file '%s'!", filename_p);
        return 0;
    }

    close_file(file_handle);

    *data_pp = data_p;

    return filesize;
}

/*
================
sync_loading

Waits, picture by picture, until the sound's server has finished with the disc.
================
*/
void sync_loading(int load_stream)
{
    SOUND_STREAM_INFO buffer;
    SOUND_STREAM_INFO *StreamInfo = &buffer;

    do {
        SOUND_GetStreamInfo(load_stream, StreamInfo);
        SOUND_FlushIOPCommand(0);

        while (sceGsSyncV(0) == 1) {
        }
    } while (StreamInfo->CDStatus != 1);
}

/*
================
print_checksum

Prints the sum of all bytes, for the programmers: the I/O processor printed its own to compare.
================
*/
void print_checksum(unsigned int *buffer_p, int size)
{
    unsigned char *ptr1 = (unsigned char *) buffer_p;
    unsigned int checksum = 0;
    int i;

    for (i = 0; i < size; i++) {
        checksum += *ptr1++;
    }
    printf("EE - checksum %x\n", checksum);
}

FileMgr file_mgr;

char sector_buffers[10240];

char sector_buffer[2048];

/*
================
start_load_timer

Measured how long loading takes. Empty in the release, as the next three.
================
*/
void start_load_timer()
{
}

/*
================
stop_load_timer

Empty in the release.
================
*/
void stop_load_timer(char *string_p)
{
}

/*
================
enable_multistream

Empty in the release: multistream_load is always set.
================
*/
void enable_multistream()
{
}

/*
================
disable_multistream

Empty in the release.
================
*/
void disable_multistream()
{
}
