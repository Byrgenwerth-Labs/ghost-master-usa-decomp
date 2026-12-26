// main.cpp -- where the game begins

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

char command_line[1024];

/*
================
main

Joins the arguments to one line for the_app, then runs the game for ever. argv is an array of texts, declared as numbers
================
*/
int main(int argc, int *argv)
{
    for (int i = 1; i < argc; i++) {
        strcat(command_line, (char *) argv[i]);
        strcat(command_line, " ");
    }

    the_app.init(command_line);
    while (true) {
        the_app.execute();
    }
}
