#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "utils.h"
#include "booking.h"

#define SCHEDULE_FILE PUBLIC_DIR "/common_schedule.txt"

static int validWord(const char *s, size_t max) {
    if (!*s || strlen(s) > max) return 0;
    for (; *s; s++)
        if (!isalnum((unsigned char)*s) && *s != '_') return 0;
    return 1;
}

static int validDate(const char *s) {
    if (strlen(s) != 10 || s[4] != '-' || s[7] != '-') return 0;
    for (int i = 0; i < 10; i++)
        if (i != 4 && i != 7 && !isdigit((unsigned char)s[i])) return 0;

    int year = atoi(s), month = atoi(s + 5), day = atoi(s + 8);
    int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0) daysInMonth[1] = 29;
    return month >= 1 && month <= 12 && day >= 1 && day <= daysInMonth[month - 1];
}

static int isPastDate(const char *date) {
    char today[16];
    time_t now = time(NULL);
    strftime(today, sizeof(today), "%Y-%m-%d", localtime(&now));
    return strcmp(date, today) < 0;
}

static void upper(char *s) {
    for (; *s; s++) *s = toupper((unsigned char)*s);
}

void viewSchedulesPrompt(void) {
    if (runUser("cat -- " SCHEDULE_FILE) != 0) printf("Could not read the schedule.\n");
}

void bookTicketPrompt(void) {
    char route[INPUT_LEN], date[INPUT_LEN], seat[INPUT_LEN], cmd[CMD_LEN], display[CMD_LEN];

    viewSchedulesPrompt();
    readNonEmpty("Route ID to book (e.g. R1): ", route, sizeof(route));
    upper(route);
    if (!validWord(route, 10)) {
        printf("Invalid route ID.\n");
        return;
    }
    snprintf(cmd, sizeof(cmd), "grep -q '^%s ' " SCHEDULE_FILE, route);
    if (runUserShow("", cmd) != 0) {
        printf("Route '%s' is not in the schedule.\n", route);
        return;
    }

    readNonEmpty("Travel date (YYYY-MM-DD): ", date, sizeof(date));
    if (!validDate(date)) {
        printf("Invalid date. Use the format YYYY-MM-DD, for example 2027-01-15.\n");
        return;
    }
    if (isPastDate(date)) {
        printf("This date has already passed. Choose today or a later date.\n");
        return;
    }
    readNonEmpty("Seat (e.g. 12A): ", seat, sizeof(seat));
    upper(seat);
    if (!validWord(seat, 4)) {
        printf("Invalid seat. Use up to 4 letters or digits.\n");
        return;
    }

    snprintf(display, sizeof(display),
             "printf 'TICKET ...' > tickets/ticket_<N>.txt && echo '<N> %s %s CONFIRMED' >> booking.txt",
             route, date);
    snprintf(cmd, sizeof(cmd),
             "cd %s && mkdir -p tickets && n=1001 && while [ -e tickets/ticket_$n.txt ]; do n=$((n+1)); done && "
             "r=$(grep -m1 '^%s ' " SCHEDULE_FILE ") && "
             "printf 'TICKET #%%s\\nPassenger: %%s\\nRoute: %%s\\nDate: %%s\\nSeat: %%s\\n' "
             "\"$n\" %s \"$r\" %s %s > tickets/ticket_$n.txt && "
             "echo \"$n %s %s CONFIRMED\" >> booking.txt && "
             "echo \"Booked ticket #$n:\" && cat tickets/ticket_$n.txt",
             q(currentUser.home), route, q(currentUser.username), q(date), q(seat), route, date);
    if (runUserShow(display, cmd) != 0) printf("Booking failed.\n");
}

void assignDriverPrompt(void) {
    char route[INPUT_LEN], driver[INPUT_LEN], dir[PATHBUF], cmd[CMD_LEN], display[CMD_LEN];

    if (!isAdmin()) {
        printf("Access denied: only the admin can assign drivers.\n");
        return;
    }
    runUser("cat -- " ADMIN_DIR "/schedules.txt");
    readNonEmpty("Route ID (e.g. R1): ", route, sizeof(route));
    upper(route);
    if (!validWord(route, 10)) {
        printf("Invalid route ID.\n");
        return;
    }
    snprintf(cmd, sizeof(cmd), "grep -q '^%s,' " ADMIN_DIR "/schedules.txt", route);
    if (runUserShow("", cmd) != 0) {
        printf("Route '%s' is not in schedules.txt.\n", route);
        return;
    }

    readNonEmpty("Driver username (e.g. driver1): ", driver, sizeof(driver));
    snprintf(dir, sizeof(dir), DRIVERS_DIR "/%s", driver);
    if (!validWord(driver, 20) || !userPathExists(dir)) {
        printf("Driver '%s' not found (a driver's folder is created on their first login).\n", driver);
        return;
    }

    snprintf(display, sizeof(display),
             "sed -i 's/^%s,\\(.*\\),[^,]*$/%s,\\1,%s/' schedules.txt && "
             "echo 'Assigned by admin: ...' >> %s/schedule.txt",
             route, route, driver, dir);
    snprintf(cmd, sizeof(cmd),
             "cd " ADMIN_DIR " && sed -i 's/^%s,\\(.*\\),[^,]*$/%s,\\1,%s/' schedules.txt && "
             "echo \"Assigned by admin: $(grep -m1 '^%s,' schedules.txt)\" >> %s/schedule.txt && "
             "cat schedules.txt",
             route, route, driver, route, q(dir));
    if (runUserShow(display, cmd) == 0) printf("Driver '%s' assigned to route %s.\n", driver, route);
    else printf("Could not assign the driver.\n");
}
