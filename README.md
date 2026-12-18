# Transportation System (OS Task 1)

A terminal menu program in C for Ubuntu. It has three roles: **Admin**, **Driver** and **Passenger**.
Every role is a real Linux user (`tr_<username>`) in a real Linux group, so file access is
enforced by Linux permissions and ACLs, not just by the menu.

## Folder structure (created automatically)

| Path | Owner / group | Mode | Who can access |
|---|---|---|---|
| `/transportation` | root | 755 | everyone can enter |
| `/transportation/admin` | root : tr_admins | 2770 | admins only (vehicles, routes, schedules) |
| `/transportation/drivers/<name>` | tr_\<name\> | 700 + ACL | that driver + admins |
| `/transportation/passengers/<name>` | tr_\<name\> | 700 + ACL | that passenger + admins |
| `/transportation/public` | root : tr_admins | 2775 | everyone reads, admins write (policies, common schedules) |

## Requirements

```bash
sudo apt update
sudo apt install gcc make acl
```

## Build and run

```bash
make          # compile
make run      # same as: sudo ./transport_system
```

It must run with `sudo`, because it creates Linux users and groups and sets permissions.
Run it from the project folder: `credentials.csv` is read from there.

`make reset` deletes `/transportation` and all `tr_` users and groups, for a clean demo.

## Default accounts (credentials.csv)

| Username | Password | Role |
|---|---|---|
| admin | admin123 | admin |
| driver1 | 1234 | driver |
| passenger1 | 1234 | passenger |

New drivers and passengers can register from the main menu.

## What each role can do

| # | Task | Admin | Driver | Passenger |
|---|---|:-:|:-:|:-:|
| 1 | List files/directories | yes | yes | yes |
| 2 | Change permissions (chmod, view ACL) | yes | | |
| 3 | Make/delete files/directories | yes | yes | |
| 4 | Create symbolic links | yes | | |
| 5 | Copy files/directories | yes | | yes |
| 6 | Move files/directories | yes | yes | |
| 7 | Redirection `>` / `>>` | yes | | yes |
| 8 | Aliases | yes | yes | |
| 9 | View with cat / head / tail | yes | yes | yes |
| 10 | Find with find / grep | yes | | yes |
| 11 | Assign a driver to a schedule | yes | | |
| 11 | Book a ticket | | | yes |
| 12 | View schedules | | | yes |

Choosing an option you are not allowed to use prints "Access denied". Drivers and passengers can
only change files inside their own folder. Trying to open another role's folder
(for example `ls /transportation/admin` as a driver) fails with Linux's own `Permission denied`.
The main folders and the users' home folders cannot be deleted or moved, even by the admin.

Every command is printed before it runs, together with the Linux user that runs it, for example
`[tr_driver1]$ mv -- 'route_R1.txt' 'old_schedules/'`.

## Suggested demo

1. **driver1**: `1` list, `9` view `schedule.txt` (head 2), `3` make directory `routes_2027`,
   `6` move `route_R1.txt` into `old_schedules/`, `8` alias `sched='cat schedule.txt'` then use it,
   `1` list `/transportation/admin` → Permission denied.
2. **passenger1**: `5` copy `tickets/ticket_1001.txt` to `ticket_backup.txt`,
   `7` append feedback to `booking.txt`, `10` find `ticket*` / grep `Cairo`,
   `9` view `/transportation/admin/routes.txt` → Permission denied,
   `12` view schedules, `11` book a ticket on `R2` (creates `tickets/ticket_1003.txt` and appends to `booking.txt`).
3. **admin**: `2` chmod `routes.txt` to 640, and view the ACL of `/transportation/drivers/driver1`;
   `4` link `/transportation/public/policy.txt` → `/transportation/drivers/driver1/policy.txt`;
   `5` copy `routes.txt` to `archive/routes_backup.txt`; `10` grep `Cairo` in `/transportation`;
   `11` assign `driver1` to route `R2`.
4. Log in as **driver1** again and `9` view `policy.txt` (the symlink works) and `schedule.txt` (shows the new assignment).
