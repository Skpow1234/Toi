/*
 * Shared pseudo-terminal harness for the integration tests (label: integration, Linux only):
 * spawn the demo with its stdin / stdout on a pty created by the test and its stderr on a pipe,
 * send keys, wait (bounded) for specific output, resize the terminal, check the exit status,
 * what the demo printed on stderr and that the terminal modes are restored. Header-only,
 * included by exactly one test program each, so every function is static inline.
 *
 * stderr is a separate pipe on purpose: the demo's result goes there, and Toi / Chakai draw on
 * stdout only, so the test can check that nothing but the result reaches stderr and that
 * nothing of the result is written to the terminal.
 *
 * Deterministic by construction: every step waits for specific output before the next input is
 * sent; nothing relies on sleeping.
 */
#ifndef TOI_TEST_PTY_HARNESS_H
#define TOI_TEST_PTY_HARNESS_H

#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <poll.h>
#include <pty.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/resource.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define EXPECT_TIMEOUT_MS 8000
#define ALT_ENTER "\x1b[?1049h"
#define ALT_LEAVE "\x1b[?1049l"
#define ELLIPSIS  "\xE2\x80\xA6"

static int g_failures;

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            g_failures++; \
            fprintf(stderr, "%s:%d: CHECK FAILED: %s\n", __FILE__, __LINE__, #cond); \
        } \
    } while (0)

#define MAX_ARGS 8

typedef struct {
    int            master;
    int            slave;  /* kept open by the parent: stable termios view, no EIO */
    int            errfd;  /* read end of the demo's stderr pipe */
    pid_t          pid;
    unsigned char  buf[1 << 18]; /* what the demo drew on the pty (its stdout) */
    size_t         len;
    size_t         mark;   /* expectations match after this offset, in order */
    char           err[4096]; /* what the demo wrote to stderr */
    size_t         errlen;
    struct termios orig;
    int            reaped;
    int            status;
} Session;

static Session S;
static const char *g_demo;

