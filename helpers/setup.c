#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <pwd.h>
#include <sys/stat.h>
#include "setup.h"

static int sh(const char *fmt, ...) {
    char cmd[CMD_LEN];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(cmd, sizeof(cmd), fmt, ap);
    va_end(ap);
    return runRootQuiet(cmd);
}

static void seedFile(const char *path, const char *content, const char *owner, const char *mode) {
    struct stat st;
    if (lstat(path, &st) == 0) return;
    FILE *f = fopen(path, "w");
    if (!f) return;
    fputs(content, f);
    fclose(f);
    sh("chown %s %s && chmod %s %s", owner, q(path), mode, q(path));
}

static const char *roleGroup(const char *role) {
    if (!strcmp(role, "admin")) return GROUP_ADMIN;
    if (!strcmp(role, "driver")) return GROUP_DRIVER;
    return GROUP_PASSENGER;
}

void setupSystem(void) {
    const char *groups[] = {GROUP_ADMIN, GROUP_DRIVER, GROUP_PASSENGER};
    for (int i = 0; i < 3; i++)
        sh("getent group %s >/dev/null || groupadd %s", groups[i], groups[i]);

    sh("mkdir -p " ADMIN_DIR " " DRIVERS_DIR " " PASSENGERS_DIR " " PUBLIC_DIR);
    sh("chown root:root " BASE_DIR " && chmod 755 " BASE_DIR);
    sh("chown root:" GROUP_ADMIN " " ADMIN_DIR " && chmod 2770 " ADMIN_DIR);
    sh("chown root:" GROUP_DRIVER " " DRIVERS_DIR " && chmod 710 " DRIVERS_DIR);
    sh("chown root:" GROUP_PASSENGER " " PASSENGERS_DIR " && chmod 710 " PASSENGERS_DIR);
    sh("chown root:" GROUP_ADMIN " " PUBLIC_DIR " && chmod 2775 " PUBLIC_DIR);
    sh("setfacl -m g:" GROUP_ADMIN ":rwx " DRIVERS_DIR " " PASSENGERS_DIR);
    sh("setfacl -m d:g:" GROUP_ADMIN ":rwx " ADMIN_DIR " " PUBLIC_DIR);

    const char *adm = "root:" GROUP_ADMIN;
    seedFile(ADMIN_DIR "/vehicles.txt",
             "VehicleID,Type,Capacity,Status\n"
             "BUS-101,Bus,50,Active\n"
             "BUS-102,Bus,50,Maintenance\n"
             "VAN-201,Van,14,Active\n"
             "TRAIN-301,Train,300,Active\n", adm, "660");
    seedFile(ADMIN_DIR "/routes.txt",
             "RouteID,From,To,Distance_km,Vehicle\n"
             "R1,Cairo,Alexandria,220,BUS-101\n"
             "R2,Cairo,Giza,25,VAN-201\n"
             "R3,Cairo,Aswan,880,TRAIN-301\n", adm, "660");
    seedFile(ADMIN_DIR "/schedules.txt",
             "RouteID,Departure,Arrival,Driver\n"
             "R1,08:00,11:00,unassigned\n"
             "R2,09:30,10:15,unassigned\n"
             "R3,22:00,08:00,unassigned\n", adm, "660");
    seedFile(ADMIN_DIR "/admin_log.txt", "System log started.\n", adm, "660");
    if (access(ADMIN_DIR "/archive", F_OK) != 0)
        sh("mkdir " ADMIN_DIR "/archive && chown %s " ADMIN_DIR "/archive && chmod 2770 " ADMIN_DIR "/archive", adm);

    seedFile(PUBLIC_DIR "/policy.txt",
             "TRANSPORTATION POLICY\n"
             "1. Passengers must carry a valid ticket.\n"
             "2. Tickets can be refunded up to 24 hours before departure.\n"
             "3. Drivers must report delays to the admin.\n"
             "4. No smoking on any vehicle.\n", adm, "664");
    seedFile(PUBLIC_DIR "/common_schedule.txt",
             "COMMON SCHEDULE (all routes, daily)\n"
             "R1 Cairo -> Alexandria  08:00 - 11:00\n"
             "R2 Cairo -> Giza        09:30 - 10:15\n"
             "R3 Cairo -> Aswan       22:00 - 08:00\n", adm, "664");
}

