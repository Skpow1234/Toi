/*
 * Integration test (label: integration, Linux): runs examples/signup_form inside a pseudo-terminal
 * that this test creates (stdin / stdout on the pty, stderr on a pipe), types into it, resizes it,
 * and checks what the demo drew, what it printed on stderr, its exit status and that the terminal
 * modes are restored. See pty_harness.h for the mechanics.
 *
 * There is no automated Windows console test; this runs on Linux only.
 *
 * usage: test_signup_form_pty <path-to-signup_form> <scenario>
 */
#include "pty_harness.h"

#define KEY_DOWN      "\x1b[B"
#define KEY_UP        "\x1b[A"
#define KEY_LEFT      "\x1b[D"
#define KEY_END       "\x1b[F"
#define KEY_SHIFT_TAB "\x1b[Z"

#define ERR_PREFIX "signup_form: "

#define HINT_FIRST   "Tab/Shift+Tab move  Enter next  Esc cancel"
#define HINT_LAST    "y/n choose  Tab/Shift+Tab move  Enter submit  Esc cancel"
#define HINT_SELECT  "Up/Down choose  Tab/Shift+Tab move  Enter next  Esc cancel"
#define SECRET       "s3cret-pass"

/* The six fields drawn on an 80 x 24 terminal; the hint row comes first in a frame. */
static int first_frame(void)
{
    if (start(80, 24) != 0) {
        return 0;
    }
    if (!expect(ALT_ENTER) || !expect(HINT_FIRST) || !expect("Username")) {
        return 0;
    }
    CHECK(termios_is_raw());
    return 1;
}

#define BEGIN() \
    do { \
        if (!first_frame()) { \
            CHECK(0); \
            finish_session(); \
            return; \
        } \
    } while (0)

/* Username, e-mail and password, each followed by Enter. */
#define FILL_TEXT "alice\r" "alice@example.com\r" SECRET "\r"

static void scenario_submit_full(void)
{
    BEGIN();
    send_keys(FILL_TEXT);
    send_keys(KEY_DOWN "\r"); /* the Plan list: Down highlights (and chooses) Pro, Enter moves on */
    send_keys("\r");          /* Newsletter stays No */
    send_keys("y\r");         /* terms: Yes, Enter submits */
    CHECK(expect(ALT_LEAVE));
    check_exit(0,
               ERR_PREFIX "submitted\n" ERR_PREFIX "username: alice\n" ERR_PREFIX "email: alice@example.com\n" ERR_PREFIX
                          "password: 11 characters\n" ERR_PREFIX "plan: Pro\n" ERR_PREFIX "newsletter: no\n" ERR_PREFIX
                          "terms: yes\n",
               NULL);
    finish_session();
}

static void scenario_password_is_masked(void)
{
    BEGIN();
    send_keys("alice\r" "alice@example.com\r");
    send_keys(SECRET);
    CHECK(expect("***********")); /* one star per character: eleven */
    send_keys("\r" KEY_DOWN "\r" "y\r" "y\r");
    CHECK(expect(ALT_LEAVE));
    check_exit(0,
               ERR_PREFIX "submitted\n" ERR_PREFIX "username: alice\n" ERR_PREFIX "email: alice@example.com\n" ERR_PREFIX
                          "password: 11 characters\n" ERR_PREFIX "plan: Pro\n" ERR_PREFIX "newsletter: yes\n" ERR_PREFIX
                          "terms: yes\n",
               "s3cret"); /* the password is never drawn, not even in part */
    CHECK(!drew("pass"));
    CHECK(strstr(S.err, SECRET) == NULL);
    finish_session();
}

static void scenario_validation_errors_are_shown(void)
{
    BEGIN();
    send_keys("\r"); /* Enter on the empty, required username */
    CHECK(expect("This field is required."));
    send_keys("al\r");
    CHECK(expect("Must be at least 3 characters."));
    send_keys("i\r"); /* "ali": valid, moves on to the e-mail */
    send_keys("\x1b");
    CHECK(expect(ALT_LEAVE));
    check_exit(2, ERR_PREFIX "cancelled\n", NULL);
    finish_session();
}

static void scenario_submit_is_blocked_until_valid(void)
{
    BEGIN();
    send_keys("\t\t\t\t\t\r"); /* walk to the last field without typing anything, then Enter */
    CHECK(expect("Choose one of the options.")); /* fields are drawn in order, the focused one last */
    CHECK(expect("You must answer Yes."));
    send_keys("\x1b"); /* the demo is still running: Esc cancels it */
    CHECK(expect(ALT_LEAVE));
    check_exit(2, ERR_PREFIX "cancelled\n", "submitted");
    finish_session();
}

static void scenario_password_min_length(void)
{
    BEGIN();
    send_keys("alice\r" "a@b\r" "short\r");
    CHECK(expect("Must be at least 8 characters."));
    send_keys("er\r"); /* "shorter" is still 7 characters */
    CHECK(expect("Must be at least 8 characters."));
    send_keys("\x1b");
    CHECK(expect(ALT_LEAVE));
    check_exit(2, ERR_PREFIX "cancelled\n", NULL);
    finish_session();
}

