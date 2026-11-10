# Function contracts from Safe proofs

**Status (2026-11-10):** a Safe CEGAR proof of a library under its most general client gives, per
procedure, a contract over the parameters and the memory they reach. On the toy library of
[Experiment 10](Experiment-10-Theta-Library-Mode-Agent), the contract of `Buf::get` contains the
class invariant that makes it safe: `len` is at most the allocated size of `data`. Theta's built-in
export (`--function-entry-invariants`) drops these conjuncts. They are recovered from the same proof
states by an offline projection (`mtu/verify/contract.py`, z3 quantifier elimination). No contract
exists for the Agent, which has no Safe proof.

## What a contract is here

For a procedure P, the contract is the set of states in which the proof reaches P's entry location,
over all call sites and all client behaviors:

1. **Collect.** The abstract states of the final ARG at P's entry location, after the arguments
   are bound. Each is a conjunction of predicates (PRED_CART) over every variable in scope: the
   client's locals, the allocation counter, the memory array and the ghost arrays.
2. **Project.** Existentially quantify every variable that is not a parameter of P. Memory reads
   are named by their path from a parameter (`this->data`, `this->len`, `size(this->data)`).
   Other reads are unconstrained. Quantifier elimination (z3 `qe2`) removes the rest.
3. **Join.** The disjunction of the projected states.

The proof is Safe, so every state in which a client calls P satisfies the join. This makes the
join a sound precondition for this client. It is not the weakest precondition of P: it describes
what the client does, not what P needs.

Theta's `--function-entry-invariants` (`FunctionEntryInvariants.kt`) performs steps 1 and 3. For
step 2, it keeps only the conjuncts whose variables are all parameters or C globals. A conjunct
such as `len <= a2 && a2 < extent(data)`, where `a2` is the client's local, is dropped instead of
being projected. Dropping a conjunct is sound, but it loses every fact that the client and memory
connect.

## Example: the toy library

### Library (`mtu/lib/toy/buf.c`, API spec `safe.yml`: constructor, `get`, destructor)

```c
struct Buf { unsigned char *data; unsigned long len; };
void Buf__Buf(struct Buf *this, unsigned char *src, unsigned long n) {
  this->data = malloc(n);
  if (!this->data) abort();
  memcpy(this->data, src, n);
  this->len = n;
}
void Buf___Buf(struct Buf *this) { free(this->data); }
unsigned char Buf__get(struct Buf *this, unsigned long i) { return i < this->len ? this->data[i] : 0; }
```

### Generated most general client (`--library`, excerpt of `buf.library.c`)

```c
struct Buf __theta_obj_Buf;  int __theta_live_Buf = 0;
while (1) {
  int __theta_action = __VERIFIER_nondet_int();
  if (__theta_action == 0 && !__theta_live_Buf) {          /* construct */
    unsigned long __theta_c0_a1_n = __VERIFIER_nondet_ulong();
    unsigned char* __theta_c0_a1 = malloc(__theta_c0_a1_n);  /* source buffer, any size */
    if (!__theta_c0_a1) abort();
    unsigned long __theta_c0_a2 = __VERIFIER_nondet_ulong();
    if (!(__theta_c0_a2 <= __theta_c0_a1_n)) abort();       /* client passes n <= its buffer */
    Buf__Buf(&__theta_obj_Buf, __theta_c0_a1, __theta_c0_a2); __theta_live_Buf = 1;
  } else if (__theta_action == 1 && __theta_live_Buf) {     /* get(any i) */
    Buf__get(&__theta_obj_Buf, __VERIFIER_nondet_ulong());
  } else if (__theta_action == 2 && __theta_live_Buf) {     /* destroy */
    Buf___Buf(&__theta_obj_Buf); __theta_live_Buf = 0;
  }
}
```

### Proof

```sh
cd mtu
J=$PWD/lib/jar/theta-9b2019.jar T=600 X=3g ARITH=integer bash verify/s.sh fc_toy_safe_arg lib/toy/buf.c \
  --library $PWD/lib/toy/safe.yml --backend CEGAR --domain PRED_CART --refinement BW_BIN_ITP \
  --predsplit ATOMS --memory-init UNCONSTRAINED --no-inlining --deref-to-array \
  --abstraction-solver JavaSMT:SMTINTERPOL --refinement-solver JavaSMT:SMTINTERPOL \
  --function-entry-invariants --enable-arg-generation
```

The result is **Safe** in 17 s: 34 iterations, a final ARG of 148 nodes, integer arithmetic and flat
memory. `--enable-arg-generation` writes `invariants.txt`, which lists the abstract states per
location (1.4 MB). The output is in `mtu/verify/out/fc_toy_safe_arg/`.

Ghost arrays in the flat model: `size(p)` (`__theta_ptr_size`) and `extent(p)`
(`__theta_obj_extent`) are the number of cells of the block at `p`, plus one. `malloc(n)` sets
both to `n + 1`. A `struct Buf` has two cells, so it has size 3. `heap(p)` (`__theta_obj_heap`) is
non-zero for heap blocks. The client's single `Buf` object is at address 4099.

### Theta's built-in output (`function-entry-invariants.yml`)

