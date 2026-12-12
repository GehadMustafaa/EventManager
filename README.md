# Smart Event Management System

Desktop and CLI event manager written in C++17 and Qt 6 Widgets for scheduling events, registering attendees, managing bookings, and automating FIFO waiting lists.

**Public Repository:** https://github.com/GehadMustafaa/EventManager

---

## Team Members

| Student Name | University ID |
|---|---|
| Mustafa Muhammed Eid | `25030187` |
| Abdullah Alaa Ezzat | `25030432` |
| Gehad Mustafa Kassem | `25030511` |
| Toaa Sharkawy Farrag | `25030129` |
| Menna Eslam Mohamed | `25030516` |
| Roaa Mohamed Ali Elsayed | `25030539` |

---

## Highlights

- **Event Management** — Create, edit, search, sort (`id`, `name`, `date`, `capacity`, `booked`), filter (`All`, `Open`, `Almost Full`, `Full`), and delete events with calendar date (`YYYY-MM-DD`), 12-hour time (`hh:mm AM/PM`), venue, capacity, and multi-line description.
- **Attendees & FIFO Waitlists** — Register, edit, search, and delete attendees with case-insensitive unique email checks. Bookings automatically move to a FIFO queue when an event is full and promote the next waitlisted attendee on cancellation or capacity increase.
- **Desktop GUI (`sem_gui`)** — 3-pane master-detail workspace featuring OKLCH 4-mode themes (Light, Dark, Light High Contrast, Dark High Contrast), monoline SVG icons & spot illustrations, Windows-native motion curves with Reduce Motion support, fuzzy `Ctrl+K` Command Palette, `Ctrl+Z` snapshot undo with toast notifications, and inline validation.
- **Atomic Persistence (`V|2`)** — Writes safely via `.tmp` staging and `.bak` backup, reads legacy v1 files, exports CSV, and enters recovery mode if a data file is corrupted instead of overwriting user data.
- **Interactive CLI (`sem`)** — 17-action console menu sharing the same `sem_core` engine and `V|2` file format.

---

## Build and Run

**Requirements:** C++17 compiler (GCC 9+, Clang 10+, or MSVC 2019+), CMake 3.16+, and Qt 6 (Widgets + Svg) for the GUI.

```bash
cmake -S . -B build
cmake --build build
```

Run either application (passing an optional file path lets both read the same database):

```bash
./build/sem_gui [data-file]   # Qt desktop app (defaults to per-user AppDataLocation)
./build/sem [data-file]       # Console menu (defaults to data/events.db)
```

Run the automated test suites and empirical benchmark:

```bash
ctest --test-dir build --output-on-failure
./build/sem_tests
./build/sem_gui_tests
./build/sem_bench
```

**CMake options:**
- `-DSEM_BUILD_GUI=OFF` — skip `sem_gui` and build core/CLI targets only
- `-DSEM_SANITIZERS=ON` — enable ASan/UBSan on `sem_core` (GCC/Clang)

---

## Keyboard Shortcuts (`sem_gui`)

| Shortcut | Action |
|---|---|
| `Ctrl+K` | Open Command Palette |
| `Ctrl+1` / `Ctrl+2` | Switch between Events and Attendees |
| `/` | Focus search/filter bar |
| `Ctrl+N` / `Ctrl+Shift+N` | New event / Register attendee |
| `Ctrl+E` / `Ctrl+Shift+E` | Edit selected event / attendee |
| `Del` / `Ctrl+Shift+Backspace` | Delete selected event / attendee |
| `Ctrl+B` / `Ctrl+Shift+B` | Book / Cancel quick booking |
| `Ctrl+Z` / `Ctrl+S` | Undo / Save |
| `Ctrl+Shift+D` / `Ctrl+Shift+H` | Toggle Dark Mode / High Contrast |

---

## Repository Structure

```text
include/   Core headers (Event, EventManager, EventList, HashTable, Queue, DateUtil, Snapshot, Storage, Menu)
src/       Core engine implementation and CLI entry point
gui/       Qt 6 Widgets UI, Command Palette, OKLCH themes, SVG Icons, Motion, delegates, and dialogs
scripts/   generate_tokens.py (regenerates gui/ThemeTokens.inc from OKLCH targets)
tests/     Unit and GUI verification tests (TestHarness.h and Qt Test via CTest)
bench/     Empirical complexity benchmark (sem_bench)
docs/      DESIGN.md, REPORT.md, Smart_Event_Management_Report.pdf, Smart_Event_Management_Presentation.pptx
```
