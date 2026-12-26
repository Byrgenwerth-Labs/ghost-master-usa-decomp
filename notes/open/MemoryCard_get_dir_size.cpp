// MemoryCard::get_dir_size, GhostMaster/PS2/T_Managers/MemCard.cpp, 432 bytes. OPEN. Below is a form that matches (108 instructions), but it is contrived, so it doesn't count:
// 1. The empty `if` with the opposite test in an `else if` behind it. The original makes the comparison (andi 0xA0 at 0x2147FC), but the second condition is a guess.
//    More natural loops all differ: the body inside the `if`, `continue`, one mask 0xA0, one condition, the test negated: 41 of 115 or 51 of 109 instructions.
//    `if (!(a & 0x80) && !(a & 0x20)) { break; }` alone: 51 of 109, ours keeps a pointer that goes up by 64. With `else { break; }` 51 as well, with a test for each bit 7 of 111.
// 2. `size = 0`, which nobody reads. Without it the three zeroes in front of the loop stand in another order (0x2147B0, 3 of 108): the compiler then compares num_files_added
//    instead of i with max_entries, as both are 0. With another variable that is 0 before them and used later it takes that one, and the 0 disappears.
// It stands behind lbool MemoryCard::ext_exists(char *ext_with_dot_p).

/*
================
MemoryCard::get_dir_size

The room in bytes that a directory with its files takes on the card. A file takes whole clusters of 1 KB, and each of them half a cluster
in the directory. 0 when there is no memory for the list
================
*/
ulong MemoryCard::get_dir_size(int port, int slot, char *path_p, int max_entries)
{
    char name[64];
    sceMcTblGetDir *entry_p;
    ulong size = 0;
    int num_files_added;
    int num_clusters;
    float fp_clusters;

    entry_p = (sceMcTblGetDir *) dbg_malloc(64, max_entries * sizeof(sceMcTblGetDir), 1315, __FILE__, "Dir");
    if (!entry_p) {
        return 0;
    }
    memset(entry_p, 0, max_entries * sizeof(sceMcTblGetDir));
    set_port_and_slot(port, slot);
    update(1);
    sprintf(name, "%s%s/*", m_product_code, path_p);
    sceMcGetDir(m_port, m_slot, name, 0, max_entries, entry_p);
    sync(1);
    num_files_added = 0;
    num_clusters = 0;
    for (int i = 0; i < max_entries; i++) {
        ulong a = entry_p[i].AttrFile;

        if (!a) {
            break;
        }
        if ((a & 0x80) || (a & 0x20)) {
            // nothing: a guess
        } else if (!(a & 0x80) && !(a & 0x20)) {
            break;
        }
        num_clusters += (entry_p[i].FileSizeByte + 1023) / 1024;
        num_files_added++;
    }
    fp_clusters = (float) num_clusters;
    fp_clusters = fp_clusters + ((float) num_files_added + 1.0f) * 0.5f + 2.0f;
    size = (int) fp_clusters * 1024;
    dbg_free(entry_p);
    return size;
}
