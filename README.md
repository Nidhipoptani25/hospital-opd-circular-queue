# Hospital OPD Token Queue — Circular Queue

**Course:** 1BAI303 Data Structures and Applications · Capstone AAT · Odd Semester 2026–27
**Language:** C · **Data structure:** Circular queue (fixed-size array)

## 1. The problem

A hospital outpatient department (OPD) has a waiting room with a limited number of chairs. Patients register at the desk and get a token number. They are called strictly in the order they arrived (first come, first served). When someone is called, their chair is freed and a new patient can take it. If every chair is taken, new patients must wait outside.

The program is a menu-driven token desk that manages this waiting room.

## 2. Why a circular queue (and why not another structure)

| Alternative | Why it is a worse fit |
|---|---|
| Linear array queue | After a few calls the front moves right and the freed slots at the left are wasted, so the queue reports "full" while chairs are empty. |
| Linked-list queue | Works, but the waiting room has a fixed capacity, so dynamic allocation adds pointer overhead and no benefit. |
| Stack | Last in, first out. The newest patient would be called first, which is unfair. |
| Priority queue | Needed only if patients were ranked by severity. This desk is strictly first come, first served. |

A circular queue reuses freed slots by wrapping the `front` and `rear` indices with `% CAPACITY`. Memory is fixed (8 chairs), registration and calling are O(1), and the wrap-around is easy to see in the slot map.

## 3. Data structure

```
typedef struct { Patient data[CAPACITY]; int front, rear, count; } CircularQueue;
```

- `front` — slot of the patient to be called next
- `rear` — next free slot
- `count` — patients waiting (used to tell full from empty, so no slot is wasted)

```
   slot:    0       1       2      3      4      5      6      7
         [ T-009 ][  .   ][ T-003 ][ T-004 ][ T-005 ][ T-006 ][ T-007 ][ T-008 ]
                    ^rear    ^front
```

Here `rear` has wrapped around past slot 7 back to slot 1.

## 4. Operations and complexity

| Menu option | Queue operation | Time |
|---|---|---|
| Register patient | `cq_enqueue` | O(1) |
| Call next patient | `cq_dequeue` | O(1) |
| Who is next? | `cq_peek` | O(1) |
| Show queue / slot map | `cq_display` | O(capacity) |
| Cancel a token | `cq_removeToken` (rotate once, skip the target) | O(n) |
| Patient absent, send to back | `cq_skipFront` (dequeue then enqueue) | O(1) |
| Search a token | `cq_find` | O(n) |
| Duplicate check on registration | `cq_hasDuplicate` | O(n) |
| `cq_isEmpty`, `cq_isFull` | compare `count` | O(1) |

Space: O(CAPACITY), fixed.

## 5. Edge cases handled

- **Empty:** calling, peeking, cancelling or skipping on an empty queue gives a clear message.
- **Full:** registration is refused and counted as "turned away".
- **Not found:** cancelling or searching for a missing token.
- **Duplicate:** the same name already waiting for the same department (case-insensitive).
- **Invalid input:** non-numeric or out-of-range age, token or menu choice; empty or non-letter names and departments.
- **Only one patient:** "send to back" has nobody to swap with and says so.

No STL or library containers are used. The queue and all its operations are written in `hospital_opd.c`.

## 6. Build and run

```
gcc -Wall -o hospital_opd hospital_opd.c
./hospital_opd
```

Use option 9 to load five demo patients.

## 7. Sample run

```
  [OK] 5 demo patients registered.
  [CALL] Token T-001  Asha Rao (age 34) -> General. Patients still waiting: 4
  [CALL] Token T-002  Ravi Kumar (age 61) -> Cardiology. Patients still waiting: 3
  [OK] Token T-009 issued to Wrap Around. Position in queue: 7

  Slot map  (front=2, rear=1, waiting=7/8)
  | 0    | Wrap Around          | 33  | General      | T-009   |
  | 1 R  | (empty)              | -   | -            | -       |
  | 2 F  | Meena Iyer           | 8   | Paediatrics  | T-003   |
  ...
  [FULL] Waiting room is full (8/8). Ask the patient to wait outside.
  [DUPLICATE] Sita Devi is already waiting for ENT.
  [NOT FOUND] Token T-099 is not in the queue.
```

(Add your own screenshots in a `screenshots/` folder.)

## 8. Team

| Name | USN | Role |
|---|---|---|
| Nidhi Poptani | 1DS25AI064 | Developer: queue implementation, menu, testing, README, PPT, dashboard |

See `AI_LOG.md` for how AI was used.