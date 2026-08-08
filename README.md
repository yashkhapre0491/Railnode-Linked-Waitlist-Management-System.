# RailNode - Tatkal Sync Reservation System

A C-based railway ticket booking system that manages seat allocations,
priority waitlists, instant PNR lookups, and cancellation logs using
custom data structures.

---

## Data Structures Used

* **Hash Table (Separate Chaining):** Enables direct lookup for PNR
status (`Confirmed`, `Waitlisted`, `Cancelled`).
* **Priority Queue (Sorted Linked List):** Handles priority waitlists
for special quotas (Defence and Senior Citizens).
* **FIFO Queue (Linked List):** Manages the standard General Tatkal
waitlist on a first-come, first-served basis.
* **Circular Queue:** Maintains a fixed-size log of the last 5 cancelled PNRs.
* **Fixed Array:** Tracks real-time physical seat availability and allocations.

---

## Quota & Priority Hierarchy

| Quota | Priority Level | Queue Type |
| :--- | :--- | :--- |
| **Defence (Quota 1)** | 1 (Highest) | Priority Queue |
| **Senior Citizen (Quota 2)** | 2 (Medium) | Priority Queue |
| **General Tatkal (Quota 3)** | 3 (Standard) | Standard FIFO Queue |

---

## Key Features

1. **Book Ticket:** Allocates free seats automatically. If full, adds
the passenger to the appropriate waitlist based on quota priority.
2. **Cancel Ticket:** Cancels a ticket, logs the transaction, and
automatically promotes the highest-priority waitlisted passenger to a
confirmed seat.
3. **PNR Status Search:** Performs fast PNR status lookups using hash
table indexing.
4. **Cancellation Logs:** Displays the last 5 cancelled PNRs using a
circular queue buffer.
5. **Seat & Waitlist Viewer:** Displays live seat assignments and the
current waitlist ordering.

---

## How to Run

### Prerequisites
* A C compiler (e.g., `gcc` or `clang`).

### Steps
1. Clone the repository or download `main.c`.
2. Open a terminal and run:

```bash
gcc main.c -o railnode
./railnode
