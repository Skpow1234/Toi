/* The select field: a choice from a list of options (Ishidatami list). No terminal and no drawing here. */
#include "internal.h"

#include <string.h>

static void commit(ToiField *fld)
{
    fld->list.selected = fld->list.cursor;
    *fld->out_index = fld->list.cursor;
}

int toi_select_make(ToiField *out, const ToiSelectSpec *spec)
{
    ChakaiMsg down;
    int vis;
    int i;

    memset(out, 0, sizeof *out);
    out->kind = TOI_FIELD_SELECT;
    vis = spec->visible_rows != 0 ? spec->visible_rows : TOI_SELECT_DEFAULT_VISIBLE;
    if (vis > spec->count) {
        vis = spec->count;
    }
    if (ishidatami_list_init(&out->list, spec->options, spec->count) != ISHIDATAMI_OK ||
        ishidatami_list_set_height(&out->list, vis) != ISHIDATAMI_OK) {
        return TOI_ERR_ARG;
    }
    out->list.ellipsis = TOI_ELLIPSIS;
    /* Reach the initial option with real Down keys, so cursor and scroll offset stay consistent. */
    memset(&down, 0, sizeof down);
    down.type = CHAKAI_MSG_KEY;
    down.key = KUCHI_KEY_DOWN;
    for (i = 0; i < spec->initial; i++) {
        (void)ishidatami_list_update(&out->list, &down);
    }
    out->list.selected = spec->initial >= 0 ? out->list.cursor : -1;
    out->visible_rows = vis;
    out->out_index = spec->out;
    *out->out_index = out->list.selected;
    return TOI_OK;
}

ToiKeyResult toi_select_key(ToiField *fld, const ChakaiMsg *msg)
{
    switch (ishidatami_list_update(&fld->list, msg)) {
    case ISHIDATAMI_LIST_MOVED:
        commit(fld); /* the value follows the highlight */
        return TOI_KEY_EDITED;
    case ISHIDATAMI_LIST_SELECTED:
        commit(fld);
        return TOI_KEY_DONE;
    default:
        return TOI_KEY_IGNORED;
    }
}

void toi_select_wipe(ToiField *fld)
{
    fld->list.cursor = 0;
    fld->list.offset = 0;
    fld->list.selected = -1;
    *fld->out_index = -1;
}
