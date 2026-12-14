# Car Parking Management System

A small first-semester project with a C++ REST API and a plain JavaScript frontend. Parking records are saved in `data/parking_records.json` so they survive restarts.

## What it does

- Record a vehicle's number, type, and entry time.
- Record its exit and calculate the fee (rounded up to a whole hour).
- Search a vehicle number and display its parking visits.
- Show a daily report of completed visits and revenue.

## Design

The backend uses a few small classes: `ParkingRecord` represents one visit, `ParkingLot` applies the parking rules, `JsonFileStorage` reads and writes records, and `ApiServer` exposes the HTTP endpoints. The frontend is plain HTML/CSS/JavaScript and calls the API with `fetch`.

The JSON file is a good beginner choice for a small, single-user project. It is easy to inspect and needs no database server. It is not suitable for multiple backend processes writing at once or large datasets. SQLite is a strong next step: it is a single-file database, works well from C++ through SQLite's C API, and supports safe queries and constraints.

## Requirements

- CMake 3.20+
- A C++17 compiler
- Internet access on the first CMake configure, to fetch the two small header-only dependencies (`cpp-httplib` and `nlohmann/json`)

## Build and run the backend (PowerShell)

From the project root:

```powershell
cmake -S backend -B backend/build
cmake --build backend/build --config Release
./backend/build/Release/parking_server.exe
```

If your generator puts the executable somewhere else, run `parking_server.exe` from that build directory. The API listens on `http://localhost:8080`. Set `PARKING_DATA_FILE` to change the JSON file path and `PARKING_HOURLY_RATE` to change the hourly rate (default: 5).

## Run the frontend

In a second terminal, serve the `frontend` folder with any static file server. For example, if Python is installed:

```powershell
python -m http.server 5500 --directory frontend
```

Open `http://localhost:5500`. The frontend expects the API at `http://localhost:8080`.

## API

All request and response bodies use JSON.

| Method | Path | Purpose |
| --- | --- | --- |
| `POST` | `/api/entries` | Start parking: `{"vehicleNumber":"ABC-123","vehicleType":"Car"}` |
| `POST` | `/api/exits` | Finish the active visit: `{"vehicleNumber":"ABC-123"}` |
| `GET` | `/api/vehicles?number=ABC-123` | Find all visits for a number |
| `GET` | `/api/reports/daily?date=2026-12-13` | Completed visits and revenue for a local calendar date |
| `GET` | `/api/health` | Check that the server is running |

The backend records timestamps in UTC ISO 8601 format. The daily report groups visits by their UTC entry date. For an entry without an exit, the report includes the visit with no fee yet.

## Ideas for later

- Add input for the hourly rate and vehicle types.
- Add a proper SQLite storage class without changing the HTTP endpoints.
- Add authentication only if you later expose the server beyond your own computer.
