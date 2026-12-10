#include <cstdio>
#include <sstream>
#include "EventManager.h"
#include "Menu.h"
#include "TestHarness.h"

TEST(menu_create_book_cancel_save_load_roundtrip) {
    const std::string path = "sem_menu_test.tmp";
    std::remove(path.c_str());

    std::istringstream in(
        "1\nGala\n2026-12-01\n7\n30\nPM\nMain Hall\n1\nEvening gala\n"
        "3\nAlice\nalice@example.com\n"
        "3\nBob\nbob@example.com\n"
        "4\n1\n1\n"
        "4\n1\n2\n"
        "5\n1\n1\n"
        "6\n1\n"
        "17\n"
        "10\n"
        "0\n");
    std::ostringstream out;
    EventManager manager;
    Menu menu(manager, in, out, path);
    menu.run();

    const std::string output = out.str();
    CHECK(output.find("Created event #1") != std::string::npos);
    CHECK(output.find("Registered attendee #1") != std::string::npos);
    CHECK(output.find("Registered attendee #2") != std::string::npos);
    CHECK(output.find("Booking confirmed") != std::string::npos);
    CHECK(output.find("Event full: added to waiting list") != std::string::npos);
    CHECK(output.find("Promoted from waiting list: #2 Bob <bob@example.com>") != std::string::npos);
    CHECK(output.find("Notes: Evening gala") != std::string::npos);
    CHECK(output.find("#2 Bob <bob@example.com> | confirmed 1 | waitlist 0") != std::string::npos);
    CHECK(output.find("Saved to " + path) != std::string::npos);

    EventManager reloaded;
    std::istringstream in2("11\n2\n0\n");
    std::ostringstream out2;
    Menu menu2(reloaded, in2, out2, path);
    menu2.run();

    std::remove(path.c_str());
    CHECK(out2.str().find("Loaded from " + path) != std::string::npos);
    CHECK(out2.str().find("#1 Gala | 2026-12-01 07:30 PM | Main Hall | seats 0/1 | waitlist 0") != std::string::npos);
}

TEST(menu_handles_invalid_input_and_unknown_option) {
    std::istringstream in("99\n1\n\n2026-12-01\n9\n0\nAM\nHall\n5\n\n4\nabc\n0\n");
    std::ostringstream out;
    EventManager manager;
    Menu menu(manager, in, out, "unused.tmp");
    menu.run();

    const std::string output = out.str();
    CHECK(output.find("Unknown option") != std::string::npos);
    CHECK(output.find("Error: event name must not be empty") != std::string::npos);
    CHECK(output.find("Error: 'abc' is not a valid number") != std::string::npos);
}
