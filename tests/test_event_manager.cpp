#include "EventManager.h"
#include "TestHarness.h"

TEST(manager_create_and_find_event) {
    EventManager m;
    int id = m.createEvent("Conf", "2026-05-01", "Hall", 5);
    CHECK(m.findEvent(id) != nullptr);
    CHECK(m.findEventByName("conf")->id() == id);
    CHECK(m.findEventByName("missing") == nullptr);
}

TEST(manager_rejects_invalid_input) {
    EventManager m;
    CHECK_THROWS(m.createEvent("", "2026-05-01", "Hall", 5));
    CHECK_THROWS(m.createEvent("A|B", "2026-05-01", "Hall", 5));
    CHECK_THROWS(m.createEvent("A", "2026-05-01", "Hall", 0));
    m.createEvent("A", "2026-05-01", "Hall", 1);
    CHECK_THROWS(m.createEvent("a", "2026-05-02", "Hall", 1));
}

TEST(manager_register_attendee_unique_email) {
    EventManager m;
    int id = m.registerAttendee("Ann", "ann@x.com");
    CHECK(m.findAttendeeByEmail("ANN@x.com")->id == id);
    CHECK_THROWS(m.registerAttendee("Ann2", "ann@x.com"));
}

TEST(manager_booking_flow_with_waitlist_promotion) {
    EventManager m;
    int e = m.createEvent("Show", "2026-06-01", "Arena", 1);
    int a = m.registerAttendee("A", "a@x.com");
    int b = m.registerAttendee("B", "b@x.com");
    CHECK(m.book(e, a) == Event::BookResult::Confirmed);
    CHECK(m.book(e, b) == Event::BookResult::Waitlisted);
    Event::CancelResult r = m.cancel(e, a);
    CHECK(r.promotedAttendeeId.has_value());
    CHECK(*r.promotedAttendeeId == b);
    CHECK(m.findEvent(e)->isConfirmed(b));
}

TEST(manager_unknown_ids_throw) {
    EventManager m;
    int e = m.createEvent("Show", "2026-06-01", "Arena", 1);
    CHECK_THROWS(m.book(999, 1));
    CHECK_THROWS(m.book(e, 999));
    CHECK_THROWS(m.cancel(e, 999));
}

TEST(manager_delete_event_frees_name) {
    EventManager m;
    int e = m.createEvent("Show", "2026-06-01", "Arena", 1);
    CHECK(m.deleteEvent(e));
    CHECK(!m.deleteEvent(e));
    CHECK(m.findEventByName("Show") == nullptr);
    CHECK(m.events().empty());
    m.createEvent("Show", "2026-06-02", "Arena", 1);
}

TEST(manager_date_validation_rejects_invalid_dates) {
    EventManager m;
    CHECK_THROWS(m.createEvent("Bad1", "banana", "Hall", 5));
    CHECK_THROWS(m.createEvent("Bad2", "2026-13-01", "Hall", 5));
    CHECK_THROWS(m.createEvent("Bad3", "2026-02-29", "Hall", 5));
    int leap = m.createEvent("Leap", "2024-02-29", "Hall", 5);
    CHECK(m.findEvent(leap) != nullptr);
}

TEST(manager_update_event_guards_capacity_and_promotes) {
    EventManager m;
    int e = m.createEvent("Show", "2026-06-01", "Arena", 1);
    int a = m.registerAttendee("A", "a@x.com");
    int b = m.registerAttendee("B", "b@x.com");
    int c = m.registerAttendee("C", "c@x.com");
    m.book(e, a);
    m.book(e, b);
    m.book(e, c);

    auto promoted = m.updateEvent(e, "Show 2", "2026-06-02", "Stage", 2);
    CHECK_EQ(promoted.size(), std::size_t{1});
    CHECK_EQ(promoted[0], b);
    CHECK(m.findEvent(e)->isConfirmed(b));
    CHECK(m.findEvent(e)->isWaitlisted(c));
    CHECK(m.findEventByName("Show") == nullptr);
    CHECK(m.findEventByName("show 2")->id() == e);

    CHECK_THROWS(m.updateEvent(e, "Show 2", "2026-06-02", "Stage", 1));
}

TEST(manager_update_and_delete_attendee) {
    EventManager m;
    int e = m.createEvent("Show", "2026-06-01", "Arena", 1);
    int a = m.registerAttendee("A", "a@x.com");
    int b = m.registerAttendee("B", "b@x.com");
    m.book(e, a);
    m.book(e, b);

    m.updateAttendee(a, "Alice", "alice@x.com");
    CHECK(m.findAttendeeByEmail("a@x.com") == nullptr);
    CHECK_EQ(m.findAttendeeByEmail("ALICE@x.com")->id, a);

    CHECK(m.deleteAttendee(a));
    CHECK(!m.deleteAttendee(a));
    CHECK(m.findAttendee(a) == nullptr);
    CHECK(m.findEvent(e)->isConfirmed(b));
}

TEST(manager_events_sorted) {
    EventManager m;
    m.createEvent("Zebra", "2026-08-01", "H", 5, "", "02:00 PM");
    m.createEvent("Alpha", "2026-07-01", "H", 10, "", "03:00 PM");
    m.createEvent("Morning", "2026-07-01", "H", 10, "", "09:00 AM");

    auto byName = m.eventsSorted(EventManager::SortField::Name);
    CHECK_EQ(byName[0]->name(), std::string("Alpha"));
    CHECK_EQ(byName[1]->name(), std::string("Morning"));
    CHECK_EQ(byName[2]->name(), std::string("Zebra"));

    auto byDate = m.eventsSorted(EventManager::SortField::Date);
    CHECK_EQ(byDate[0]->name(), std::string("Morning"));
    CHECK_EQ(byDate[1]->name(), std::string("Alpha"));
    CHECK_EQ(byDate[2]->name(), std::string("Zebra"));

    auto byCapDesc = m.eventsSorted(EventManager::SortField::Capacity, EventManager::SortOrder::Descending);
    CHECK_EQ(byCapDesc[0]->capacity(), 10);
    CHECK_EQ(byCapDesc[2]->capacity(), 5);
}

TEST(manager_time_validation_and_email_trim) {
    EventManager m;
    int e = m.createEvent("  Keynote  ", "2026-10-15", "Hall", 10, "", "9:05 pm");
    CHECK_EQ(m.findEvent(e)->name(), std::string("Keynote"));
    CHECK_EQ(m.findEvent(e)->time(), std::string("09:05 PM"));

    CHECK_THROWS(m.createEvent("BadT1", "2026-10-15", "Hall", 5, "", "0:00 AM"));
    CHECK_THROWS(m.createEvent("BadT2", "2026-10-15", "Hall", 5, "", "13:00 PM"));
    CHECK_THROWS(m.createEvent("BadT3", "2026-10-15", "Hall", 5, "", "09:60 AM"));
    CHECK_THROWS(m.createEvent("BadT4", "2026-10-15", "Hall", 5, "", "09:00 XM"));
    CHECK_THROWS(m.createEvent("Spaces", "2026-10-15", "   ", 5));
    CHECK_THROWS(m.registerAttendee("Bob", "not-an-email"));
}