static void scenario_tab_navigation(void)
{
    BEGIN();
    send_keys(KEY_SHIFT_TAB); /* the first field wraps back to the last one */
    CHECK(expect(HINT_LAST));
    send_keys("\t"); /* and forward again */
    CHECK(expect(HINT_FIRST));
    send_keys("\t\t\t"); /* Plan */
    CHECK(expect(HINT_SELECT));
    send_keys(KEY_UP); /* Up / Down belong to the list here, so the focus stays */
    send_keys(KEY_SHIFT_TAB);
    send_keys("\x1b");
    CHECK(expect(ALT_LEAVE));
    check_exit(2, ERR_PREFIX "cancelled\n", NULL);
    finish_session();
}

static void scenario_select_and_confirm_keys(void)
{
    BEGIN();
    send_keys(FILL_TEXT);
    send_keys(KEY_END "\r"); /* Plan: End highlights the last option (Team) */
    send_keys(KEY_LEFT "\r"); /* Newsletter: Left answers Yes */
    send_keys("n" "y\r");     /* terms: n then y, the last key wins */
    CHECK(expect(ALT_LEAVE));
    check_exit(0,
               ERR_PREFIX "submitted\n" ERR_PREFIX "username: alice\n" ERR_PREFIX "email: alice@example.com\n" ERR_PREFIX
                          "password: 11 characters\n" ERR_PREFIX "plan: Team\n" ERR_PREFIX "newsletter: yes\n" ERR_PREFIX
                          "terms: yes\n",
               NULL);
    finish_session();
}

static void scenario_cancel_esc(void)
{
    BEGIN();
    send_keys("alice\r" "a@b\r" SECRET);
    CHECK(expect("***********"));
    send_keys("\x1b");
    CHECK(expect(ALT_LEAVE));
    check_exit(2, ERR_PREFIX "cancelled\n", "s3cret");
    CHECK(strstr(S.err, "alice") == NULL && strstr(S.err, SECRET) == NULL);
    finish_session();
}

static void scenario_cancel_ctrl_c(void)
{
    BEGIN();
    send_keys("alice");
    CHECK(expect("alice"));
    send_keys("\x03"); /* raw mode: Ctrl+C is a key, not a signal */
    CHECK(expect(ALT_LEAVE));
    check_exit(2, ERR_PREFIX "cancelled\n", NULL);
    finish_session();
}

static void scenario_resize_relayout(void)
{
    BEGIN();
    send_keys("alice");
    CHECK(expect("alice"));
    resize_terminal(30, 12);
    CHECK(expect("Username")); /* redrawn for the new size */
    resize_terminal(3, 2);     /* absurdly small: still running */
    CHECK(expect("\x1b[1;1H"));
    resize_terminal(80, 24);
    CHECK(expect("alice"));
    send_keys("\x1b");
    CHECK(expect(ALT_LEAVE));
    check_exit(2, ERR_PREFIX "cancelled\n", NULL);
    finish_session();
}

static void scenario_raw_mode_and_restore(void)
{
    BEGIN();
    CHECK(termios_is_raw());
    send_keys("x");
    CHECK(expect("x"));
    send_keys("\x1b");
    CHECK(expect(ALT_LEAVE));
    check_exit(2, ERR_PREFIX "cancelled\n", NULL);
    CHECK(!termios_is_raw());
    finish_session();
}

static void scenario_bad_arguments(void)
{
    static const char *const args[] = {"--bogus", NULL};
    char out[512];
    char err[512];
    int status = run_plain(args, out, sizeof out, err, sizeof err);

    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 1);
    CHECK(out[0] == '\0');
    CHECK(strstr(err, "usage: signup_form") != NULL);
    CHECK(strstr(err, ERR_PREFIX "this demo takes no arguments") != NULL);
    CHECK(strchr(err, '\x1b') == NULL);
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
        {"submit_full", scenario_submit_full},
        {"password_is_masked", scenario_password_is_masked},
        {"validation_errors_are_shown", scenario_validation_errors_are_shown},
        {"submit_is_blocked_until_valid", scenario_submit_is_blocked_until_valid},
        {"password_min_length", scenario_password_min_length},
        {"tab_navigation", scenario_tab_navigation},
        {"select_and_confirm_keys", scenario_select_and_confirm_keys},
        {"cancel_esc", scenario_cancel_esc},
        {"cancel_ctrl_c", scenario_cancel_ctrl_c},
        {"resize_relayout", scenario_resize_relayout},
        {"raw_mode_and_restore", scenario_raw_mode_and_restore},
        {"bad_arguments", scenario_bad_arguments},
        {"not_a_tty", scenario_not_a_tty},
    };
    size_t i;

    if (argc != 3) {
        fprintf(stderr, "usage: %s <signup_form> <scenario>\n", argv[0]);
        return 2;
    }
    g_demo = argv[1];
    for (i = 0; i < sizeof scenarios / sizeof scenarios[0]; i++) {
        if (strcmp(argv[2], scenarios[i].name) == 0) {
            scenarios[i].fn();
            if (g_failures != 0) {
                fprintf(stderr, "test_signup_form_pty %s: %d checks FAILED\n", argv[2], g_failures);
                return 1;
            }
            printf("test_signup_form_pty %s: ok\n", argv[2]);
            return 0;
        }
    }
    fprintf(stderr, "unknown scenario %s\n", argv[2]);
    return 2;
}
