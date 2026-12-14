/*
 * Integration test (label: integration, Linux): runs examples/text_form inside a pseudo-terminal that
 * this test creates (stdin / stdout on the pty, stderr on a pipe), types into it, resizes it, and
 * checks what the demo drew, what it printed on stderr, its exit status and that the terminal modes
 * are restored. See pty_harness.h for the mechanics.
 *
 * usage: test_text_form_pty <path-to-text_form> <scenario>
 */
#include "pty_harness.h"

#define KEY_HOME   "\x1b[H"
#define KEY_END    "\x1b[F"
#define KEY_DELETE "\x1b[3~"
#define KEY_LEFT   "\x1b[D"

#define ERR_PREFIX "text_form: "

/* Spawn with `args`, wait for the alt screen and the first frame (hint, then label). */
static int start_and_wait_first_frame(const char *const *args, const char *label)
{
    if (start_args(80, 24, args) != 0) {
        return 0;
    }
    /* the frame draws the hint row first, then the field (label, control last) */
    if (!expect(ALT_ENTER) || !expect("Enter submit  Esc cancel") || !expect(label)) {
        return 0;
    }
    CHECK(termios_is_raw());
    return 1;
}

#define BEGIN(args, label) \
    do { \
        if (!start_and_wait_first_frame((args), (label))) { \
            CHECK(0); \
            finish_session(); \
            return; \
        } \
    } while (0)

static void scenario_submit_text(void)
{
    BEGIN(NULL, "Your name");
    CHECK(expect("ype here")); /* the placeholder (its first character is the caret cell) */
    send_keys("hello");
    CHECK(expect("hello"));
    send_keys("\r");
    CHECK(expect(ALT_LEAVE));
    check_exit(0, ERR_PREFIX "submitted: hello\n", "submitted");
    finish_session();
}

static void scenario_submit_edited_utf8(void)
{
    BEGIN(NULL, "Your name");
    send_keys("cafx");
    send_keys("\x7f"); /* Backspace removes the x */
    send_keys("\xC3\xA9\xE6\x97\xA5");
    CHECK(expect("caf\xC3\xA9\xE6\x97\xA5")); /* typed UTF-8 is echoed by the field */
    send_keys(KEY_HOME);
    send_keys(KEY_DELETE); /* removes the c */
    send_keys(KEY_END);
    send_keys("!");
    send_keys("\r");
    CHECK(expect(ALT_LEAVE));
    check_exit(0, ERR_PREFIX "submitted: af\xC3\xA9\xE6\x97\xA5!\n", "submitted");
    finish_session();
}

static void scenario_submit_empty(void)
{
    BEGIN(NULL, "Your name");
    send_keys("\r");
    CHECK(expect(ALT_LEAVE));
    check_exit(0, ERR_PREFIX "submitted: \n", "submitted");
    finish_session();
}

static void scenario_submit_max_chars(void)
{
    static const char *const args[] = {"--max", "3", NULL};

    BEGIN(args, "Your name");
    send_keys("abcdef"); /* characters past the limit are dropped */
    CHECK(expect("abc"));
    send_keys("\r");
    CHECK(expect(ALT_LEAVE));
    check_exit(0, ERR_PREFIX "submitted: abc\n", "submitted");
    finish_session();
}

static void scenario_submit_initial(void)
{
    static const char *const args[] = {"--initial", "preset", "--label", "Edit me", NULL};

    BEGIN(args, "Edit me");
    CHECK(expect("preset"));
    send_keys("!");
    send_keys("\r");
    CHECK(expect(ALT_LEAVE));
    check_exit(0, ERR_PREFIX "submitted: preset!\n", "submitted");
    finish_session();
}

static void scenario_cancel_esc(void)
{
    BEGIN(NULL, "Your name");
    send_keys("secret");
    CHECK(expect("secret"));
    send_keys("\x1b");
    CHECK(expect(ALT_LEAVE));
    /* a cancelled form prints no value at all, only the status; exit status 2 */
    check_exit(2, ERR_PREFIX "cancelled\n", "cancelled");
    CHECK(strstr(S.err, "secret") == NULL);
    finish_session();
}

static void scenario_cancel_ctrl_c(void)
{
    BEGIN(NULL, "Your name");
    send_keys("secret");
    CHECK(expect("secret"));
    send_keys("\x03"); /* raw mode: Ctrl+C is a key, not a signal */
    CHECK(expect(ALT_LEAVE));
    check_exit(2, ERR_PREFIX "cancelled\n", "cancelled");
    finish_session();
}

