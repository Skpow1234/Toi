/* The confirm field: a yes / no answer (Ishidatami confirm). No terminal and no drawing here. */
#include "internal.h"

#include <string.h>

int toi_confirm_make(ToiField *out, const ToiConfirmSpec *spec)
{
    memset(out, 0, sizeof *out);
    out->kind = TOI_FIELD_CONFIRM;
    /* The prompt is "" here and the field's own label when drawn, so the struct points nowhere
     * inside itself and a ToiForm stays copyable by value. */
    if (ishidatami_confirm_init(&out->confirm, "", spec->default_yes) != ISHIDATAMI_OK) {
        return TOI_ERR_ARG;
    }
    out->confirm.ellipsis = TOI_ELLIPSIS;
    out->out_yes = spec->out;
    *out->out_yes = out->confirm.choice_yes;
    return TOI_OK;
}

ToiKeyResult toi_confirm_key(ToiField *fld, const ChakaiMsg *msg)
{
    IshidatamiConfirmEvent ev = ishidatami_confirm_update(&fld->confirm, msg);

    switch (ev) {
    case ISHIDATAMI_CONFIRM_EVENT_CHANGED:
        *fld->out_yes = fld->confirm.choice_yes;
        return TOI_KEY_EDITED;
    case ISHIDATAMI_CONFIRM_EVENT_YES:
    case ISHIDATAMI_CONFIRM_EVENT_NO:
        /* Ishidatami's confirm is one-shot; in a form the answer can be changed again, so it goes
         * back to "pending" with the answer as the highlighted choice. */
        fld->confirm.choice_yes = ev == ISHIDATAMI_CONFIRM_EVENT_YES;
        fld->confirm.result = ISHIDATAMI_CONFIRM_PENDING;
        *fld->out_yes = fld->confirm.choice_yes;
        return msg->key == KUCHI_KEY_ENTER ? TOI_KEY_DONE : TOI_KEY_EDITED;
    default:
        return TOI_KEY_IGNORED;
    }
}

void toi_confirm_wipe(ToiField *fld)
{
    fld->confirm.choice_yes = false;
    fld->confirm.result = ISHIDATAMI_CONFIRM_PENDING;
    *fld->out_yes = false;
}

void toi_confirm_reset(ToiField *fld)
{
    fld->confirm.choice_yes = fld->confirm.default_yes;
    fld->confirm.result = ISHIDATAMI_CONFIRM_PENDING;
    *fld->out_yes = fld->confirm.choice_yes;
}
