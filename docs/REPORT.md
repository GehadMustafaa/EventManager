# Smart Event Management System — Technical Report Summary

## 1. Data Structure Mapping

| Structure | Implementation | Role in System | Design Rationale |
|---|---|---|---|
| Singly linked list | `EventList` (`head_` and `tail_` pointers) | Stores all `Event` objects in creation order | O(1) tail append, stable pointers for secondary indexes, no array reallocation |
| Linked FIFO queue | `Queue<int>` inside `Event` | Ordered waiting list of attendee IDs | Strict FIFO guarantees fair first-come promotion on seat release; O(1) enqueue/dequeue |
| Hash table (separate chaining) | `HashTable<K, V>` (16 initial buckets, `kMaxLoadFactor = 0.75`, 2x rehash) | Event ID/name indexes, attendee ID/email indexes, per-event `confirmed_` and `waitlistSet_` sets | O(1) average lookup, insertion, deletion, and duplicate guard |
| Snapshot stack | `SnapshotStack` (`std::vector<Snapshot>`) | Full state checkpoints for GUI `Ctrl+Z` undo | Deterministic rollback across multi-entity operations |

## 2. Operation Complexity

Let *n* = number of events, *a* = number of attendees, *c* = confirmed attendees in an event, *w* = waiting list size of an event.

| Operation | Average Time | Worst Time | Notes |
|---|---|---|---|
| Create event | O(1) amortized | O(n) | List tail append + two hash index inserts |
| Update event | O(1 + p) | O(n + p) | Updates fields; promotes *p* waitlisted attendees if capacity grows |
| Find event by ID or name | O(1) | O(n) | Separate-chaining hash index |
| Find event by ID (list scan) | O(n) | O(n) | Linear baseline used in benchmark comparison |
| Delete event | O(n) | O(n) | Hash index erase O(1) + singly linked list node removal O(n) |
| Register / find attendee | O(1) | O(a) | Dual hash index (`attendeesById_`, `attendeeIdByEmail_`) |
| Delete attendee | O(n + c_total) | O(n * w + a) | Cancels across events and removes from attendee indexes |
| Book ticket | O(1) amortized | O(c + w) | O(1) duplicate check via `confirmed_` + `waitlistSet_`; O(1) confirm or enqueue |
| Cancel confirmed booking (+ promote) | O(1) amortized | O(c + w) | Hash erase + O(1) `Queue::dequeue()` + hash insert |
| Cancel waitlisted booking | O(w) | O(w) | Linear removal from `Queue<int>` + O(1) `waitlistSet_.erase()` |
| Save / load (`Storage` V\|2) | O(n + a + bookings) | O(n + a + bookings) | Single pass over all records; atomic `.tmp` + `.bak` write |

Space complexity: **O(n + a + bookings)**.

## 3. Empirical Benchmark (`sem_bench`)

Measured on Release/Debug desktop run (`sem_bench.exe`):

| N | List Find (us/op) | Hash Find (us/op) | Queue Enq+Deq (us/op) | Book (us/op) | Cancel+Promote (us/op) |
|---|---|---|---|---|---|
| 1,000 | 1.73300 | 0.01820 | 0.07290 | 0.48390 | 0.28840 |
| 10,000 | 21.93400 | 0.18480 | 0.06332 | 0.42917 | 0.34754 |
| 100,000 | 1175.05840 | 0.13710 | 0.06141 | — | — |

At *N = 100,000*, hash lookup (`0.137 us/op`) outperforms linked-list traversal (`1,175.06 us/op`) by **~8,570x**, confirming O(1) vs O(n) scaling.

## 4. Test Verification

- **Core & CLI Suite (`sem_tests`):** **40 passed, 0 failed** (covers `Queue`, `HashTable`, `EventList`, `Event`, `EventManager`, `Storage` V|1 & V|2, `.bak` recovery, `SnapshotStack`, and `Menu`).
- **GUI Verification Suite (`sem_gui_tests`):** **8 passed, 0 failed** (covers fuzzy Command Palette, focus restoration, corrupt-file degraded mode, empty vs filter-empty transitions, explicit save validation, OKLCH high-contrast hierarchy, Quick Book auto-advance, focus chain, 500-row latency, and pixel-measured header-to-cell alignment).

## 5. Key Design Decisions

- **Dual-Index Waitlist (`waitlist_` + `waitlistSet_`):** Combining a FIFO `Queue<int>` with a `HashTable<int, bool>` makes `isWaitlisted()` O(1) while preserving strict arrival order for promotions.
- **Move-Only Resource Ownership:** `Event`, `EventList`, and `Queue` disable copying and enforce RAII move semantics, preventing accidental duplication of seat and waitlist state.
- **Case-Insensitive Uniqueness:** Event names and attendee emails are normalized to lowercase in lookup indexes while preserving display casing.
- **Safe Delimited Persistence (`V|2`):** Text fields reject `|` and newlines (multiline descriptions escape/unescape `\n`) to guarantee lossless round-trips alongside atomic `.tmp` + `.bak` writes.
