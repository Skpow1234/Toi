#include "chakai_fake.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- the frame buffer behind ChakaiView (replaces Chakai's chakai_view.c) --------------------- */

struct ChakaiView {
    char               *data;
    size_t              cap;
    size_t              len;
    int                 err;
    int                 cols;
    int                 rows;
    irodori_color_level level;
};

int chakai_view_append(ChakaiView *v, const char *s, size_t len)
{
    if (v == NULL) {
        return CHAKAI_ERR_ARG;
    }
    if (v->err != 0) {
        return v->err;
    }
    if (s == NULL && len != 0) {
        v->err = CHAKAI_ERR_ARG;
        return v->err;
    }
    if (len > v->cap - 1 - v->len) {
        v->err = CHAKAI_ERR_TOO_LONG;
        return v->err;
    }
    if (len != 0) {
        memcpy(v->data + v->len, s, len);
        v->len += len;
    }
    v->data[v->len] = '\0';
    return CHAKAI_OK;
}

int chakai_view_puts(ChakaiView *v, const char *s)
{
    if (v == NULL) {
        return CHAKAI_ERR_ARG;
    }
    if (s == NULL) {
        if (v->err == 0) {
            v->err = CHAKAI_ERR_ARG;
        }
        return v->err;
    }
    return chakai_view_append(v, s, strlen(s));
}

void chakai_view_size(const ChakaiView *v, int *cols, int *rows)
{
    if (cols != NULL) {
        *cols = v != NULL ? v->cols : 0;
    }
    if (rows != NULL) {
        *rows = v != NULL ? v->rows : 0;
    }
}

irodori_color_level chakai_color_level_to_irodori(KuchiColorLevel level)
{
    switch (level) {
    case KUCHI_COLOR_16:   return IRODORI_COLOR_16;
    case KUCHI_COLOR_256:  return IRODORI_COLOR_256;
    case KUCHI_COLOR_TRUE: return IRODORI_COLOR_TRUE;
    case KUCHI_COLOR_NONE:
    default:               return IRODORI_COLOR_NONE;
    }
}

irodori_color_level chakai_view_color_level(const ChakaiView *v)
{
    return v != NULL ? v->level : IRODORI_COLOR_NONE;
}

int chakai_view_append_styled(ChakaiView *v, const char *text, IrodoriStyle style)
{
    char tmp[4096];
    int n;

    if (v == NULL) {
        return CHAKAI_ERR_ARG;
    }
    if (text == NULL) {
        v->err = CHAKAI_ERR_ARG;
        return v->err;
    }
    n = irodori_render(tmp, sizeof tmp, text, style, v->level);
    if (n < 0) {
        v->err = CHAKAI_ERR_TOO_LONG;
        return v->err;
    }
    return chakai_view_append(v, tmp, (size_t)n);
}

/* ---- messages ---------------------------------------------------------------------------------- */

ChakaiMsg cf_key(KuchiKey key, unsigned mods)
{
    ChakaiMsg m;

    memset(&m, 0, sizeof m);
    m.type = CHAKAI_MSG_KEY;
    m.key = key;
    m.mods = mods;
    return m;
}

ChakaiMsg cf_char(uint32_t codepoint, unsigned mods)
{
    ChakaiMsg m = cf_key(KUCHI_KEY_CHAR, mods);

    m.codepoint = codepoint;
    return m;
}

ChakaiMsg cf_tick(int id)
{
    ChakaiMsg m;

    memset(&m, 0, sizeof m);
    m.type = CHAKAI_MSG_TICK;
    m.id = id;
    return m;
}

ChakaiMsg cf_resize(int cols, int rows)
{
    ChakaiMsg m;

    memset(&m, 0, sizeof m);
    m.type = CHAKAI_MSG_RESIZE;
    m.cols = cols;
    m.rows = rows;
    return m;
}

/* ---- the scripted loop ------------------------------------------------------------------------- */

void cf_redraw(CfRun *r)
{
    ChakaiView v;

    v.data = r->frame;
    v.cap = sizeof r->frame;
    v.len = 0;
    v.err = 0;
    v.cols = r->cols;
    v.rows = r->rows;
    v.level = r->level;
    r->frame[0] = '\0';
    if (r->prog.view != NULL) {
        r->prog.view(r->prog.model, &v);
    }
    r->frame_len = v.len;
    r->view_err = v.err;
    r->frames++;
}

void cf_start(CfRun *r, const ChakaiProgram *prog, int cols, int rows, irodori_color_level level)
{
    memset(r, 0, sizeof *r);
    r->prog = *prog;
    r->cols = cols;
    r->rows = rows;
    r->level = level;
    r->started = 1;
    if (r->prog.init != NULL) {
        r->prog.init(r->prog.model);
    }
    cf_redraw(r);
}

int cf_feed(CfRun *r, const ChakaiMsg *msg)
{
    ChakaiCmd cmd;

    if (r->quit) {
        r->dropped++;
        return 0;
    }
    if (msg->type == CHAKAI_MSG_RESIZE) { /* the terminal already has the new size when update runs */
        r->cols = msg->cols;
        r->rows = msg->rows;
    }
    memset(&cmd, 0, sizeof cmd);
    r->prog.update(r->prog.model, msg, &cmd);
    r->updates++;
    r->last_cmd = cmd.type;
    if (cmd.type == CHAKAI_CMD_QUIT) {
        r->quit = 1; /* no further frame is drawn after a quit command */
        return 1;
    }
    cf_redraw(r);
    return 1;
}

