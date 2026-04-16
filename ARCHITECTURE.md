# 3D Cinema Hall - Spatial Architecture Diagram

## 1. WORLD COORDINATE SYSTEM & OVERALL LAYOUT

```
                                    NORTH (Z = 26)
                                          │
                    ┌─────────────────────┼─────────────────────┐
                    │                     │                     │
                    │                CORRIDOR                    │
                    │              (30 × 16 units)              │
                    │                     │                     │
        X = -44     │         TICKET COUNTER                    │     X = -14
        (WEST)      │        (Centre: -17, 20)                  │    (EAST)
                    │                     │                     │
        ┌───────────┼─────────────────────┼─────────────────────┼───────────┐
        │           │                     │                     │           │
        │   POPCORN │                     │    ╔════════════╗   │           │
        │   STALL   │                     │    ║  CINEMA   ║   │           │
        │           │                     │    ║   HALL    ║   │           │
        │ (30×30)   │                     │    ║  SEATING  ║   │           │
        │ Centre:   │                     │    ║   AREA    ║   │           │
        │ (-29,-5)  │                     │    ║(Right side)   │           │
        │           │                     │    ║Screen at  ║   │           │
        │ (LEFT)    │                     │    ║X ≈ 0     ║   │           │
        │           │                     │    ╚════════════╝   │           │
        └───────────┼─────────────────────┼─────────────────────┼───────────┘
                    │                     │                     │
                    │        Z = 10 (BOUNDARY SOUTH)            │
                    │                                            │
                    │      ┌──────────────────────┐             │
                    │      │  WASHROOM            │             │
                    │      │ (Behind/South of     │             │
                    │      │  Popcorn Stall)      │             │
                    │      │ Centre: (-29, -25)   │             │
                    │      │ (28×10×4 units)      │             │
                    │      │ (AT THE BACK)        │             │
                    │      │ Z ∈ [-30, -20]       │             │
                    │      └──────────────────────┘             │


CORRECT LAYOUT (Front to Back):

North (Entry):        ┌──────────────────┐
                      │ TICKET COUNTER   │
                      │ in Corridor      │
                      └──────────────────┘
                              ↓
Interior Space:       ┌──────────────────┐
                      │ POPCORN STALL    │ ← LEFT/WEST
                      │ (30 × 30)        │
                      │ +                │
                      │ CINEMA HALL      │ ← RIGHT/EAST
                      │ (seating area)   │
                      └──────────────────┘
                              ↓
South (Back):         ┌──────────────────┐
                      │   WASHROOM       │
                      │  (Behind Stall)  │
                      │ (28 × 10 × 4)    │
                      └──────────────────┘


DIMENSIONS SUMMARY:
    Corridor:        X ∈ [-44, -14]  (WIDTH = 30)  │  Z ∈ [10, 26]   (DEPTH = 16)  │  Height: 10
    Popcorn Stall:   X ∈ [-44, -29]  (WIDTH = 15)  │  Z ∈ [-20, 10]  (DEPTH = 30)  │  Height: 10 (LEFT side)
    Cinema Hall:     X ∈ [-29, -14]  (WIDTH = 15)  │  Z ∈ [-20, 5]   (DEPTH = 25)  │  Height: 10 (RIGHT side)
    Washroom:        X ∈ [-44, -14]  (WIDTH = 30)  │  Z ∈ [-30, -20] (DEPTH = 10)  │  Height: 0-4 (BEHIND)
```

---

## 2. CINEMA HALL - DETAILED ARCHITECTURE

