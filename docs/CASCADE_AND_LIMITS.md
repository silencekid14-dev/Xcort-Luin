# Temporal Cascades — fixes and hard limits (Luin v2.6)

## Fixes applied

### 1. Shared-reference isolation (Deep Nesting Share Risk)
- Default `cascade { }` is **safe isolation**:
  - Assignments of arrays / class instances / dicts are **deep-copied**, so `a = u` and `b = u` inside a cascade no longer share mutable identity under field writes.
  - First mutation of an instance snapshots the **entire field map** once; first mutation of an array snapshots the **entire element vector** once.
- `cascade unsafe { }` keeps shared references (fast path for games / hot loops).

### 2. Snapshot accumulation bound
- Snapshots are **per unique object**, not per mutation. A million writes to the same field still cost one snap.
- Hard cap: 100 000 distinct objects per cascade frame; excess throws and suggests `cascade unsafe` or more frequent `commit`.

## Three structural limits no language can fully erase

### 1. The I/O barrier (real-world side effects)
In-memory rollback cannot un-create files or undo network calls. `crt` / `del` / `get` inside a cascade still touch the OS. True transactional I/O needs an external transactional FS/DB that defers commits.

### 2. Multi-threaded visibility
Luin is a sequential tree-walk interpreter. Parallel threads would need isolation (MVCC/locks) or accept dirty reads. Cascades do not define cross-thread timelines.

### 3. Structural overhead
Isolation costs memory and CPU. High-throughput code may prefer `cascade unsafe` or no cascades. Safety and raw speed remain a deliberate trade-off.

## Syntax reminder
```luin
cascade { ... retro { ... } ... }     # safe (default)
cascade unsafe { ... }                # shared refs, minimal overhead
commit                                # accept mutations so far (innermost frame)
```
