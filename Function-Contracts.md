# Function contracts from Safe proofs

A Safe CEGAR proof of a library under its most general client gives, per procedure, a contract
over the parameters and the memory they reach. On a toy library with the shape of the
[Agent bug](Micro-XRCE-DDS-Agent#the-bug-inputmessageget_raw_header-cwe-125), the contract of
`Buf::get` contains the class invariant that makes it safe: `len` is at most the allocated size of
`data`.

Theta's `--function-entry-invariants` computes these contracts with Z3 quantifier elimination.
That version is in the Theta working tree, not yet in a pull request; the committed version keeps
only the conjuncts over parameters and globals (shown below as "before"). An offline projection of
the same proof states gives the same contracts. There is no contract for the Agent, which has no
Safe proof.

Files: [`artifacts/toy-library/`](Artifacts#toy-library).

## What a contract is here

For a procedure P, the contract is the set of states in which the proof reaches P's entry, over
all call sites and all client behaviors:

1. **Collect.** The abstract states of the final ARG at P's entry, after the arguments are bound.
   Each is a conjunction of predicates over every variable in scope: the client's locals, the
   allocation counter, the memory array and the ghost arrays.
2. **Project.** Existentially quantify every variable that is not a parameter of P. Memory reads
   are named by their path from a parameter (`this->data`, `this->len`, `size(this->data)`).
   Z3 `qe2` removes the rest.
3. **Join.** The disjunction of the projected states.

The proof is Safe, so every state in which the client calls P satisfies the join: a sound
precondition for this client. It is not the weakest precondition of P: it describes what the
client does, not what P needs.

In Theta (`FunctionEntryInvariants.kt`):
- Kept: the parameters, the C globals, and the memory and ghost arrays.
- A caller's variable that the state fixes to the same address as a parameter is replaced by the
  parameter, so `(read mem main::__theta_obj_Buf*)` becomes `(read mem this)`.
- Reads over kept terms become free names during elimination; reads through eliminated variables
  become fresh eliminated values. Then Z3 `qe2` and `ctx-solver-simplify` run, each limited to
  20 s. If Z3 fails or times out, the export falls back to the conjuncts over kept variables.

## The toy library

[`buf.c`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/toy-library/buf.c), API spec
[`safe.yml`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/toy-library/safe.yml)
(constructor, `get`, destructor):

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

The generated most general client
([`buf.library.c`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/toy-library/buf.library.c)),
excerpt:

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
theta-xcfa-cli --input-type C --input buf.c --library safe.yml \
  --property valid-memsafety.prp --architecture LP64 --memory-model flat --arithmetic integer \
  --backend CEGAR --domain PRED_CART --refinement BW_BIN_ITP --predsplit ATOMS \
  --memory-init UNCONSTRAINED --no-inlining --deref-to-array \
  --abstraction-solver JavaSMT:SMTINTERPOL --refinement-solver JavaSMT:SMTINTERPOL \
  --function-entry-invariants --enable-arg-generation
```

**Safe** in 17 s: 34 iterations, a final ARG of 148 nodes. `--enable-arg-generation` writes the
abstract states per location
([`invariants.txt.xz`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/toy-library/offline/invariants.txt.xz),
1.4 MB unpacked).

Ghost arrays in the flat model: `size(p)` (`__theta_ptr_size`) and `extent(p)`
(`__theta_obj_extent`) are the number of cells of the block at `p`, plus one; `malloc(n)` sets both
to `n + 1`. A `struct Buf` has two cells, so its size is 3. `heap(p)` (`__theta_obj_heap`) is
non-zero for heap blocks. The client's `Buf` object is at address 4099.

The faulty variant `head()` (`return this->data[0];`, spec
[`bad.yml`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/toy-library/bad.yml))
reads with `len == 0` and is **Unsafe** (trace length 30).

### Theta's export, before and after quantifier elimination

Before
([`before/function-entry-invariants.yml`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/toy-library/before/function-entry-invariants.yml)):
each contract says only that `this` is the client's object.

```yaml
- function: 'Buf__get'
  parameters: ['this', 'i']
  states: 2
  invariant: '(= Buf__get::this 4099)'
```

After
([`after/function-entry-invariants.yml`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/toy-library/after/function-entry-invariants.yml)),
the destructor's contract, 10 of its 12 conjuncts (`mem` is `__arrays_Int_Int_Int`):

```
(and (= 3 (read __theta_obj_extent 4099))  (= 3 (read __theta_ptr_size 4099))  (= Buf___Buf::this 4099)
     (>= (read (read mem 0) this) 0)                                  ; data >= 0
     (not (= (read (read mem 0) 4099) this))                          ; data != this
     (not (= (read __theta_obj_heap (read (read mem 0) this)) 0))     ; data is a heap block
     (not (<= (read __theta_obj_extent (read (read mem 0) this)) 0))
     (<= (read (read mem 0) (+ this 1)) 18446744073709551615)          ; len < 2^64
     (not (<= 18446744073709551617 (+ (read (read mem 0) (+ this 1)) (read (read mem 0) this))))
     (not (>= (read (read mem 0) (+ this 1))
              (read __theta_obj_extent (read (read mem 0) this)))))   ; len < extent(data)
```

`Buf__get` has two disjuncts, each with these conjuncts and `i >= 0`. `Buf__Buf` gives `src != 0`,
`n >= 0` and `n <= 0 || n <= size(src)`. The verdict and the run time are unchanged. On the
tinyxml2 proofs (explicit values, bitvectors) the output is the same as before, and the verdicts
stay Safe.

Why "before" loses the invariant: one proof state at the entry of `Buf__get` relates the field
`len` to the allocation of `data` through the client's local `a2`, the `n` it passed to the
constructor: `len <= a2 < extent(data)`. Every conjunct that mentions `a2` or the memory array
was dropped instead of projected.

### Offline projection

[`contract.py`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/toy-library/contract.py)
projects the ARG states with z3 (tested with z3-solver 5.3.3):

```sh
xz -d invariants.txt.xz
python3 -I contract.py invariants.txt Buf__get this,i qe2 > contract-Buf__get.txt
# optional 5th argument: a readable candidate; the script checks join => candidate and the converse
```

Its outputs:
[`contract-Buf__Buf.txt`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/toy-library/offline/contract-Buf__Buf.txt),
[`contract-Buf__get.txt`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/toy-library/offline/contract-Buf__get.txt),
[`contract-Buf___Buf.txt`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/toy-library/offline/contract-Buf___Buf.txt).

```
Buf__get:  And(size(this) == 3, Or(extent(this) == 3, size(this) == extent(this)),
               Not(0 >= extent(this->data)), Not(2^64 + 1 <= this->len + this->data),
               i >= -2, i >= 0, Not(this->len >= extent(this->data)), this->len <= 2^64 - 1,
               Not(-1 >= this->data), Not(this->data == 4099), Not(heap(this->data) == 0))
```

Read as C, with `cells(p)` the size of the block at `p` in cells:

| Procedure | Contract (implied by the projected join) |
|---|---|
| `Buf__Buf(this, src, n)` | `src != NULL && (n == 0 \|\| n <= cells(src))` |
| `Buf__get(this, i)` | `this` is a live 2-cell object, `this->data` is a heap block other than `this`, `this->len <= cells(this->data)`, `this->data + this->len` does not wrap |
| `Buf___Buf(this)` | the same object invariant as `get` |

z3 checks *join ⇒ readable* for all three. The converse does not hold, since the readable forms
leave out redundant facts such as `size(src) == extent(src)`. A first version of the constructor
contract required `n < size(src)` unconditionally; z3 refuted it with `n = 0, size(src) = 0`: for
`n == 0` the proof never reads `src`, so it never learns its size.

`this->len <= cells(this->data)` is the class invariant of `Buf`. With the check `i < this->len`
in `get`, it is what makes `this->data[i]` safe.

## Limits

- **The contract describes the client, not P.** Facts such as `this == 4099` and `i >= 0` come
  from the generated client. A minimal precondition needs the weakest precondition of P's safety;
  see [Contract-based library verification](Contract-Based-Library-Verification).
- **No C expression yet.** `c_expression` is printed only for invariants without memory reads.
- **Concrete harnesses give point contracts**, such as `this == 0x1008 && str == 0x1002` on
  [tinyxml2](tinyxml2#function-entry-invariants-of-the-safe-proof).
- **No contract for the Agent.** Its proofs need the bytes memory model and bitvector
  interpolants, and no Safe proof of the Agent API exists.