static inline int64_t now_ms(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static inline void dump_tail(void)
{
    size_t i = S.len > 600 ? S.len - 600 : 0;

    fprintf(stderr, "  last output bytes: ");
    for (; i < S.len; i++) {
        unsigned char c = S.buf[i];

        if (c >= 0x20 && c < 0x7F) {
            fputc(c, stderr);
        } else {
            fprintf(stderr, "\\x%02x", c);
        }
    }
    fputc('\n', stderr);
}

static inline void drain_err(void)
{
    for (;;) {
        ssize_t n;

        if (S.errlen + 1 >= sizeof S.err) {
            return;
        }
        n = read(S.errfd, S.err + S.errlen, sizeof S.err - 1 - S.errlen);
        if (n <= 0) {
            return; /* EOF or EAGAIN (the pipe is non-blocking) */
        }
        S.errlen += (size_t)n;
        S.err[S.errlen] = '\0';
    }
}

/* Spawn the demo with `extra` arguments (NULL-terminated, may be NULL) on a cols x rows pty. */
static inline int start_args(int cols, int rows, const char *const *extra)
{
    struct winsize ws;
    int errpipe[2];
    const char *argv[MAX_ARGS + 2];
    int n = 0;

    memset(&S, 0, sizeof S);
    memset(&ws, 0, sizeof ws);
    ws.ws_col = (unsigned short)cols;
    ws.ws_row = (unsigned short)rows;
    if (openpty(&S.master, &S.slave, NULL, NULL, &ws) != 0) {
        perror("openpty");
        return -1;
    }
    if (tcgetattr(S.slave, &S.orig) != 0 || pipe(errpipe) != 0) {
        perror("tcgetattr/pipe");
        return -1;
    }
    argv[n++] = g_demo;
    while (extra != NULL && *extra != NULL && n < MAX_ARGS + 1) {
        argv[n++] = *extra++;
    }
    argv[n] = NULL;
    S.pid = fork();
    if (S.pid < 0) {
        perror("fork");
        return -1;
    }
    if (S.pid == 0) {
        struct rlimit nocore = {0, 0};
        sigset_t none;

        close(S.master);
        close(errpipe[0]);
        setsid();
        if (ioctl(S.slave, TIOCSCTTY, 0) != 0) {
            _exit(125);
        }
        dup2(S.slave, 0);
        dup2(S.slave, 1);
        dup2(errpipe[1], 2);
        if (S.slave > 2) {
            close(S.slave);
        }
        close(errpipe[1]);
        sigemptyset(&none);
        sigprocmask(SIG_SETMASK, &none, NULL);
        setrlimit(RLIMIT_CORE, &nocore);
        setenv("TERM", "xterm-256color", 1);
        setenv("COLORTERM", "truecolor", 1);
        unsetenv("NO_COLOR");
        execv(g_demo, (char *const *)argv);
        _exit(127);
    }
    close(errpipe[1]);
    S.errfd = errpipe[0];
    fcntl(S.errfd, F_SETFL, fcntl(S.errfd, F_GETFL) | O_NONBLOCK);
    return 0;
}

static inline int start(int cols, int rows)
{
    return start_args(cols, rows, NULL);
}

static inline void pump(int ms)
{
    struct pollfd p;

    p.fd = S.master;
    p.events = POLLIN;
    p.revents = 0;
    if (poll(&p, 1, ms) > 0 && (p.revents & POLLIN) && S.len < sizeof S.buf) {
        ssize_t n = read(S.master, S.buf + S.len, sizeof S.buf - S.len);

        if (n > 0) {
            S.len += (size_t)n;
        }
    }
    drain_err();
}

static inline int find_from(const char *needle, size_t from, size_t *pos)
{
    size_t nl = strlen(needle);
    size_t i;

    if (S.len < nl) {
        return 0;
    }
    for (i = from; i + nl <= S.len; i++) {
        if (memcmp(S.buf + i, needle, nl) == 0) {
            *pos = i;
            return 1;
        }
    }
    return 0;
}

/* True if `needle` appears anywhere in what the demo drew. */
static inline int drew(const char *needle)
{
    size_t pos;

    return find_from(needle, 0, &pos);
}

/* Wait (bounded) until `needle` shows up after the previous match. */
static inline int expect(const char *needle)
{
    const int64_t deadline = now_ms() + EXPECT_TIMEOUT_MS;
    size_t pos;

    for (;;) {
        if (find_from(needle, S.mark, &pos)) {
            S.mark = pos + strlen(needle);
            return 1;
        }
        if (now_ms() >= deadline) {
            fprintf(stderr, "  timed out waiting for output: \"%s\"\n", needle);
            dump_tail();
            return 0;
        }
        pump(50);
    }
}

static inline void send_keys(const char *s)
{
    size_t n = strlen(s);

    if (write(S.master, s, n) != (ssize_t)n) {
        perror("write master");
    }
}

/* Change the terminal size; the kernel raises SIGWINCH for the demo's session. */
static inline void resize_terminal(int cols, int rows)
{
    struct winsize ws;

    memset(&ws, 0, sizeof ws);
    ws.ws_col = (unsigned short)cols;
    ws.ws_row = (unsigned short)rows;
    if (ioctl(S.master, TIOCSWINSZ, &ws) != 0) {
        perror("TIOCSWINSZ");
    }
}

static inline int wait_exit(void)
{
    const int64_t deadline = now_ms() + EXPECT_TIMEOUT_MS;

    while (!S.reaped) {
        pid_t r = waitpid(S.pid, &S.status, WNOHANG);

        if (r == S.pid) {
            S.reaped = 1;
            break;
        }
        if (now_ms() >= deadline) {
            fprintf(stderr, "  child did not exit; killing it\n");
            kill(S.pid, SIGKILL);
            waitpid(S.pid, &S.status, 0);
            S.reaped = 1;
            return 0;
        }
        pump(20);
    }
    while (S.len < sizeof S.buf) { /* collect output written just before exit */
        size_t before = S.len;

        pump(0);
        if (S.len == before) {
            break;
        }
    }
    drain_err();
    return 1;
}

static inline void finish_session(void)
{
    if (!S.reaped && S.pid > 0) {
        kill(S.pid, SIGKILL);
        waitpid(S.pid, &S.status, 0);
        S.reaped = 1;
    }
    close(S.master);
    close(S.slave);
    close(S.errfd);
}

static inline int termios_restored(void)
{
    struct termios now;

    if (tcgetattr(S.slave, &now) != 0) {
        return 0;
    }
    return now.c_iflag == S.orig.c_iflag && now.c_oflag == S.orig.c_oflag &&
           now.c_cflag == S.orig.c_cflag && now.c_lflag == S.orig.c_lflag &&
           memcmp(now.c_cc, S.orig.c_cc, sizeof now.c_cc) == 0;
}

static inline int termios_is_raw(void)
{
    struct termios now;

    if (tcgetattr(S.slave, &now) != 0) {
        return 0;
    }
    return (now.c_lflag & (ICANON | ECHO | ISIG)) == 0 && (now.c_iflag & ICRNL) == 0;
}

/*
 * The demo must exit with `code`, print exactly `expected_err` on stderr (no escape sequence
 * in it), leave the terminal modes as it found them and have drawn nothing but the UI on the
 * pty: the result text is never written to stdout.
 */
static inline void check_exit(int code, const char *expected_err, const char *must_not_draw)
{
    CHECK(wait_exit());
    CHECK(WIFEXITED(S.status) && WEXITSTATUS(S.status) == code);
    CHECK(strcmp(S.err, expected_err) == 0);
    if (strcmp(S.err, expected_err) != 0) {
        fprintf(stderr, "  stderr was: \"%s\"\n  expected:   \"%s\"\n", S.err, expected_err);
    }
    CHECK(strchr(S.err, '\x1b') == NULL);
    CHECK(termios_restored());
    CHECK(drew(ALT_LEAVE));
    if (must_not_draw != NULL) {
        CHECK(!drew(must_not_draw));
    }
}

/* Run the demo with pipes instead of a terminal: collects stdout and stderr separately. */
static inline int run_plain(const char *const *extra, char *out, size_t out_cap, char *err, size_t err_cap)
{
    int outp[2];
    int errp[2];
    pid_t pid;
    const char *argv[MAX_ARGS + 2];
    int n = 0;
    int status = 0;
    size_t olen = 0;
    size_t elen = 0;
    struct pollfd pf[2];
    int open_fds = 2;

    if (pipe(outp) != 0 || pipe(errp) != 0) {
        return -1;
    }
    argv[n++] = g_demo;
    while (extra != NULL && *extra != NULL && n < MAX_ARGS + 1) {
        argv[n++] = *extra++;
    }
    argv[n] = NULL;
    pid = fork();
    if (pid == 0) {
        int devnull = open("/dev/null", O_RDONLY);

        dup2(devnull, 0);
        dup2(outp[1], 1);
        dup2(errp[1], 2);
        close(outp[0]);
        close(outp[1]);
        close(errp[0]);
        close(errp[1]);
        execv(g_demo, (char *const *)argv);
        _exit(127);
    }
    close(outp[1]);
    close(errp[1]);
    pf[0].fd = outp[0];
    pf[0].events = POLLIN;
    pf[1].fd = errp[0];
    pf[1].events = POLLIN;
    while (open_fds > 0) {
        int i;

        if (poll(pf, 2, EXPECT_TIMEOUT_MS) <= 0) {
            kill(pid, SIGKILL);
            break;
        }
        for (i = 0; i < 2; i++) {
            if (pf[i].fd >= 0 && (pf[i].revents & (POLLIN | POLLHUP))) {
                char *dst = i == 0 ? out : err;
                size_t *len = i == 0 ? &olen : &elen;
                size_t cap = i == 0 ? out_cap : err_cap;
                ssize_t r = read(pf[i].fd, dst + *len, cap - 1 - *len);

                if (r <= 0) {
                    close(pf[i].fd);
                    pf[i].fd = -1;
                    open_fds--;
                } else {
                    *len += (size_t)r;
                }
            }
        }
    }
    out[olen] = '\0';
    err[elen] = '\0';
    waitpid(pid, &status, 0);
    return status;
}

#endif /* TOI_TEST_PTY_HARNESS_H */