```
┌──────────────────────────────────────────────────────────────────┐
│                        CINEMA HALL                               │
│        X ∈ [-29, -14]  │  Z ∈ [-20, 5]  │  Height: 10          │
│                   (RIGHT/EAST SIDE)                              │
└──────────────────────────────────────────────────────────────────┘

TOP-DOWN VIEW (Looking down from ceiling):

             POPCORN STALL (LEFT)    │    CINEMA HALL (RIGHT)
        X ∈ [-44, -29]               │    X ∈ [-29, -14]
                                     │
                  Z = 5 (FRONT)      │
                        │            │
         ┌──────────────┴──────────┐ │
         │    SCREEN (shared)      │ │ (16 × 9 units, centred on X ≈ 0)
         │  Visible from cinema    │ │ Positioned at front boundary
         │  (seating area right)   │ │
         └──────────────┬──────────┘ │
                        │            │
              ╔═════════╩════════════╗│
              ║  CINEMA SEATING      ║│
              ║     AREA             ║│
              ║ (Tiered rows,        ║│
              ║  cushioned seats)    ║│
              ║                      ║│
              ║   Rows spread        ║│
              ║   from Z = -2        ║│
              ║   to Z = -15         ║│
              ║                      ║│
              ║ Row width:           ║│
              ║ X ∈ [-29, -14]       ║│
              ║ (15 units, RIGHT)    ║│
              ║                      ║│
              ║ Typical row dist:    ║│
              ║   2-3 units apart    ║│
              ║ (≈ 10-12 rows)      ║│
              ║                      ║│
              ╚═════════╦════════════╝│
                        │            │
              Z = -20 (BACK BOUNDARY)│


SIDE VIEW (Looking from East, X = -14):

                    Y = 10 (CEILING)
                        ┌─────────────────────┐
                        │ Coffered ceiling    │
                        │ LED light array     │
                        │                     │
                Y = 5   │                     │ Screen height: 5-14
                        │                     │ (9 units tall)
                        │                     │ Aspect: 16:9
                        │                     │
          SEATING ROWS  │   ╔════════════╗    │
                        │   ║   SCREEN   ║    │
                Y = 3   │   ║   (glowing)║    │
                        │   ║            ║    │
          Row Level     │   ║ Backdrop:  ║    │
                        │   ║  Galaxy &  ║    │
                Y = 1   │   ║  Planets   ║    │
                        │   ║            ║    │
                Y = 0.5 │   ╚════════════╝    │
                        │   ╔════════════╗    │
          FLOOR         │   ║   Base     ║    │
                        │   ║ Plinth     ║    │
                Y = 0   └───╚════════════╝────┘


DETAILED SEATING ARRANGEMENT:

Row 1 (Back):     Z = -15   │ Standard cinema seats (3-4 per row in right zone)
Row 2:            Z = -13   │ Slightly elevated (+0.2 units)
Row 3:            Z = -11   │ Further elevated (+0.4 units)
⋮
Row N (Front):    Z = -2    │ Highest elevation (tiered effect)

Each Row Properties:
├─ Width: X ∈ [-29, -14] (15 units, RIGHT SIDE ONLY)
├─ Seat spacing: ~2.5 units horizontal
├─ Individual seat: 1.2 × 0.8 × 0.9 units (W × D × H)
├─ Cushion: Red/burgundy color
├─ Backrest: Padded, angled 15°
├─ Armrest: Gold/brass trim
```

---

## 3. TICKET COUNTER - DETAILED ARCHITECTURE

```
┌──────────────────────────────────────────────────────────────────┐
│                     TICKET COUNTER AREA                          │
│              Located in Corridor at (TC_X: -17, TC_Z: 20)       │
│                    Adjacent to cinema entrance                   │
└──────────────────────────────────────────────────────────────────┘

PLAN VIEW (Top-Down, Y = eye level):

                        Z = 22 (CORRIDOR FRONT)
                               │
        ┌────────────────────────┼────────────────────────┐
        │                        │                        │
        │                   ┌────┴────┐                   │
        │              SIGNAGE AREA   │                   │
        │         (Hanging displays)   │                   │
        │                        │                        │
        │  ┌──────────────────────┴──────────────────────┐ │
        │  │                                              │ │
        │  │    PENDANT LIGHTS                           │ │
        │  │    (Overhead illumination)                  │ │
        │  │                                              │ │
   (-22)    ├────────────────────────────────────────────┤    (-12)
        │  │                                              │ │
        │  │  ╔════════════════════════════════════════╗ │ │
        │  │  ║    COUNTER TOP (Service desk)        ║ │ │
        │  │  ║  ┌──────────────────────────────────┐║ │ │
        │  │  ║  │ Till Area  │ Register │ Screen  │║ │ │
        │  │  ║  └──────────────────────────────────┘║ │ │
        │  │  ║ Width: 8 units  │  Depth: 1.5 units ║ │ │
        │  │  ║ Height: 1.1 units (standing height) ║ │ │
        │  │  ╚════════════════════════════════════════╝ │ │
        │  │                                              │ │
        │  │  Glass Partition Screens (3 panes):         │ │
        │  │  ├─ Left pane:   1.5 × 2.2 units           │ │
        │  │  ├─ Centre pane: 2.0 × 2.2 units           │ │
        │  │  └─ Right pane:  1.5 × 2.2 units           │ │
        │  │     (Safety barriers + customer separation) │ │
        │  │                                              │ │
        │  │  Computer Terminals (Behind counter):       │ │
        │  │  ├─ 2 monitor stations                      │ │
        │  │  ├─ Each: 0.5 × 0.8 × 0.3 units            │ │
        │  │  ├─ Keyboard/mouse drawers                  │ │
        │  │  └─ Screen displays movie times + bookings  │ │
        │  │                                              │ │
        │  └──────────────────────────────────────────────┘ │
        │                                                     │
        │  Display Boards (3 hanging signs):                 │
        │  ├─ Board 1: Ticket prices                        │
        │  ├─ Board 2: Current movies                       │
        │  └─ Board 3: Showtimes                            │
        │     (Suspended on cables from ceiling)             │
        │                                                     │
        │  Queue Barrier System (Ropes):                    │
        │  ├─ Stanchion 1: Left of counter                 │
        │  ├─ Stanchion 2: Centre (optional middle post)   │
        │  ├─ Stanchion 3: Right side                      │
        │  └─ Velvet ropes connect between stanchions      │
        │     (Guides customer queue during busy times)     │
        │                                                     │
        └────────────────────────────────────────────────────┘
                               │
                        Z = 18 (CORRIDOR BACK)
```

