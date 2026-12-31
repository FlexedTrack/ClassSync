# Timetable backend

A REST API for the timetable app, written in C++20 with [Crow](https://crowcpp.org) and SQLite.
It handles registration and login, classes, conflict detection, and the daily and weekly schedules.

## Run it

You need [MSYS2](https://www.msys2.org) with the UCRT64 compiler. If you don't have the packages,
run this in the MSYS2 UCRT64 terminal:

    pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-make mingw-w64-ucrt-x86_64-openssl mingw-w64-ucrt-x86_64-sqlite3

`C:\msys64\ucrt64\bin` must be on your PATH. Crow and Asio are already in `third_party`.
Then, in this folder:

    mingw32-make run     # build and start the server on http://127.0.0.1:8080
    mingw32-make test    # build and run the tests

The first build takes a minute or so because Crow is large. Data is saved in `timetable.db` in the
folder you start the server from. Delete that file while the server is stopped to start fresh.

### "An Application Control policy has blocked this file"

This is Smart App Control, a Windows 11 feature that blocks unsigned programs it does not recognise.
Anything you compile yourself is unsigned, so it can block the server or the tests, and the result
can change from one build to the next. Its setting is under Windows Security > App & browser control.

### Settings

Set these as environment variables before starting, e.g. `$env:PORT = "9000"` in PowerShell.

| Name | Default | Meaning |
|---|---|---|
| `PORT` | `8080` | Port to listen on |
| `HOST` | `127.0.0.1` | `127.0.0.1` allows this computer only; `0.0.0.0` allows others on the network |
| `DB_PATH` | `timetable.db` | Where the data is saved |
| `ALLOWED_ORIGIN` | `*` | The website allowed to call the API, e.g. `http://localhost:3000` |

## Using the API from the frontend

Send and receive JSON. Registering or logging in returns a `token`; send it with every other request
in a header: `Authorization: Bearer <token>`.

<!--
```js
const API = "http://127.0.0.1:8080";

const login = await fetch(`${API}/api/auth/login`, {
  method: "POST",
  headers: { "Content-Type": "application/json" },
  body: JSON.stringify({ email, password }),
});
const { token, user } = await login.json();

const reply = await fetch(`${API}/api/schedule/weekly`, {
  headers: { Authorization: `Bearer ${token}` },
});
const { days } = await reply.json();
```
-->

| Method | Address | Purpose | Success |
|---|---|---|---|
| POST | `/api/auth/register` | Create an account: `name`, `email`, `password` (8-128 characters) | 201 `{token, expires_in, user}` |
| POST | `/api/auth/login` | Log in: `email`, `password` | 200 `{token, expires_in, user}` |
| POST | `/api/auth/logout` | Cancel the token | 204, empty |
| GET | `/api/auth/me` | Who is logged in | 200 `{user}` |
| GET | `/api/classes` | All of the user's classes | 200 `{classes}` |
| POST | `/api/classes` | Add a class | 201 `{class}` |
| GET | `/api/classes/5` | Course details | 200 `{class}` |
| PUT | `/api/classes/5` | Edit a class. Send every field, not only the changed ones | 200 `{class}` |
| DELETE | `/api/classes/5` | Remove a class | 204, empty |
| POST | `/api/classes/check-conflicts` | Check times without saving | 200 `{has_conflict, conflicts}` |
| GET | `/api/schedule/daily` | Today, or add `?date=2026-12-21` or `?day=Monday` | 200 `{date, day, classes}` |
| GET | `/api/schedule/weekly` | Monday to Sunday | 200 `{days: [{day, classes}]}` |
| GET | `/api/health` | Check the server is up (no login needed) | 200 `{status}` |

A token lasts 7 days. `date` is left out of the daily schedule when you ask by `day`. Classes in a
schedule are sorted by start time.

### A class

Only `course_name` and at least one meeting are required.

```json
{
  "course_code": "CS101",
  "course_name": "Intro to Programming",
  "instructor": "Dr. Smith",
  "location": "Room 12",
  "color": "#4F46E5",
  "notes": "Bring a laptop",
  "meetings": [
    { "day": "Monday", "start_time": "09:00", "end_time": "10:30" },
    { "day": "Wednesday", "start_time": "09:00", "end_time": "10:30" }
  ]
}
```

Times are 24-hour `HH:MM`, and a meeting must start and end on the same day.

### Conflicts

Two classes conflict when they share any time on the same day. Back-to-back classes are fine.
Adding or editing a class so that it conflicts saves nothing and returns 409:

```json
{
  "error": "This overlaps with Intro to Programming on Monday 09:00-10:30",
  "conflicts": [
    {
      "class_id": 5,
      "course_code": "CS101",
      "course_name": "Intro to Programming",
      "existing": { "day": "Monday", "start_time": "09:00", "end_time": "10:30" },
      "requested": { "day": "Monday", "start_time": "10:00", "end_time": "11:00" }
    }
  ]
}
```

To warn while the user fills in the form, send `{"meetings": [...]}` to `check-conflicts`. When
editing, include `"class_id": 5` so the class is not compared with itself.

### Errors

Every error is `{"error": "message"}`, plus `"field"` when one input caused it.

| Status | Meaning |
|---|---|
| 400 | Something in the request is missing or invalid |
| 401 | Not logged in, or wrong email or password |
| 404 | No such class (or it belongs to someone else) |
| 405 | That address exists but not with that method |
| 409 | Time conflict, or the email is already registered |
| 413 | The request is larger than 64 KB |
| 500 | A bug or database problem; details are in the server's window |

## Where things are

| File | Contents |
|---|---|
| `src/main.cpp` | Settings and startup |
| `src/routes.cpp` | Every endpoint and its input checks |
| `src/schedule.cpp` | Days, times and conflict detection |
| `src/database.cpp` | Tables and all SQL |
| `src/auth.cpp` | Password hashing and login tokens |
| `tests/tests.cpp` | Tests for everything except `main.cpp` |

## Before putting it on the internet

This is ready for local development. A public server would also need HTTPS, a limit on login attempts
and request size (a reverse proxy such as nginx can do all three), and `ALLOWED_ORIGIN` set to your site.
