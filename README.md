# Toi

**問い** — *question*  
Forms and multi-step prompts for the Chakai Stack. C17 static library.

Status: M3 (v0.4.0) - multi-field forms (text, password, select, confirm) with Tab / Shift+Tab navigation, per-field error messages, required / min-length validation checked when a field is left and for the whole form on submit, run as a Chakai program (`toi_form_*`, `toi_program_init`). M1-M3 (v0.2.0 - v0.4.0) were developed together and are not tagged yet (see [docs/milestones.md](docs/milestones.md) and [CHANGELOG.md](CHANGELOG.md)). Not done: running the demo by eye on a real terminal, a native Windows run, anything in [docs/roadmap.md](docs/roadmap.md).

Requires: Chakai >= v0.2.0, Ishidatami >= v0.3.0 (v0.2.0 was enough for M0 alone), Irodori >= v0.2.0 (optional: Ryouiki). Details: [docs/relations.md](docs/relations.md#requires).

## Documentation

All project documentation lives in [`docs/`](docs/).

| Doc | What it covers |
|-----|----------------|
| [docs/overview.md](docs/overview.md) | What the project is, in/out of scope, summary |
| [docs/architecture.md](docs/architecture.md) | Suggested layout, API sketch, best approaches, tradeoffs |
| [docs/contract.md](docs/contract.md) | Public headers, versioning, API stability, decisions, open items |
| [docs/keymap.md](docs/keymap.md) | Every key a form understands, per field kind |
| [docs/relations.md](docs/relations.md) | Requires table, place in the stack and relation to other packages |
| [docs/tech-stack.md](docs/tech-stack.md) | Language (C17), build, platform and library choices |
| [docs/milestones.md](docs/milestones.md) | Milestones M0-M3 (checklists, verified scope) and success metrics |
| [docs/roadmap.md](docs/roadmap.md) | Backlog of features beyond M3 (not a promise) |
| [docs/security.md](docs/security.md) | Security considerations and threat notes |
| [docs/development.md](docs/development.md) | Build, test and run locally (Podman and native gcc), dependencies, standalone mode |

## Root files

- `CHANGELOG.md` - release notes (versions follow [docs/contract.md](docs/contract.md#versioning))
- `Containerfile` - Linux build/test image (Podman or Docker)
- `CONTRIBUTING.md` - rules: compile and test before pushing; at least 5 unit tests per feature (read it before contributing)

## How to reference these docs

- **Inside this repo:** use relative links, e.g. `[architecture](docs/architecture.md)` from the root, or `[relations](relations.md)` between docs.
- **To a section:** append the heading anchor, e.g. `docs/milestones.md#milestones`.
- **From another project:** use plain text `Toi/docs/<doc>.md` or the GitHub URL `https://github.com/Skpow1234/Toi/blob/main/docs/<doc>.md`. Do not use relative `../Toi/...` links.
- **Independence:** repos are independent; a sibling-folder layout (`Foundation/`) is only a local convenience.
- **In chat or commits:** use the short form `Toi/docs/<doc>.md` (for example `Toi/docs/tech-stack.md`).

## Quick start

One field:

```c
#include <toi/toi.h>

char value[64];
ToiTextSpec spec = {"Your name", "type here", value, sizeof value, 0, NULL};
ToiForm form;
ChakaiProgram prog;

toi_form_init_text(&form, &spec);   /* the caller owns the form and the result buffer */
toi_program_init(&prog, &form);     /* init/update/view bundle for chakai_run */
chakai_run(&prog, NULL);            /* Chakai opens the terminal and restores it */

ToiResult r;
if (toi_form_finished(&form, &r) && r.ok) { /* r.value is `value` */ }
toi_form_wipe(&form);               /* zero the buffer when you are done with it */
```

Several fields with validation (the full program is `examples/signup_form.c`):

```c
static const char *const plans[] = {"Free", "Pro", "Team"};
char user[32], pass[64];
int plan;
bool terms;
ToiTextSpec u = {"Username", NULL, user, sizeof user, 20, NULL};
ToiTextSpec p = {"Password", NULL, pass, sizeof pass, 0, NULL};
ToiSelectSpec s = {"Plan", plans, 3, -1, 3, &plan};
ToiConfirmSpec c = {"Accept the terms?", false, &terms};
ToiRules need_3 = {true, 3}, need_8 = {true, 8}, need = {true, 0};

toi_form_init(&form);
toi_form_set_rules(&form, toi_form_add_text(&form, &u), &need_3);
toi_form_set_rules(&form, toi_form_add_password(&form, &p), &need_8);
toi_form_set_rules(&form, toi_form_add_select(&form, &s), &need);
toi_form_set_rules(&form, toi_form_add_confirm(&form, &c), &need);
toi_program_init(&prog, &form);
chakai_run(&prog, NULL);            /* the values are in user, pass, plan, terms when submitted */
toi_form_wipe(&form);               /* wipes the password too */
```

### Fields

| Field | Add with | Value lands in | Rules (`ToiRules`) |
|-------|----------|----------------|--------------------|
| Text | `toi_form_add_text` | the caller's `char` buffer | `required`, `min_chars` |
| Password | `toi_form_add_password` | the caller's `char` buffer (drawn as `*`, wiped on cancel) | `required`, `min_chars` |
| Select | `toi_form_add_select` | the caller's `int` (index, -1 = none) | `required` (something chosen) |
| Confirm | `toi_form_add_confirm` | the caller's `bool` | `required` (must be Yes) |

A form holds up to 8 fields. Messages are shown under the field (`This field is required.`, `Must be at least N characters.`, `Choose one of the options.`, `You must answer Yes.`); `toi_form_set_error` sets your own.

### Keys

Tab / Shift+Tab move between fields (Up / Down too, except inside a select), Enter goes to the next field or submits on the last one (a field with an error does not let go; submit validates every field), Esc or Ctrl+C cancels and wipes every buffer. The other keys belong to the focused field. Full table: [docs/keymap.md](docs/keymap.md).

Run the demos (`text_form` and `signup_form`; they print the result on stderr after leaving the alternate screen; exit 0 submitted, 2 cancelled, 1 error) and the tests with the commands in [docs/development.md](docs/development.md). API and decisions: [docs/contract.md](docs/contract.md).
## Tech stack at a glance

C17. See [docs/tech-stack.md](docs/tech-stack.md) for details.

Build and run: [docs/development.md](docs/development.md) (Podman `Containerfile` included).
