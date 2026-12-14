/*
 * signup_form - the Toi M2 / M3 demo: a validated multi-field form with a select, confirm fields and
 * a password, run as a Chakai program.
 *
 *   signup_form
 *
 * Fields: Username (required, 3..20 characters), Email (required), Password (required, at least 8
 * characters, shown as '*'), Plan (select, required), Newsletter (confirm, default No), Accept the
 * terms (confirm, must be Yes).
 *
 * Keys (docs/keymap.md has the full table):
 *   Tab / Shift+Tab       next / previous field (Up / Down too, except inside the Plan list)
 *   Enter                 next field, or submit on the last one; a field with an error does not let go
 *   Up / Down (Plan)      choose an option          Left / Right / y / n (confirm)  choose
 *   Esc or Ctrl+C         cancel (every buffer, the password included, is wiped)
 *
 * The result is printed to stderr AFTER Chakai left the alternate screen, so it stays in the
 * scrollback and a script can capture it with `2>file`; the demo never writes to stdout (the form
 * itself is drawn by Chakai on the terminal). The password is never printed, only its length.
 *
 *   stderr, submitted:   signup_form: submitted
 *                        signup_form: username: <value>
 *                        ...
 *   stderr, cancelled:   signup_form: cancelled
 *
 * Exit status: 0 submitted, 2 cancelled, 1 error (arguments, not an interactive terminal, Chakai
 * failure). Every buffer is wiped before exiting.
 */
#include <toi/toi.h>

#include <stdio.h>
#include <string.h>

#define EXIT_SUBMITTED 0
#define EXIT_ERROR     1
#define EXIT_CANCELLED 2

static int fail(const char *why)
{
    fprintf(stderr, "signup_form: %s\n", why);
    return EXIT_ERROR;
}

int main(int argc, char **argv)
{
    static const char *const plans[] = {"Free", "Pro", "Team"};
    char username[32];
    char email[64];
    char password[64];
    int plan = -1;
    bool newsletter = false;
    bool terms = false;
    ToiTextSpec user_spec = {"Username", "3 to 20 characters", username, sizeof username, 20, NULL};
    ToiTextSpec email_spec = {"Email", "you@example.com", email, sizeof email, 0, NULL};
    ToiTextSpec pass_spec = {"Password", "at least 8 characters", password, sizeof password, 0, NULL};
    ToiSelectSpec plan_spec = {"Plan", plans, 3, -1, 3, &plan};
    ToiConfirmSpec news_spec = {"Send me the newsletter?", false, &newsletter};
    ToiConfirmSpec terms_spec = {"Accept the terms?", false, &terms};
    const ToiRules need = {true, 0};
    const ToiRules need_3 = {true, 3};
    const ToiRules need_8 = {true, 8};
    ToiForm form;
    ToiResult result;
    ChakaiProgram prog;
    int exit_code;
    int rc;

    (void)argv;
    if (argc > 1) {
        fprintf(stderr, "usage: signup_form\n");
        return fail("this demo takes no arguments");
    }

    rc = toi_form_init(&form);
    if (rc == TOI_OK) {
        rc = toi_form_set_rules(&form, toi_form_add_text(&form, &user_spec), &need_3);
    }
    if (rc == TOI_OK) {
        rc = toi_form_set_rules(&form, toi_form_add_text(&form, &email_spec), &need);
    }
    if (rc == TOI_OK) {
        rc = toi_form_set_rules(&form, toi_form_add_password(&form, &pass_spec), &need_8);
    }
    if (rc == TOI_OK) {
        rc = toi_form_set_rules(&form, toi_form_add_select(&form, &plan_spec), &need);
    }
    if (rc == TOI_OK && toi_form_add_confirm(&form, &news_spec) < 0) {
        rc = TOI_ERR_ARG;
    }
    if (rc == TOI_OK) {
        rc = toi_form_set_rules(&form, toi_form_add_confirm(&form, &terms_spec), &need);
    }
    if (rc != TOI_OK || toi_program_init(&prog, &form) != TOI_OK) {
        return fail("could not create the form");
    }

    rc = chakai_run(&prog, NULL); /* opens the terminal, restores it on every path */
    if (rc != CHAKAI_OK) {
        fprintf(stderr, "signup_form: %s (is this an interactive terminal?)\n", chakai_strerror(rc));
        toi_form_wipe(&form);
        return EXIT_ERROR;
    }

    if (toi_form_finished(&form, &result) && result.ok) {
        fprintf(stderr, "signup_form: submitted\n");
        fprintf(stderr, "signup_form: username: %s\n", username);
        fprintf(stderr, "signup_form: email: %s\n", email);
        fprintf(stderr, "signup_form: password: %u characters\n", (unsigned)strlen(password));
        fprintf(stderr, "signup_form: plan: %s\n", plan >= 0 ? plans[plan] : "(none)");
        fprintf(stderr, "signup_form: newsletter: %s\n", newsletter ? "yes" : "no");
        fprintf(stderr, "signup_form: terms: %s\n", terms ? "yes" : "no");
        exit_code = EXIT_SUBMITTED;
    } else if (result.status == TOI_STATUS_CANCELLED) {
        fprintf(stderr, "signup_form: cancelled\n");
        exit_code = EXIT_CANCELLED;
    } else {
        fprintf(stderr, "signup_form: the program ended before the form finished\n");
        exit_code = EXIT_ERROR;
    }
    toi_form_wipe(&form);
    return exit_code;
}