static const struct {
    const char *name;
    KuchiKey key;
} k_named[] = {
    {"up", KUCHI_KEY_UP},         {"down", KUCHI_KEY_DOWN},   {"left", KUCHI_KEY_LEFT},
    {"right", KUCHI_KEY_RIGHT},   {"tab", KUCHI_KEY_TAB},     {"enter", KUCHI_KEY_ENTER},
    {"esc", KUCHI_KEY_ESC},       {"home", KUCHI_KEY_HOME},   {"end", KUCHI_KEY_END},
    {"pgup", KUCHI_KEY_PAGE_UP},  {"pgdn", KUCHI_KEY_PAGE_DOWN}, {"bs", KUCHI_KEY_BACKSPACE},
    {"del", KUCHI_KEY_DELETE},    {"f5", KUCHI_KEY_F5},
};

/* Decode one UTF-8 character at s (valid, NUL-terminated input); returns its length or 0. */
static int decode_utf8(const unsigned char *s, uint32_t *cp)
{
    int len;
    int i;

    if (s[0] < 0x80) {
        *cp = s[0];
        return 1;
    }
    if ((s[0] & 0xE0) == 0xC0) {
        len = 2;
        *cp = s[0] & 0x1Fu;
    } else if ((s[0] & 0xF0) == 0xE0) {
        len = 3;
        *cp = s[0] & 0x0Fu;
    } else if ((s[0] & 0xF8) == 0xF0) {
        len = 4;
        *cp = s[0] & 0x07u;
    } else {
        return 0;
    }
    for (i = 1; i < len; i++) {
        if ((s[i] & 0xC0) != 0x80) {
            return 0;
        }
        *cp = (*cp << 6) | (s[i] & 0x3Fu);
    }
    return len;
}

static int feed_text(CfRun *r, const char *text)
{
    const unsigned char *p = (const unsigned char *)text;
    int n = 0;

    while (*p != '\0') {
        uint32_t cp = 0;
        int k = decode_utf8(p, &cp);
        ChakaiMsg m;

        if (k == 0) {
            return -1;
        }
        m = cf_char(cp, 0);
        (void)cf_feed(r, &m);
        n++;
        p += k;
    }
    return n;
}

static int parse_token(const char *tok, ChakaiMsg *out)
{
    unsigned mods = 0;
    size_t i;
    int cols;
    int rows;
    char tail;

    if (strncmp(tok, "resize:", 7) == 0) {
        if (sscanf(tok + 7, "%dx%d%c", &cols, &rows, &tail) != 2) {
            return 0;
        }
        *out = cf_resize(cols, rows);
        return 1;
    }
    if (strncmp(tok, "tick:", 5) == 0) {
        if (sscanf(tok + 5, "%d%c", &cols, &tail) != 1) {
            return 0;
        }
        *out = cf_tick(cols);
        return 1;
    }
    for (;;) {
        if (strncmp(tok, "ctrl+", 5) == 0) {
            mods |= KUCHI_MOD_CTRL;
            tok += 5;
        } else if (strncmp(tok, "alt+", 4) == 0) {
            mods |= KUCHI_MOD_ALT;
            tok += 4;
        } else if (strncmp(tok, "shift+", 6) == 0) {
            mods |= KUCHI_MOD_SHIFT;
            tok += 6;
        } else {
            break;
        }
    }
    if (strncmp(tok, "U+", 2) == 0) { /* a Unicode scalar value, e.g. U+00E9 or U+65E5 */
        char *end = NULL;
        unsigned long cp = strtoul(tok + 2, &end, 16);

        if (tok[2] == '\0' || *end != '\0' || cp > 0x10FFFFUL) {
            return 0;
        }
        *out = cf_char((uint32_t)cp, mods);
        return 1;
    }
    if (strcmp(tok, "space") == 0) {
        *out = cf_char(' ', mods);
        return 1;
    }
    for (i = 0; i < sizeof k_named / sizeof k_named[0]; i++) {
        if (strcmp(tok, k_named[i].name) == 0) {
            *out = cf_key(k_named[i].key, mods);
            return 1;
        }
    }
    if (tok[0] != '\0' && tok[1] == '\0') {
        *out = cf_char((unsigned char)tok[0], mods);
        return 1;
    }
    return 0;
}

int cf_script(CfRun *r, const char *script)
{
    int fed = 0;
    const char *p = script;

    while (*p != '\0') {
        char tok[256];
        size_t n = 0;
        ChakaiMsg m;

        while (*p == ' ') {
            p++;
        }
        if (*p == '\0') {
            break;
        }
        while (*p != '\0' && *p != ' ') {
            if (n + 1 >= sizeof tok) {
                return -1;
            }
            tok[n++] = *p++;
        }
        tok[n] = '\0';
        if (strncmp(tok, "type:", 5) == 0) {
            int k = feed_text(r, tok + 5);

            if (k < 0) {
                return -1;
            }
            fed += k;
            continue;
        }
        if (!parse_token(tok, &m)) {
            return -1;
        }
        (void)cf_feed(r, &m);
        fed++;
    }
    return fed;
}

void cf_visible(const char *s, char *out, size_t cap)
{
    size_t n = 0;

    if (cap == 0) {
        return;
    }
    for (; s != NULL && *s != '\0'; s++) {
        unsigned char c = (unsigned char)*s;
        char piece[8];
        size_t len;

        if (c == 0x1b) {
            strcpy(piece, "\\e");
        } else if (c < 0x20 || c == 0x7f) {
            snprintf(piece, sizeof piece, "\\x%02x", (unsigned)c);
        } else {
            piece[0] = (char)c;
            piece[1] = '\0';
        }
        len = strlen(piece);
        if (n + len + 1 > cap) {
            break;
        }
        memcpy(out + n, piece, len);
        n += len;
    }
    out[n] = '\0';
}
