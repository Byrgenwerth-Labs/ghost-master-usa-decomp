// App.cpp -- the program on the PS2: starts the console's second processor with its modules, then does what BaseApp does

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

App the_app;

/*
================
App::init

Starts the I/O processor, the disc drive, the heaps, the modules, the sound and the files, and then what is the same on every machine.
================
*/
lbool App::init(char *command_line)
{
    set_root_dir("cdrom0:\\");

    sceSifInitRpc(0);
    reboot_iop();
    sceSifInitIopHeap();

    sceCdInit(0);
    sceCdMmode(2);    // a DVD
    sceCdDiskReady(0);
    sceFsReset();

    init_heap_manager();
    init_modules();

    sound_mgr.init();
    file_mgr.init();

    if (!BaseApp::init(command_line)) {
        return 0;
    }

    return 1;
}

/*
================
App::execute

Does one round of the main loop. Returns 0 when the program shall end.
================
*/
lbool App::execute()
{
    if (!BaseApp::execute()) {
        return 0;
    }

    return 1;
}

/*
================
App::shutdown

Ends the program.
================
*/
lbool App::shutdown()
{
    if (!BaseApp::shutdown()) {
        return 0;
    }

    return 1;
}

/*
================
App::load_module

Loads a module of the I/O processor from the folder IOP on the disc. Without it nothing works, so an error stops the program here for good.
================
*/
void App::load_module(char *name_p)
{
    char full_name[256];
    int error;
    char *root_dir;    // our name

    root_dir = get_root_dir();

    sprintf(full_name, "%sIOP\\%s", root_dir, name_p);

    error = sceSifLoadModule(full_name, 0, NULL);
    if (error < 0) {
        printf("Load Module Error With '%s'\n", full_name);

        switch (error) {
            case -SCE_EBINDMISS:
                printf("SCE_EBINDMISS\n");
                break;

            case -SCE_ECALLMISS:
                printf("SCE_ECALLMISS\n");
                break;

            case -SCE_ETYPEMISS:
                printf("SCE_ETYPEMISS\n");
                break;

            case -SCE_ELOADMISS:
                printf("SCE_ETYPEMISS\n");    // BUG: the name of the one before
                break;

            case -SCE_EVERSIONMISS:
                printf("SCE_EVERSIONMISS\n");
                break;

            default:
                printf("Unknown Error %08x\n", error);
                break;
        }

        while (1) {
        }
    }
}

/*
================
App::load_module_pri

As load_module, but gives the module the priorities of its two threads.
================
*/
void App::load_module_pri(char *name_p, int pri1, int pri2)
{
    char full_name[256];
    int error;
    char args[256];
    char *root_dir;    // our name

    root_dir = get_root_dir();

    sprintf(full_name, "%sIOP\\%s", root_dir, name_p);

    sprintf(args, "thpri=%d,%d", pri1, pri2);

    error = sceSifLoadModule(full_name, strlen(args) + 1, args);
    if (error < 0) {
        printf("Load Module Error With '%s'\n", full_name);

        switch (error) {
            case -SCE_EBINDMISS:
                printf("SCE_EBINDMISS\n");
                break;

            case -SCE_ECALLMISS:
                printf("SCE_ECALLMISS\n");
                break;

            case -SCE_ETYPEMISS:
                printf("SCE_ETYPEMISS\n");
                break;

            case -SCE_ELOADMISS:
                printf("SCE_ETYPEMISS\n");    // BUG: the name of the one before
                break;

            case -SCE_EVERSIONMISS:
                printf("SCE_EVERSIONMISS\n");
                break;

            default:
                printf("Unknown Error %08x\n", error);
                break;
        }

        while (1) {
        }
    }
}

/*
================
App::reboot_iop

Restarts the I/O processor with the system modules from the disc, and waits until it is ready.
================
*/
void App::reboot_iop()
{
    bool monkey = false;    // has it failed at least once?
    char *root_dir;
    char name[256];

    root_dir = get_root_dir();

    printf("RootDir = %s\n", root_dir);

    sprintf(name, "%sIOP\\%s", root_dir, "IOPRP280.IMG;1");

    while (!sceSifRebootIop(name)) {
        monkey = true;
    }
    while (!sceSifSyncIop()) {
    }

    sceSifInitRpc(0);

    if (monkey) {
        printf("iop reset error , With '%s''\n", name);
    }
}

/*
================
App::init_modules

Loads the modules of the I/O processor: controllers, USB, sound, memory cards, streams and keyboard.
================
*/
void App::init_modules()
{
    load_module("SIO2MAN.IRX;1");
    load_module("PADMAN.IRX;1");

    load_module("USBD.IRX;1");
    load_module("LIBSD.IRX;1");
    load_module("SDRDRV.IRX;1");

    load_module("MCMAN.IRX;1");
    load_module("MCSERV.IRX;1");

    load_module("STREAM.IRX;1");

    load_module("USBKEYBD.IRX;1");
}

/*
================
App::process_command_line

Reads the program's arguments. The PS2 has none of its own.
================
*/
void App::process_command_line(char *command_line_p)
{
    BaseApp::process_command_line(command_line_p);
}