```yaml
- function: 'Buf__Buf'
  parameters: ['this', 'src', 'n']
  states: 2
  invariant: '(and (= (+ Buf__Buf::this -4099) 0) (not (<= Buf__Buf::this 4098)) (not (<= 0 (+ Buf__Buf::this -4100))))'
- function: 'Buf___Buf'
  parameters: ['this']
  states: 2
  invariant: '(= Buf___Buf::this 4099)'
- function: 'Buf__get'
  parameters: ['this', 'i']
  states: 2
  invariant: '(= Buf__get::this 4099)'
```

Each contract says only that `this` is the client's object.

### One proof state at the entry of `Buf__get` (8 of its 32 conjuncts)

```
(= Buf__get::this 4099)
(= 3 (read __theta_ptr_size 4099))
(not (<= (read __theta_obj_extent (read (read __arrays_Int_Int_Int 0) main::__theta_obj_Buf*))
         main::while3::if4::then5::__theta_c0_a2))                       ; a2 < extent(this->data)
(not (ite (<= (read __theta_obj_extent (read (read __arrays_Int_Int_Int 0) main::__theta_obj_Buf*)) 0) ...
          (or (<= __theta_c0_a2 (+ (read (read __arrays_Int_Int_Int 0) (+ main::__theta_obj_Buf* 1)) -2))
              ... (<= __theta_c0_a2 (+ (read (read __arrays_Int_Int_Int 0) (+ main::__theta_obj_Buf* 1)) -1)))))
                                                                         ; with extent > 0: this->len <= a2
(not (= (read __theta_obj_heap (read (read __arrays_Int_Int_Int 0) main::__theta_obj_Buf*)) 0))
(not (<= Buf__get::i (+ main::while3::if4::else10::if11::then12::__theta_c1_a1 -1)))
(not (= (read (read __arrays_Int_Int_Int 0) 4099) main::__theta_obj_Buf*))
(= (+ main::__theta_obj_Buf* -4099) 0)
```

The fact that matters relates the field `len` to the allocation of `data` through the client's
local `a2`, the `n` that the client passed to the constructor: `len <= a2 < extent(data)`. Every
conjunct that mentions `a2` or the memory array is dropped by the built-in export.

### Projected contracts

```sh
cd mtu/verify/out/fc_toy_safe_arg     # needs python3 with z3-solver (tested with 5.3.3)
python3 -I ../../contract.py invariants.txt Buf__get this,i qe2 > contract-Buf__get.txt
# optional 5th argument: a readable candidate; the script checks join => candidate and the converse
```

The join is z3's output after `qe2` and `ctx-solver-simplify`:

```
Buf__get:  And(size(this) == 3, Or(extent(this) == 3, size(this) == extent(this)),
               Not(0 >= extent(this->data)), Not(2^64 + 1 <= this->len + this->data),
               i >= -2, i >= 0, Not(this->len >= extent(this->data)), this->len <= 2^64 - 1,
               Not(-1 >= this->data), Not(this->data == 4099), Not(heap(this->data) == 0))
```

The joins of the constructor and destructor have two disjuncts each
(`contract-Buf__Buf.txt`, `contract-Buf___Buf.txt` in the same directory). Read as C, with `cells(p)` the size of the
block at `p` in cells:

| Procedure | Contract (implied by the projected join) |
|---|---|
| `Buf__Buf(this, src, n)` | `src != NULL && (n == 0 \|\| n <= cells(src))` |
| `Buf__get(this, i)` | `this` is a live 2-cell object, `this->data` is a heap block other than `this`, `this->len <= cells(this->data)`, `this->data + this->len` does not wrap |
| `Buf___Buf(this)` | same object invariant as `get` |

The script checks each readable form with z3: *join ⇒ readable* is valid for all three. The
converse does not hold, since the readable forms leave out redundant facts such as
`size(src) == extent(src)`. For instance, the first version of the constructor contract required
`n < size(src)` unconditionally. z3 refuted that with `n = 0, size(src) = 0`: for `n == 0` the
proof never reads `src`, so it never learns its size.

`this->len <= cells(this->data)` is the class invariant of `Buf`. With the bounds check
`i < this->len` in `get`, this invariant is what makes `this->data[i]` safe. The faulty variant
`head()` (`return this->data[0];`, spec `bad.yml`) reads with `len == 0` and is **Unsafe** (trace
length 30). It has no contract.

## Limits

- **The contract describes the client, not P.** It is implied by every reachable entry state.
  Facts such as `this == 4099` and `i >= 0` come from the generated client. A minimal
  precondition would need the weakest precondition of P's safety; see
  [contract-based future work](Future-Work-Contract-Based-Library-Verification).
- **The projection is outside Theta.** `FunctionEntryInvariants.kt` would need to name
  parameter-reachable memory reads, quantify the rest and call QE. That change is not done.
- **Concrete harnesses give point contracts.** The tinyxml2 harness proofs of
  [Experiment 9](Experiment-9-Theta-CEGAR-Explicit-No-Inlining) use explicit values with fixed
  inputs. There, the contracts are value assignments, for example `this == 0x1008 && str == 0x1002`.
- **No contract for the Agent.** Its proofs need the bytes memory model and bitvector
  interpolants, and no Safe proof of the Agent API exists
  ([Experiment 10](Experiment-10-Theta-Library-Mode-Agent)).