---

## 4. POPCORN STALL - DETAILED ARCHITECTURE

```
┌──────────────────────────────────────────────────────────────────┐
│                      POPCORN STALL                               │
│    X ∈ [-44, -29]  │  Z ∈ [-20, 10]  │  Height: 10  (Full)     │
│           Centre: (-36.5, -5)         (LEFT/WEST SIDE)          │
└──────────────────────────────────────────────────────────────────┘

PLAN VIEW (Top-Down):

POPCORN (LEFT)              │    CINEMA HALL (RIGHT)
X ∈ [-44, -29]              │    X ∈ [-29, -14]
                            │
           Z = 10 (CORRIDOR OPENING / NORTH BOUNDARY)
                            │
   ┌───────────────────────┼───────────────────┐
   │                       │                   │
   │  ╔═══════════════════╗│                   │
   │  ║   FRONT ENTRY    ║│   Cinema seating  │
   │  ║  (Double-door)   ║│   begins visible  │
   │  ║  Width: 6 units  ║│   from here       │
   │  ╚═══════════════════╝│                   │
   │          ↓            │                   │
   │  ╔═══════════════════╗│                   │
   │  ║  SERVICE COUNTER ║│                   │
   │  ║ (Popcorn machine)║│                   │ Z = 5
   │  ║ Width: 6 units   ║│                   │
   │  ╚═══════════════════╝│                   │
   │          ↓            │                   │
   │  ╔═══════════════════╗│                   │
   │  ║ DISPLAY CASES    ║│                   │
   │  ║ (Cold + Candy)   ║│                   │ Z = 0 to -3
   │  ╚═══════════════════╝│                   │
   │          ↓            │                   │
   │  ┌───────────────────┤                   │
   │  │ SHELVING UNIT     │                   │ Z = -8
   │  │ (Left wall)       │                   │
   │  └───────────────────┤                   │
   │          ↓            │                   │
   │  ╔═══════════════════╗│                   │
   │  ║ SERVICE ZONE      ║│                   │
   │  ║ (Storage, prep)   ║│                   │ Z = -15 to -20
   │  ║ → WASHROOM ACCESS ║│                   │
   │  ║   (back door)     ║│                   │
   │  ╚═══════════════════╝│                   │
   │                       │                   │
   └───────────────────────┼───────────────────┘
                            │
              Z = -20 (SOUTH BOUNDARY)
                            │
              ┌─────────────┴─────────────┐
              │   WASHROOM (BEHIND)       │
              │ X ∈ [-44, -14]            │
              │ Z ∈ [-30, -20]            │
              │ (Accessible from stall)   │
              └───────────────────────────┘
```
```

---

## 5. WASHROOM - DETAILED ARCHITECTURE

```
┌──────────────────────────────────────────────────────────────────┐
│                      LUXURY WASHROOM                             │
│    X ∈ [-44, -14]  │  Z ∈ [-30, -20]  │  Height: 0-4 units    │
│           Centre: (-29, -25)             (BEHIND/SOUTH)          │
│          Accessible from Popcorn Stall service zone              │
└──────────────────────────────────────────────────────────────────┘

