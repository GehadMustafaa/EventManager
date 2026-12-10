#include <cstdio>
#include <fstream>
#include "EventManager.h"
#include "Snapshot.h"
#include "Storage.h"
#include "TestHarness.h"

TEST(storage_round_trip_preserves_state_and_waitlist_order) {
    const std::string path = "sem_roundtrip.tmp";
    EventManager original;
    int e = original.createEvent("Show", "2026-06-01", "Arena", 1);
    int a = original.registerAttendee("A", "a@x.com");
    int b = original.registerAttendee("B", "b@x.com");
    int c = original.registerAttendee("C", "c@x.com");
    original.book(e, a);
    original.book(e, b);
    original.book(e, c);
    Storage::save(original, path);

    EventManager restored;
    Storage::load(restored, path);
    std::remove(path.c_str());

    const Event* ev = restored.findEvent(e);
    CHECK(ev != nullptr);
    CHECK(ev->isConfirmed(a));
    CHECK(ev->waitlistIds() == std::vector<int>({b, c}));
    CHECK(restored.findAttendeeByEmail("c@x.com")->id == c);
    CHECK(restored.registerAttendee("D", "d@x.com") == c + 1);
}

TEST(storage_load_missing_file_throws) {
    EventManager m;
    CHECK_THROWS(Storage::load(m, "does_not_exist.tmp"));
}

TEST(storage_load_malformed_file_throws_and_clears) {
    const std::string path = "sem_bad.tmp";
    {
        std::ofstream f(path);
        f << "A|1|Name\n";
    }
    EventManager m;
    CHECK_THROWS(Storage::load(m, path));
    std::remove(path.c_str());
    CHECK(m.attendees().empty());
}

TEST(storage_load_corrupt_mid_record_clears_partial_state) {
    const std::string path = "sem_corrupt_mid.tmp";
    {
        std::ofstream f(path);
        f << "V|1\n"
          << "A|1|Alice|alice@x.com\n"
          << "E|1|Gala|2026-06-01|Hall|10\n"
          << "C|999|1\n";
    }
    EventManager m;
    CHECK_THROWS(Storage::load(m, path));
    std::remove(path.c_str());
    CHECK(m.attendees().empty());
    CHECK(m.events().empty());
}

TEST(storage_load_unsupported_version_throws) {
    const std::string path = "sem_bad_ver.tmp";
    {
        std::ofstream f(path);
        f << "V|99\nA|1|Alice|alice@x.com\n";
    }
    EventManager m;
    CHECK_THROWS(Storage::load(m, path));
    std::remove(path.c_str());
}

TEST(storage_export_csv_escapes_commas_and_quotes) {
    const std::string path = "sem_export.csv";
    EventManager m;
    int e = m.createEvent("Gala, \"2026\"", "2026-06-01", "Main Hall", 5);
    int a = m.registerAttendee("Alice", "alice@x.com");
    m.book(e, a);
    Storage::exportCsv(m, path);

    std::ifstream in(path);
    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();
    std::remove(path.c_str());

    CHECK(content.find("Section,ID,Field1,Field2,Field3,Field4,Field5,Field6") != std::string::npos);
    CHECK(content.find("\"Gala, \"\"2026\"\"\"") != std::string::npos);
    CHECK(content.find("Booking,1,1,Confirmed") != std::string::npos);
}

TEST(storage_preserves_multiline_event_description_and_time) {
    const std::string path = "sem_desc.tmp";
    EventManager original;
    int e = original.createEvent("Conf", "2026-09-10", "Center", 20, "Line 1\nLine 2 | pipe", "04:15 PM");
    int e2 = original.createEvent("EmptyDesc", "2026-09-11", "Room", 10, "", "11:45 AM");
    Storage::save(original, path);

    EventManager restored;
    Storage::load(restored, path);
    std::remove(path.c_str());

    const Event* ev = restored.findEvent(e);
    CHECK(ev != nullptr);
    CHECK_EQ(ev->description(), std::string("Line 1\nLine 2 | pipe"));
    CHECK_EQ(ev->time(), std::string("04:15 PM"));

    const Event* ev2 = restored.findEvent(e2);
    CHECK(ev2 != nullptr);
    CHECK_EQ(ev2->description(), std::string(""));
    CHECK_EQ(ev2->time(), std::string("11:45 AM"));
}

TEST(storage_loads_legacy_format_without_version_or_time) {
    const std::string path = "sem_legacy.tmp";
    {
        std::ofstream f(path);
        f << "A|1|Alice|alice@x.com\n"
          << "E|1|Legacy|2026-05-01|Hall|5\n"
          << "C|1|1\n";
    }
    EventManager m;
    Storage::load(m, path);
    std::remove(path.c_str());
    const Event* ev = m.findEvent(1);
    CHECK(ev != nullptr);
    CHECK_EQ(ev->time(), std::string("09:00 AM"));
    CHECK(ev->isConfirmed(1));
}

TEST(snapshot_stack_restores_previous_state) {
    EventManager m;
    SnapshotStack undo;
    int e = m.createEvent("Workshop", "2026-10-01", "Lab", 5, "", "10:30 AM");
    undo.push(m);
    m.updateEvent(e, "Renamed", "2026-10-02", "Lab 2", 8, "Notes", "02:00 PM");
    CHECK_EQ(m.findEvent(e)->name(), std::string("Renamed"));
    CHECK(undo.undo(m));
    CHECK_EQ(m.findEvent(e)->name(), std::string("Workshop"));
    CHECK_EQ(m.findEvent(e)->time(), std::string("10:30 AM"));
}

TEST(storage_creates_backup_and_restores_after_corruption) {
    const std::string path = "sem_bak_test.db";
    std::remove(path.c_str());
    std::remove(Storage::backupPath(path).c_str());

    EventManager m;
    int e1 = m.createEvent("First", "2026-08-01", "Hall", 10);
    Storage::save(m, path);
    CHECK(!Storage::hasBackup(path));

    m.createEvent("Second", "2026-08-02", "Hall", 20);
    Storage::save(m, path);
    CHECK(Storage::hasBackup(path));

    {
        std::ofstream bad(path);
        bad << "CORRUPT|LINE\n";
    }
    EventManager loaded;
    CHECK_THROWS(Storage::load(loaded, path));

    Storage::restoreBackup(loaded, path);
    CHECK(loaded.findEvent(e1) != nullptr);
    CHECK_EQ(loaded.events().size(), std::size_t{1});

    std::remove(path.c_str());
    std::remove(Storage::backupPath(path).c_str());
}
