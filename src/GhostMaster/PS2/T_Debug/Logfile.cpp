// Logfile.cpp -- a log file on the development computer

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "logging.h"

/*
================
Logfile::Logfile

Opens the log file with this name.
================
*/
Logfile::Logfile(char *filename)
{
    m_logfile_handle = -1;
    init(filename);
}

/*
================
Logfile::~Logfile

Closes the log file if it is still open.
================
*/
Logfile::~Logfile()
{
    shutdown();
}

/*
================
Logfile::init

Creates the log file. The release only makes the first lines of it and writes them nowhere.
================
*/
void Logfile::init(char *filename)
{
    sprintf(m_log_filename, "%s%s", "", filename);
    m_logfile_handle = sceOpen(m_log_filename, SCE_WRONLY | SCE_CREAT);
    if (m_logfile_handle < 0) {
        shut_down_game("Unable to create logfile");
    }

    LOG_TEXT("+-------------------------------------+", 99)
    LOG_TEXT("|              MAGE LOG               |", 100)
    LOG_TEXT("+-------------------------------------+\n", 101)
    LOG_FORMAT(102, "Built on %s  %s", "May  7 2004", "14:48:18")    // __DATE__ and __TIME__ when this file was compiled
}

/*
================
Logfile::flush

Does nothing on this platform.
================
*/
void Logfile::flush()
{
}

/*
================
Logfile::shutdown

Closes the log file if it is open.
================
*/
void Logfile::shutdown()
{
    if (m_logfile_handle >= 0) {
        LOG_TEXT("Shutting down logfile...", 130)
        sceClose(m_logfile_handle);
        m_logfile_handle = -1;
    }
}

/*
================
Logfile::write_string

Writes the text to the log file, if open, and to the console.
================
*/
void Logfile::write_string(char *string_p)
{
    if (m_logfile_handle >= 0) {
        sceWrite(m_logfile_handle, string_p, strlen(string_p));
    }
    printf(string_p);
}