PLAN VIEW (Top-Down, Full Floor Level Y = 0):

             X = -44 (LEFT WALL)
                    │
         ┌──────────┴──────────┐
         │                     │
    ┌────┼────────────────────┼────┐
    │    │     WASHROOM       │    │
    │    │      ENTRY         │    │ Z = -20
    │    │   (From stall      │    │ (Front/Accessible from stall
    │    │    service area)   │    │  service zone, back door)
    │    └────┬────────────────┴────┘
    │         │
    │    ┌────┴────────────────┐
    │    │                     │
    │  ┌─┴─┐  ┌──────────────┐ │
    │  │   │  │              │ │
    │  │ T │  │  S  │ B      │ │ Z = -22 to -25
    │  │   │  │              │ │
    │  └─┬─┘  └──────────────┘ │
    │    │ ┌───────────────┐   │
    │    │ │               │   │
    │    │ │   SINK        │   │
    │    │ │ (Pedestal)    │   │
    │    │ └───────────────┘   │
    │    │                     │
    │    └─────────────────────┘
         │
         └─ Z = -30 (Back wall / SOUTH BOUNDARY)


COMPARTMENT LEGEND:
    T = Toilet (Western style)
    S = Shower stall (glass enclosure)
    B = Bathtub (luxurious, freestanding)


WASHROOM FIXTURES DETAIL:

Left Zone (Toilets):
├─ 2 Toilet units positioned front-left and front-right
├─ Porcelain white with modern design
├─ Soft-close seats, chrome fixtures
└─ Bezier surface smooth rendering

Centre Zone (Shower):
├─ Glass enclosure with frameless doors
├─ Marble-effect tile walls
├─ Overhead rainfall + handheld showerhead
├─ Thermostat valve, soap niche
└─ Waterproof recessed lighting

Right Zone (Bathtub):
├─ Freestanding oval soaking tub
├─ Porcelain white finish
├─ 8 × 4 units, 1.2 units deep
├─ Floor-mounted faucet with chrome trim
└─ Wall-mounted handrail (safety)

Back Zone (Sink):
├─ Pedestal-style wash basin
├─ Single-lever chrome faucet
├─ Wall-mounted mirror with LED backlighting
├─ Stainless steel soap dispenser
└─ Heated tile floor (luxury feature)

Animated Elements:
├─ Ceiling exhaust fan (rotating blades)
├─ Lighting toggle (on/off, dimmable)
└─ Luxury ambiance (spa-like environment)
```

---

## 6. INTER-SPACE CONNECTIONS & FLOW

```
CUSTOMER JOURNEY (Typical):

1. ENTRY (Corridor North)
   ├─ Arrive at cinema complex entrance
   └─ Position: Z = 26 (north boundary)

2. TICKET PURCHASE (Ticket Counter)
   ├─ Walk: Z = 26 → 20 (toward counter)
   ├─ Position: (-17, 20) counter desk
   ├─ Queue: Behind velvet rope barriers if busy
   └─ Action: Purchase ticket for movie

3. CONCESSIONS (Popcorn Stall - LEFT SIDE)
   ├─ Walk: Z = 20 → 8 (southward along corridor)
   ├─ Enter: Z = 10 stall entry doors (LEFT/WEST side)
   ├─ Position: (-36.5, 5) counter service (LEFT side)
   ├─ Queue: Behind display cases
   └─ Action: Order popcorn, drinks, candy

4. CINEMA HALL (RIGHT SIDE)
   ├─ Walk: Z = 5 → 0 (southward)
   ├─ Enter cinema area (RIGHT/EAST side, X ∈ [-29, -14])
   ├─ Orientation: Face toward Z = -20 (screen)
   ├─ Seating: Choose preferred row
   │  ├─ Back rows (Z = -15): Full view, upper angle
   │  ├─ Middle rows (Z = -8): Popular, immersive
   │  └─ Front rows (Z = -2): Close screen, tall angle
   ├─ Settle: Sit, enjoy film
   └─ Duration: Typical 90-180 minutes

