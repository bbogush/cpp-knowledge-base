# SPSC Ring

## Description

An **SPSC (Single Producer, Single Consumer) Ring** is a bounded, lock-free FIFO queue for passing
values from one thread to another. The consumer receives all values, in the order they were pushed.

---

## Key Features

- **Wait-free**: `try_push` and `try_pop` finish in a bounded number of steps. Neither side ever
  waits for the other.
- **FIFO, no loss**: Every pushed value is popped exactly once, in push order.
- **Bounded**: The capacity is fixed at compile time. A push to a full ring fails instead of growing
  it.
- **Fixed memory**: The elements are stored inline, with no dynamic allocation after construction.
- **Few cache-line transfers**: Each side keeps a copy of the other side's index and reloads it only
  when the ring looks full or empty.

---

## How It Works

The ring holds an array of `capacity` slots and two counters:

| Counter | Written by | Meaning                         |
| ------- | ---------- | ------------------------------- |
| `tail`  | producer   | Number of values pushed so far. |
| `head`  | consumer   | Number of values popped so far. |

The counters only increase, so with 64 bits they never wrap in practice. The ring holds
`tail - head` values. A value's slot is its counter modulo the capacity. The capacity is a power of
two, so the modulo is a bit mask (`index & (capacity - 1)`).

**Push (producer)**

1. Load `tail` (relaxed). Only the producer writes it, so no ordering is needed.
2. If `tail - cached_head == capacity`, the ring looks full. Reload `head` with acquire into
   `cached_head`. If it is still full, fail.
3. Copy the value into slot `tail & mask`.
4. Store `tail + 1` with release, so the value is visible before its index.

**Pop (consumer)**

1. Load `head` (relaxed). Only the consumer writes it.
2. If `head == cached_tail`, the ring looks empty. Reload `tail` with acquire into `cached_tail`. If
   it is still empty, fail.
3. Copy the value out of slot `head & mask`.
4. Store `head + 1` with release, so the slot is read before the producer may reuse it.

**Memory ordering.** The release store of `tail` pairs with the consumer's acquire load of `tail`. A
consumer that sees the new `tail` also sees the whole value in the slot. In the same way, the
release store of `head` pairs with the producer's acquire load of `head`. A producer that sees the
new `head` knows the consumer has finished reading the slot.

**Cache lines.** `tail` shares a cache line with `cached_head`, and `head` shares one with
`cached_tail`. Each line is written by one thread only, so there is no false sharing. A thread
touches the other side's line only when its cached index says the ring is full or empty. When the
consumer lags behind, it pops a whole batch after one load of `tail`, and the producer pushes into a
line it already owns.

---

## Limitations

- **Exactly one producer and one consumer.** Two producers or two consumers corrupt the counters.
  Use one ring per producer-consumer pair, or an MPSC queue.
- **`T` must be trivially copyable.** Values are copied in and out of the slots. Types owning
  resources (`std::string`, `std::vector`, ...) are not allowed.
- **The capacity must be a power of two.** The slot index is computed with a mask.
- **No blocking.** A push to a full ring and a pop from an empty ring fail immediately. Waiting is
  up to the caller, for example spinning, yielding, or waking the consumer through an event.
- **Not copyable or movable.** Both threads hold a reference to the ring. A copy made while they run
  would not be consistent.
- **Large rings belong on the heap.** The elements are stored inline, so a large ring can overflow
  the stack.
