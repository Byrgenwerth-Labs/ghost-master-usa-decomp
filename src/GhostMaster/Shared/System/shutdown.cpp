// shutdown.cpp -- stops the game with a message on the screen after an error

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "RenderMgr.h"

lbool shutting_down = 0;

/*
================
shut_down_game

Stops the game for good: writes the message to the console and shows it on the screen with the debug information, without end.
An error while it does so ends the program
================
*/
void shut_down_game(char *message_p)
{
    if (shutting_down) {
        exit(1);
    } else {
        shutting_down = 1;

        printf("***************************************\n");
        printf("*              SHUT DOWN\n");
        printf("***************************************\n");
        printf("%s\n", message_p);
        printf("***************************************\n");

        dbg_mallocs_to_file();

        while (true) {
            input_mgr.execute();

            Vif1_packet &vif1_dma = render_mgr.get_vif1_dma();    // our name
            vif1_dma.start_packet((ulong *) render_mgr.get_current_buffer(), render_mgr.get_dma_qwc());

            dbg_printf(message_p);
            dbg_printf("\n\n");
            print_debug_info();

            vif1_dma.end_packet();
            vif1_dma.send_packet_vif1(true);

            display_mgr.swap_buffers(1);
        }
    }
}
