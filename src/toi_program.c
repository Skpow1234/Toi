/*
 * The Chakai wiring: the ChakaiView adapter and the ready-made program.
 *
 * Kept apart from the rest on purpose: this is the only file that calls chakai_view_*, and
 * nothing in Toi calls chakai_run (the app does), so unit tests can swap the view for a fake.
 */
#include "internal.h"

/* Scratch for one frame. A frame is one padded row per layout row (about the terminal width, plus the
 * escape sequences the widgets add), so any ordinary terminal and form fit with room to spare. The
 * extreme case, a 1024-column terminal with a form of eight select fields, does not: it is then drawn
 * narrower (see below) instead of failing. */
#define VIEW_SCRATCH 65536

int toi_form_view(const ToiForm *f, ChakaiView *out)
{
    char frame[VIEW_SCRATCH];
    int cols = 0;
    int rows = 0;
    int n;

    if (f == NULL || out == NULL) {
        return TOI_ERR_ARG;
    }
    chakai_view_size(out, &cols, &rows);
    if (cols > TOI_MAX_VIEW_WIDTH) {
        cols = TOI_MAX_VIEW_WIDTH;
    }
    if (rows > TOI_MAX_VIEW_HEIGHT) {
        rows = TOI_MAX_VIEW_HEIGHT;
    }
    n = toi_form_render(f, cols, rows, chakai_view_color_level(out), frame, sizeof frame);
    while (n == TOI_ERR_BUFFER && cols > 16) { /* too big for the scratch: draw a narrower frame */
        cols = cols * 3 / 4;
        n = toi_form_render(f, cols, rows, chakai_view_color_level(out), frame, sizeof frame);
    }
    if (n < 0) {
        return n;
    }
    return chakai_view_append(out, frame, (size_t)n);
}

static void program_update(void *model, const ChakaiMsg *msg, ChakaiCmd *out_cmd)
{
    ToiForm *f = (ToiForm *)model;

    toi_form_update(f, msg, out_cmd);
    if (out_cmd != NULL && toi_form_finished(f, NULL)) {
        chakai_cmd_quit(out_cmd);
    }
}

static void program_view(const void *model, ChakaiView *out)
{
    /* Chakai hands the model to view as const by convention, but it is the caller's mutable
     * ToiForm (ChakaiProgram.model is a plain void *), so it is valid to cast the const away to
     * tell the field the terminal size. Chakai sends no resize message before the first frame;
     * without this the field could not keep its horizontal scroll between frames. */
    ToiForm *f = (ToiForm *)model;
    int cols = 0;
    int rows = 0;

    chakai_view_size(out, &cols, &rows);
    (void)toi_form_set_size(f, cols, rows);
    (void)toi_form_view(f, out);
}

int toi_program_init(ChakaiProgram *prog, ToiForm *form)
{
    if (prog == NULL || form == NULL) {
        return TOI_ERR_ARG;
    }
    prog->model = form;
    prog->init = NULL;
    prog->update = program_update;
    prog->view = program_view;
    prog->free_model = NULL;
    return TOI_OK;
}