5. FACILITIES (Optional - WASHROOM BEHIND)
   ├─ Walk: Z varies → Z = -20 (stall back area, EXIT cinema)
   ├─ Access: Through stall service area (LEFT side, X ≈ -44)
   ├─ Enter: Z = -20 → Z = -25 (washroom door)
   ├─ Position: (-29, -25) washroom interior (BEHIND/SOUTH)
   ├─ Use: Private facilities
   └─ Return: Z = -25 → Z = -20 (back to stall) → Cinema

6. EXIT (Return to Corridor)
   ├─ Walk: Z = 0 → Z = 10 (northward from hall)
   ├─ Exit: Z = 10 → Z = 26 (corridor to north)
   └─ Leave: Cinema complex exit


SPATIAL LAYOUT (Side-by-Side View):

┌────────────────────────────┬────────────────────────────┐
│   POPCORN STALL            │   CINEMA HALL              │
│   (LEFT/WEST)              │   (RIGHT/EAST)             │
│   X ∈ [-44, -29]           │   X ∈ [-29, -14]           │
│                            │                            │
│  Front Entry               │  Seating area              │
│  ↓                         │  (Full rows)               │
│  Service Counter           │  (Screen visible center)   │
│  ↓                         │                            │
│  Display Cases             │  Standard cinema           │
│  ↓                         │                            │
│  Storage/Shelving          │  Tiered rows               │
│  ↓                         │                            │
│  Service Zone              │  (seating area)            │
│  ↓                         │                            │
│  WASHROOM ACCESS           │                            │
│  (backdoor to south)       │                            │
│                            │                            │
└────────────────────────────┴────────────────────────────┘
         ↓ (Z = -20 boundary)
┌────────────────────────────────────────────────────────┐
│        WASHROOM (BEHIND/SOUTH)                         │
│        X ∈ [-44, -14]  Z ∈ [-30, -20]                │
│        Accessible from Popcorn Stall service zone      │
└────────────────────────────────────────────────────────┘


VERTICAL LAYERING (By X coordinate):

Left/West Zone (X = -44 to -29):
├─ Corridor: Standard lobby features
├─ Popcorn: Main serving area + counter + storage
├─ Washroom: Full access (entire width)
└─ No cinema seating in this zone

Right/East Zone (X = -29 to -14):
├─ Corridor: Standard lobby features
├─ Popcorn: None (no stall here)
├─ Cinema Hall: ALL seating rows positioned here
└─ Washroom: Accessible from left side via door
```
```

---

## 7. SPATIAL DIMENSIONS SUMMARY TABLE

| Area | Length (X) | Width (Z) | Height (Y) | Volume | Purpose |
|------|-----------|----------|-----------|--------|---------|
| **Corridor** | 30 | 16 | 10 | 4,800 | Entry, ticket counter, circulation |
| **Cinema Hall** | 30 | 25 | 10 | 7,500 | Movie screening, seating area |
| **Popcorn Stall** | 30 | 30 | 10 | 9,000 | Food & beverage service |
| **Washroom** | 28 | 10 | 4 | 1,120 | Sanitation facilities |
| **Ticket Counter** | 8 | 2.5 | 1.1 | ~22 | Point-of-sale service |
| **Popcorn Counter** | 6 | 1.2 | 1.0 | ~7 | Snack serving point |

---

## 8. MATERIAL & COLOR HARMONY

```
CINEMA AESTHETIC (Art Deco):

Primary Palette:
├─ Red (Cinema theme): #C1272D (walls, seats)
├─ Gold (Luxury accent): #D4AF37 (trim, fixtures)
├─ Cream (Elegance): #F5F5DC (ceiling, walls)
└─ Grey (Modern): #4A4A4A (floor, accents)

Secondary Palette (Warmth):
├─ Walnut (Wood): #654321 (furniture, frames)
├─ Burgundy (Deep red): #8B1538 (alternative seat)
├─ Steel (Chrome): #C0C0C0 (fixtures)
└─ Stone (Neutral): #D2B48C (tile, floor)

Washroom Palette (Luxury):
├─ White porcelain: #FFFFFF (fixtures)
├─ Chrome: #C0C0C0 (faucets, rails)
├─ Cream: #F5F5DC (walls, ceiling)
├─ Beige tile: #D2B48C (floor)
└─ Brass: #DAA520 (accents)
```

---

**Spatial Architecture Document**  
*Created: April 12, 2026*  
*Scope: Cinema Hall, Ticket Counter, Popcorn Stall, Luxury Washroom*  
*Coordinate System: World Space (X, Y, Z units)*
