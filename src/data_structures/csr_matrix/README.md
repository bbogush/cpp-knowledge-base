# CSR Matrix

## Description

A **CSR (Compressed Sparse Row) matrix** stores a sparse matrix by keeping only the cells that have
a value. All cells are in one array, sorted by row and then by column. A second array gives the
position where each row starts.

It suits data that is built rarely and read often by row. Examples are graph adjacency lists, sparse
linear algebra, and lookup tables from a key to a small set of entries, such as instruments to the
strategies that subscribe to them.

---

## Key Features

- **O(1) row access**: `row(i)` returns the values and columns of row `i` as two spans, with two
  adjacent reads and no allocation.
- **Contiguous rows**: A row's cells are next to each other in memory, and so are consecutive rows.
  Iterating over a row or over the whole matrix is cache friendly.
- **Small empty rows**: An empty row costs 4 bytes, the size of its start position.
- **Any input order**: `build()` sorts the entries by row and column.
- **Error codes, no exceptions**: `build()` returns a `std::error_code` and leaves the matrix
  unchanged on error.

---

## How It Works

For a matrix with `R` rows and `N` cells that have a value, the matrix keeps three arrays:

| Array        | Size    | Meaning                                                        |
| ------------ | ------- | -------------------------------------------------------------- |
| `row_starts` | `R + 1` | The cells of row `i` are `[row_starts[i], row_starts[i + 1])`. |
| `values`     | `N`     | The value of each cell, by row and then by column.             |
| `columns`    | `N`     | The column of each value.                                      |

For example, this 3 x 4 matrix:

```text
      0  1  2  3
  0 [ .  5  .  7 ]
  1 [ .  .  .  . ]
  2 [ 3  .  .  . ]
```

is stored as:

```text
row_starts = [0, 2, 2, 3]
values     = [5, 7, 3]
columns    = [1, 3, 0]
```

Row 1 starts and ends at 2, so it is empty.

**Build**

1. Check the sizes and that every entry is inside the matrix.
2. Sort the entries by row and then by column, with `std::ranges::sort`.
3. Reject two entries in the same cell. After sorting they are adjacent.
4. Count the cells of row `i` at `row_starts[i + 1]`, and move each value and column into place.
5. Take the running sum of `row_starts` with `std::partial_sum`. Each element then holds the start
   of its row.

Building takes O(N log N + R) time.

**Read**

`row(i)` reads `row_starts[i]` and `row_starts[i + 1]`, and returns spans over that range of
`values` and `columns`. It does not check `i`.

---

## Limitations

- **Built at once.** Adding or removing a cell means building the matrix again. Use a map of maps
  for data that changes often.
- **Row access only.** Reading a column means scanning every row. Store the transposed matrix, a CSC
  (Compressed Sparse Column) matrix, if columns are read often.
- **32-bit indices.** Columns and row starts are `uint32_t`, which halves their memory. The column
  count and the number of cells must fit in 32 bits, and the row count must be below that limit.
- **`Value` cannot be `bool`.** `std::vector<bool>` packs bits and cannot give a span of values.
- **Not synchronized.** Any number of threads may read the matrix while none builds it.
