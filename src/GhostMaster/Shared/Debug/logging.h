// logging.h -- lines for the programmers' log, and stopping the game with a message. The names of these macros are ours; the records show what they do
#ifndef LOGGING_H
#define LOGGING_H

// Puts a line for the log together, with the place in the source. The release doesn't write it anywhere
#define LOG_TEXT(text, line) \
    { \
        char bum[1024]; \
        sprintf(bum, "%s(%i) : %s\r\n", __FILE__, line, text); \
    }

// The same with values in the text, as for printf
#define LOG_FORMAT(line, format, args...) \
    { \
        char arse[1024]; \
        sprintf(arse, format, ## args); \
        LOG_TEXT(arse, line) \
    }

// Stops the game with a message
#define SHUT_DOWN(text, line) \
    { \
        LOG_FORMAT(line, "%s\n", text) \
        shut_down_game(text); \
    }

// The same with values in the message, as for printf
#define SHUT_DOWN_WITH(line, format, args...) \
    { \
        char shut_down_message[1024]; \
        sprintf(shut_down_message, format, ## args); \
        SHUT_DOWN(shut_down_message, line) \
    }

#endif
