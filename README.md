# Workspace Management System in C

A terminal application for managing meeting-room bookings, with automatic pricing, text invoices, usage statistics and a revenue forecast. It is aimed at small companies and coworking spaces. The user interface is in French and runs in the terminal (ncurses, keyboard and mouse); currency is the Tunisian dinar (DT).

* **Language:** C (C11)

* **Libraries:** [cJSON](https://github.com/DaveGamble/cJSON), ncurses, libm

* **Data:** plain JSON files

## Features

| Course task | What the application does | Where | 
| ----- | ----- | ----- | 
| 1\. Data model | `salle` (name, capacity, hourly rate, equipment, status) and `reservation` (id, client, room, start, end, participants, price, status) | `include/utils.h` | 
| 2\. Booking | Checks room capacity, rejects overlapping bookings for the same room, computes `hourly rate x duration` | `verifier_capacite`, `verifier_chevauchement_reservations`, `calculer_tarif` | 
| 3\. Tariffs | Each room has its own hourly rate, stored in a configuration file | `data/salles.json` | 
| 4\. Invoices | One text file per booking with client, room, dates, duration, HT, VAT and TTC | `generer_facture` -> `factures/facture_<id>.txt` | 
| 5\. Statistics | Revenue per room, bookings per month, most popular rooms | `calculer_ca_salle`, `compter_reservations_par_mois`, `calculer_salles_populaires` | 
| 6\. Persistence | Data loaded at startup; every new booking is written to disk immediately | `charger_*`, `creer_reservation` | 
| 7\. Added task | **Revenue forecast per room by linear regression** (ordinary least squares, with R2 reliability) | `entrainer_regression_salle`, `predire_ca_salle` | 

Extras: three colour themes, live dashboard KPIs, search and filters, scrollable invoice preview, full mouse support.

## Build and run

```
# Debian / Ubuntu
sudo apt install build-essential libcjson-dev libncurses-dev

make          # compiles src/main.c, src/ui.c, src/utils.c -> ./gestion_salles
make run      # builds (if needed) and runs ./gestion_salles
make clean    # removes object files and ./gestion_salles

```

Or compile manually with `gcc`:

```
gcc -Wall -Wextra -std=c11 -Iinclude src/main.c src/ui.c src/utils.c -o gestion_salles -lncurses -lcjson -lm
./gestion_salles

```

Run it **from the project root**: the data files are opened with relative paths (`data/...`). A terminal of at least 24 rows x 92 columns shows every panel; smaller terminals get a reduced layout. A 256-colour terminal is recommended (an 8-colour fallback exists).

## Project structure

```
.
|-- include/
|   |-- ui.h                 Public UI entry point (ui_lancer)
|   `-- utils.h              Data structures and business-logic prototypes
|-- src/
|   |-- main.c               Minimal entry point: loads JSON data, calls ui_lancer(), frees memory
|   |-- ui.c                 ncurses interface: themes, widgets, dashboard and 8 screens
|   `-- utils.c              Business logic: loading, validation, pricing, invoices, statistics, forecast
|-- data/
|   |-- salles.json          Rooms and hourly rates (the tariff configuration)
|   `-- reservations.json    All bookings (the persistence file)
|-- factures/                Generated invoices
|-- Makefile
`-- description.txt          Original assignment (French)

```

## Using the application

### Main menu

| Key | Screen | 
| ----- | ----- | 
| `1` | Room catalogue: search by name or equipment, filter by status, detail panel | 
| `2` | Reservations: search by client or room, filter by status, generate an invoice from the list | 
| `3` | New reservation: guided wizard (see below) | 
| `4` | Generate an invoice from a list, or by typing a reservation ID | 
| `5` | Revenue per room, with share of total and proportional bars | 
| `6` | Bookings per month: histogram with year selector and peak month | 
| `7` | Popularity ranking: gold/silver/bronze podium and full table | 
| `8` | Revenue forecast for any chosen month | 
| `9` / `Q` | Quit | 

Common keys: arrows and PgUp/PgDn to move, `/` to search, `S` or `F` to change a filter or sort, `T` to change theme, `Q` or `Esc` to go back (`Esc` first clears an active search). The mouse wheel scrolls, a click selects, and a second click or double-click opens. Clicking the button at the bottom right goes back.

### Creating a reservation

1. Pick a room (any room can be picked; availability is decided by dates, not by the room's status flag).

2. Enter the client name, number of participants, start and end as `DD-MM-YYYY hh:mm`, for example `15-04-2026 09:00`.

3. The application checks, in this order: capacity, date format, end strictly after start, no overlap with another in-progress booking for that room.

4. A confirmation card shows HT, VAT (18%) and TTC. On confirmation the booking is appended to `data/reservations.json` and the data is reloaded from disk.

Any validation failure returns to the menu; the wizard has to be restarted.

## Data formats

**`data/salles.json`**

```
{
  "nom": "Salle Pythagore",
  "capacite": 150,
  "tarif_horaire": 132.5,
  "equipements": "Climatisation, Systeme de visioconference, Ecran TV connecte",
  "statut": 0
}

```

`statut`: `0` = free, `1` = reserved. This flag is informational: it is not updated by bookings.

**`data/reservations.json`**

```
{
  "id_reservation": 1,
  "nom_client": "Malek Ben Youssef",
  "nom_salle_reservation": "Salle Tao",
  "date_debut": "01-01-2026 10:00:00",
  "date_fin": "01-01-2026 13:00:00",
  "nb_personnes": 13,
  "tarif": 161.25,
  "statut_reservation": 2
}

```

`statut_reservation`: `1` = in progress (`EN_COURS`), `2` = completed (`ACHEVEE`). Dates use `DD-MM-YYYY hh:mm:ss`. Rooms are linked to bookings **by name**.

**Invoice** (`factures/facture_<id>.txt`): invoice number `FAC-<year>-<id>`, client, room, equipment, participants, start, end, duration, hourly rate, then `Montant HT`, `TVA (18%)` and `TOTAL TTC`.

## How it works

### Overlap detection

A new booking (start `Dn`, end `Fn`) conflicts with an existing in-progress booking of the same room (start `De`, end `Fe`) when

```
Dn < Fe  and  Fn > De

```

The comparisons are strict, so back-to-back bookings (one ends at 12:00, the next starts at 12:00) are allowed.

### Pricing and TVA

`tarif = hourly_rate x (end - start) in hours`. This HT price is stored in the booking. Invoices add 18% TVA: `TTC = HT x 1.18`.

### Revenue forecast (task 7)

For each room:

1. Convert every booking's start month to an index `year x 12 + month - 1` and build the room's **monthly revenue series**, with 0 for months without bookings. The month range is the same for all rooms (first to last month found in the data).

2. Fit a line `y = a*x + b` by ordinary least squares, where `x` is the month number:
   `a = sum((x - x_mean)(y - y_mean)) / sum((x - x_mean)^2)`, `b = y_mean - a * x_mean`.

3. Compute `R2 = 1 - SS_res / SS_tot`, clamped to \[0, 1\], as a reliability indicator.

4. The forecast for a target month is `a*x + b`, never below 0.

A model needs at least two distinct months of history. The screen shows the monthly trend (up, down, flat), the R2 bar, the forecast and the equation per room, and the total forecast.

### Architecture

The codebase is split into three distinct modules:

* **`src/main.c`** has zero `ncurses` dependencies—it loads the rooms and bookings arrays at startup, hands them to `ui_lancer()`, and frees them on exit.

* **`src/ui.c`** (exposed through `include/ui.h`) encapsulates all `ncurses` initialization, themes, reusable widgets, the main dashboard, and the 8 interactive screens.

* **`src/utils.c`** (exposed through `include/utils.h`) contains all business logic, validation, pricing, invoice generation, statistics, linear regression, and JSON file access.

Arrays of rooms and bookings are loaded once by `main()` and passed to `ui_lancer()`; after a new booking is saved, `ecran_creer_reservation` reloads the bookings array from disk via pointer.

```mermaid
flowchart TD
  MAIN(["main() [src/main.c]<br/>load data & cleanup"])
  UI(["ui_lancer() [src/ui.c]<br/>ncurses dashboard + menu"])

  subgraph BROWSE["1 - Browse"]
    S1["ecran_salles"]
    S2["ecran_reservations"]
  end

  subgraph BOOK["2 - Book a room"]
    S3["ecran_creer_reservation"]
    PICK["choisir_salle_interactif"]
    VC["verifier_capacite"]
    VR["verifier_chevauchement_reservations"]
    VD["verifier_chevauchement_dates"]
    CT["calculer_tarif"]
    CRE["creer_reservation"]
    S3 --> PICK
    S3 --> VC
    S3 --> VR --> VD
    S3 --> CT
    S3 --> CRE
  end

  subgraph INV["3 - Invoices"]
    S4["ecran_facture"]
    GF["generer_facture"]
    PREV["afficher_apercu_facture"]
    S4 --> GF --> PREV
  end

  subgraph STATS["4 - Statistics"]
    S5["ecran_ca_salles"] --> CA["calculer_ca_salle"]
    S6["ecran_reservations_mois"] --> CM["compter_reservations_par_mois"]
    S7["ecran_salles_populaires"] --> SP["calculer_salles_populaires"]
  end

  subgraph FC["5 - Forecast"]
    S8["ecran_prevision_ca"] --> ER["entrainer_regression_salle"] --> PR["predire_ca_salle"]
  end

  subgraph HELP["Shared helpers [src/utils.c]"]
    RD["read_data"]
    PD["parse_date"]
    CD["comparer_dates"]
    TS["date_vers_timestamp"]
  end

  subgraph FILES["Files"]
    SJ[("salles.json")]
    RJ[("reservations.json")]
    FT[/"factures/*.txt"/]
  end

  MAIN --> UI
  MAIN -. "startup: charger_salles / charger_reservations" .-> RD
  UI --> S1 & S2 & S3 & S4 & S5 & S6 & S7 & S8
  S2 --> GF
  CRE -. "after save: reload" .-> RD
  CT --> TS
  GF --> TS
  VD --> CD
  S3 --> PD
  RD --> SJ
  RD --> RJ
  CRE ==> RJ
  GF ==> FT

```

## Known limitations

* **Single user, single process.** There is no file locking. Each save rewrites the whole `reservations.json` and is not atomic; an interruption during a save can corrupt the file. Keep a backup.

* **Date validation is minimal.** The day of the month is not checked against the month (`31-02` is accepted), and bookings in the past are allowed. Times must be typed with two-digit fields (`09:00`, not `9:00`).

* **VAT rate is hard-coded** at 18% in several places. Older sample invoices in `factures/` show 19%.

* **Revenue statistics include in-progress bookings**, and months are assigned by the booking's start date.

* **Forecast caveat:** the most recent month may contain only in-progress bookings but is treated as a complete month, which can bias the trend.

* **Accents:** column alignment and search are byte-based, so accented room names can be misaligned and search is not accent-insensitive.

* **Room `statut`** in `salles.json` is static data, not derived from bookings.

* The 10 rooms with no bookings forecast 0.

## Authors and licence

|   Ahmed Farouk Aouini ~ Fedi Hammami  |
|   https://www.linkedin.com/in/ahmed-farouk-aouini/ |    https://www.linkedin.com/in/fedi-hammami-13469b402/ |

See `LICENSE`.
