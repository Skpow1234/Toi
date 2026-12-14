/*
 * chakai_fake - a scripted stand-in for Chakai's runtime, for the unit tests.
 *
 * It replaces only what Chakai does at run time: the loop (init, first frame, then message ->
 * update -> view, stop after a quit command) and the frame buffer behind ChakaiView. Message
 * and command types (ChakaiMsg, ChakaiCmd, KuchiKey, KUCHI_MOD_*) come from the real
 * <chakai/chakai.h> and the real chakai_cmd_* functions are used; no terminal is opened.
 *
 * The fake defines the public chakai_view_* functions itself (the real ones live in Chakai's
 * chakai_view.c, which is not linked into the tests: a static library only contributes the
 * objects the program references, and nothing in Toi references chakai_run). Fakes replace
 * behavior, never headers. If a future Chakai tag adds another public chakai_view_* function
 * that Toi calls, add it here.
 *
 * Script syntax (space-separated tokens):
 *   up down left right tab enter esc home end pgup pgdn bs del f5 space   named keys
 *   <one character>                                                a character key, e.g. j or Y
 *   ctrl+<token> alt+<token> shift+<token>                         modifiers, e.g. ctrl+c
 *   U+00E9 U+65E5                                                  a character by Unicode scalar value (hex)
 *   type:hello                                                     one character key per UTF-8 character
 *   resize:80x24                                                   a resize message (also resizes the fake terminal)
 *   tick:7                                                         a tick message with id 7
 */
#ifndef TOI_TEST_CHAKAI_FAKE_H
#define TOI_TEST_CHAKAI_FAKE_H

#include <chakai/chakai.h>

#include <stddef.h>
#include <stdint.h>

#define CF_FRAME_CAP 65536

typedef struct {
    ChakaiProgram prog;
    int cols;                   /* the fake terminal size */
    int rows;
    irodori_color_level level;
    int started;
    int quit;                   /* a quit command was returned: no further messages are delivered */
    int updates;                /* update() calls */
    int dropped;                /* messages fed after the quit command */
    int frames;                 /* frames drawn (the first one included) */
    int view_err;               /* first chakai_view_* failure of the last frame, 0 if none */
    ChakaiCmdType last_cmd;     /* type of the command returned by the last update */
    char frame[CF_FRAME_CAP];   /* the last frame, NUL-terminated */
    size_t frame_len;
} CfRun;

ChakaiMsg cf_key(KuchiKey key, unsigned mods);
ChakaiMsg cf_char(uint32_t codepoint, unsigned mods);
ChakaiMsg cf_resize(int cols, int rows);
ChakaiMsg cf_tick(int id);

/* Start the program like chakai_run does: init (if any), then draw the first frame. */
void cf_start(CfRun *r, const ChakaiProgram *prog, int cols, int rows, irodori_color_level level);

/* Deliver one message: update, then redraw unless the command was quit. Returns 1 if it was
 * delivered, 0 if it was dropped because the program already quit. */
int cf_feed(CfRun *r, const ChakaiMsg *msg);

/* Feed a whole script. Returns the number of messages in the script (dropped ones included), or
 * -1 on a malformed token (messages before the bad token have been fed). */
int cf_script(CfRun *r, const char *script);

/* Draw a frame for the current model without delivering a message (what a redraw would show). */
void cf_redraw(CfRun *r);

/* Copy `s` into out with ESC shown as "\e" and other control bytes as \xNN (for messages). */
void cf_visible(const char *s, char *out, size_t cap);

#endif /* TOI_TEST_CHAKAI_FAKE_H */