static void seedDriver(const User *u) {
    char path[PATHBUF], content[1024];

    snprintf(path, sizeof(path), "%s/schedule.txt", u->home);
    snprintf(content, sizeof(content),
             "Schedule for driver %s\n"
             "Sunday    R1 Cairo -> Alexandria 08:00\n"
             "Monday    R2 Cairo -> Giza       09:30\n"
             "Tuesday   R1 Alexandria -> Cairo 14:00\n"
             "Wednesday R3 Cairo -> Aswan      22:00\n", u->username);
    seedFile(path, content, "root", "600");

    snprintf(path, sizeof(path), "%s/route_R1.txt", u->home);
    seedFile(path, "Route R1: Cairo -> Alexandria\nStops: Cairo, Tanta, Damanhour, Alexandria\nDistance: 220 km\n", "root", "600");

    snprintf(path, sizeof(path), "%s/route_R2.txt", u->home);
    seedFile(path, "Route R2: Cairo -> Giza\nStops: Ramses, Dokki, Giza\nDistance: 25 km\n", "root", "600");

    snprintf(path, sizeof(path), "%s/old_schedules", u->home);
    sh("mkdir -p %s", q(path));
}

static void seedPassenger(const User *u) {
    char path[PATHBUF], content[1024];

    snprintf(path, sizeof(path), "%s/tickets", u->home);
    sh("mkdir -p %s", q(path));

    snprintf(path, sizeof(path), "%s/tickets/ticket_1001.txt", u->home);
    snprintf(content, sizeof(content),
             "TICKET #1001\nPassenger: %s\nRoute: R1 Cairo -> Alexandria\nDate: 2026-12-20 08:00\nSeat: 12A\nPrice: 150 EGP\n",
             u->username);
    seedFile(path, content, "root", "600");

    snprintf(path, sizeof(path), "%s/tickets/ticket_1002.txt", u->home);
    snprintf(content, sizeof(content),
             "TICKET #1002\nPassenger: %s\nRoute: R2 Cairo -> Giza\nDate: 2026-12-22 09:30\nSeat: 3B\nPrice: 30 EGP\n",
             u->username);
    seedFile(path, content, "root", "600");

    snprintf(path, sizeof(path), "%s/booking.txt", u->home);
    snprintf(content, sizeof(content),
             "Bookings of %s\n1001 R1 2026-12-20 CONFIRMED\n1002 R2 2026-12-22 CONFIRMED\n", u->username);
    seedFile(path, content, "root", "600");
}

int prepareUser(const User *u) {
    const char *group = roleGroup(u->role);
    struct stat st;

    if (lstat(u->home, &st) == 0 && !S_ISDIR(st.st_mode)) {
        printf("Error: %s is not a real folder. Ask the admin to remove it.\n", u->home);
        return 0;
    }

    if (!getpwnam(u->linuxUser))
        sh("useradd -M -d %s -s /bin/bash -G %s %s", q(u->home), group, u->linuxUser);
    else
        sh("usermod -aG %s %s", group, u->linuxUser);

    struct passwd *pw = getpwnam(u->linuxUser);
    if (!pw) {
        printf("Error: could not create the Linux user %s.\n", u->linuxUser);
        return 0;
    }
    if (!strcmp(u->role, "admin")) return 1;

    if (stat(u->home, &st) == 0 && st.st_uid == pw->pw_uid) return 1;

    sh("mkdir -p %s", q(u->home));
    if (!strcmp(u->role, "driver")) seedDriver(u);
    else seedPassenger(u);

    sh("chown -R %s: %s && chmod -R go= %s", u->linuxUser, q(u->home), q(u->home));
    sh("setfacl -R -m u:%s:rwX,g:" GROUP_ADMIN ":rwX %s", u->linuxUser, q(u->home));
    sh("find %s -type d -exec setfacl -d -m u:%s:rwx,g:" GROUP_ADMIN ":rwx {} +", q(u->home), u->linuxUser);

    if (stat(u->home, &st) != 0 || st.st_uid != pw->pw_uid) {
        printf("Error: could not prepare the folder %s.\n", u->home);
        return 0;
    }
    return 1;
}