static void scenario_resize_relayout(void)
{
    static const char *const args[] = {"--label", "A fairly long label for a narrow terminal", NULL};

    BEGIN(args, "A fairly long label for a narrow terminal");
    send_keys("ab");
    CHECK(expect("ab"));
    resize_terminal(20, 8);
    CHECK(expect("A fairly long label" ELLIPSIS)); /* re-laid out for 20 columns */
    send_keys("c");
    resize_terminal(3, 2); /* absurdly small: still no crash, still working */
    CHECK(expect("\x1b[1;1H"));
    resize_terminal(60, 12);
    CHECK(expect("A fairly long label for a narrow terminal"));
    send_keys("d");
    send_keys("\r");
    CHECK(expect(ALT_LEAVE));
    check_exit(0, ERR_PREFIX "submitted: abcd\n", "submitted");
    finish_session();
}

static void scenario_label_is_sanitized(void)
{
    static const char *const args[] = {"--label", "Na\x1b[31mme\x07", NULL};

    if (start_args(80, 24, args) != 0 || !expect(ALT_ENTER)) {
        CHECK(0);
        finish_session();
        return;
    }
    CHECK(expect("Na[31mme")); /* the ESC byte is dropped, the rest is plain text */
    send_keys("\x1b");
    CHECK(expect(ALT_LEAVE));
    check_exit(2, ERR_PREFIX "cancelled\n", NULL);
    CHECK(!drew("\x1b[31m")); /* nothing in the whole session ever selected red */
    CHECK(!drew("\x07"));
    finish_session();
}

static void scenario_raw_mode_and_restore(void)
{
    BEGIN(NULL, "Your name");
    CHECK(termios_is_raw()); /* while the form runs the tty is raw (no echo, no ISIG) */
    send_keys("x");
    CHECK(expect("x"));
    send_keys("\r");
    CHECK(expect(ALT_LEAVE));
    check_exit(0, ERR_PREFIX "submitted: x\n", "submitted");
    CHECK(!termios_is_raw()); /* and afterwards exactly as before */
    finish_session();
}

static void scenario_bad_arguments(void)
{
    static const char *const unknown[] = {"--bogus", "1", NULL};
    static const char *const no_value[] = {"--label", NULL};
    static const char *const bad_max[] = {"--max", "abc", NULL};
    static const char *const bad_initial[] = {"--initial", "bad\xFF", NULL};
    static const char *const *const cases[] = {unknown, no_value, bad_max, bad_initial};
    size_t i;

    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        char out[512];
        char err[512];
        int status = run_plain(cases[i], out, sizeof out, err, sizeof err);

        CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 1);
        CHECK(out[0] == '\0');                   /* nothing on stdout */
        CHECK(strstr(err, ERR_PREFIX) == err);   /* a message ... */
        CHECK(strstr(err, "usage:") != NULL || strstr(err, "could not create") != NULL);
        CHECK(strchr(err, '\x1b') == NULL);      /* ... without escape sequences */
    }
}

static void scenario_not_a_tty(void)
{
    char out[512];
    char err[512];
    int status = run_plain(NULL, out, sizeof out, err, sizeof err);

    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 1);
    CHECK(out[0] == '\0');
    CHECK(strstr(err, ERR_PREFIX) == err);
    CHECK(strstr(err, "interactive terminal") != NULL);
    CHECK(strchr(err, '\x1b') == NULL);
}

int main(int argc, char **argv)
{
    static const struct {
        const char *name;
        void (*fn)(void);
    } scenarios[] = {
        {"submit_text", scenario_submit_text},
        {"submit_edited_utf8", scenario_submit_edited_utf8},
        {"submit_empty", scenario_submit_empty},
        {"submit_max_chars", scenario_submit_max_chars},
        {"submit_initial", scenario_submit_initial},
        {"cancel_esc", scenario_cancel_esc},
        {"cancel_ctrl_c", scenario_cancel_ctrl_c},
        {"resize_relayout", scenario_resize_relayout},
        {"label_is_sanitized", scenario_label_is_sanitized},
        {"raw_mode_and_restore", scenario_raw_mode_and_restore},
        {"bad_arguments", scenario_bad_arguments},
        {"not_a_tty", scenario_not_a_tty},
    };
    size_t i;

    if (argc != 3) {
        fprintf(stderr, "usage: %s <text_form> <scenario>\n", argv[0]);
        return 2;
    }
    g_demo = argv[1];
    for (i = 0; i < sizeof scenarios / sizeof scenarios[0]; i++) {
        if (strcmp(argv[2], scenarios[i].name) == 0) {
            scenarios[i].fn();
            if (g_failures != 0) {
                fprintf(stderr, "test_text_form_pty %s: %d checks FAILED\n", argv[2], g_failures);
                return 1;
            }
            printf("test_text_form_pty %s: ok\n", argv[2]);
            return 0;
        }
    }
    fprintf(stderr, "unknown scenario %s\n", argv[2]);
    return 2;
}
