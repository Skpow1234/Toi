/*
 * text_form - the Toi M0 demo: one text field with submit / cancel, run as a Chakai program.
 *
 *   text_form [--label TEXT] [--placeholder TEXT] [--max CHARS] [--initial TEXT]
 *
 *   Enter submits, Esc or Ctrl+C cancels (Left/Right/Home/End/Backspace/Delete/Ctrl+U/K/W edit).
 *
 * The result is printed to stderr AFTER Chakai left the alternate screen, so it stays in the
 * scrollback and a script can capture it with `2>file`; the demo never writes to stdout (the
 * form itself is drawn by Chakai on the terminal).
 *
 *   stderr, submitted:   text_form: submitted: <value>
 *   stderr, cancelled:   text_form: cancelled
 *
 * Exit status: 0 submitted, 2 cancelled, 1 error (bad arguments, not an interactive terminal,
 * Chakai failure). The typed text is wiped from memory before exiting.
 */
#include <toi/toi.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EXIT_SUBMITTED 0
#define EXIT_ERROR     1
#define EXIT_CANCELLED 2

static int usage(const char *why)
{
    fprintf(stderr, "text_form: %s\n", why);
    fprintf(stderr, "usage: text_form [--label TEXT] [--placeholder TEXT] [--max CHARS] [--initial TEXT]\n");
    return EXIT_ERROR;
}

int main(int argc, char **argv)
{
    char value[256]; /* the result buffer: 255 bytes of UTF-8 text */
    ToiTextSpec spec = {"Your name", "type here", value, sizeof value, 0, NULL};
    ToiForm form;
    ToiResult result;
    ChakaiProgram prog;
    int exit_code;
    int rc;
    int i;

    for (i = 1; i < argc; i++) {
        const char *opt = argv[i];

        if (i + 1 >= argc) {
            return usage("an option is missing its value");
        }
        if (strcmp(opt, "--label") == 0) {
            spec.label = argv[++i];
        } else if (strcmp(opt, "--placeholder") == 0) {
            spec.placeholder = argv[++i];
        } else if (strcmp(opt, "--initial") == 0) {
            spec.initial = argv[++i];
        } else if (strcmp(opt, "--max") == 0) {
            char *end = NULL;
            long n = strtol(argv[++i], &end, 10);

            if (*argv[i] == '\0' || *end != '\0' || n < 0 || n > 255) {
                return usage("--max wants a number from 0 to 255");
            }
            spec.max_chars = (int)n;
        } else {
            return usage("unknown option");
        }
    }

    rc = toi_form_init_text(&form, &spec);
    if (rc != TOI_OK) {
        return usage("could not create the form (is --initial valid UTF-8 that fits?)");
    }
    rc = toi_program_init(&prog, &form);
    if (rc != TOI_OK) {
        return usage("could not create the program");
    }

    rc = chakai_run(&prog, NULL); /* opens the terminal, restores it on every path */
    if (rc != CHAKAI_OK) {
        fprintf(stderr, "text_form: %s (is this an interactive terminal?)\n", chakai_strerror(rc));
        toi_form_wipe(&form);
        return EXIT_ERROR;
    }

    if (toi_form_finished(&form, &result) && result.ok) {
        fprintf(stderr, "text_form: submitted: %s\n", result.value);
        exit_code = EXIT_SUBMITTED;
    } else if (result.status == TOI_STATUS_CANCELLED) {
        fprintf(stderr, "text_form: cancelled\n");
        exit_code = EXIT_CANCELLED;
    } else {
        fprintf(stderr, "text_form: the program ended before the form finished\n");
        exit_code = EXIT_ERROR;
    }
    toi_form_wipe(&form);
    return exit_code;
}
