# Project Theta ARG entry states of one procedure onto the procedure's parameters (z3 QE).
import sys, re
from z3 import *
src, proc, params = sys.argv[1], sys.argv[2], sys.argv[3].split(',')
PTR = {'__theta_ptr_size':'size', '__theta_obj_extent':'extent', '__theta_obj_heap':'heap'}
MEM = '__arrays_Int_Int_Int'

def sexprs(s):
    toks = re.findall(r'\(|\)|[^\s()]+', s); pos = 0
    def p():
        nonlocal pos
        t = toks[pos]; pos += 1
        if t == '(':
            l = []
            while toks[pos] != ')': l.append(p())
            pos += 1; return l
        return t
    out = []
    while pos < len(toks): out.append(p())
    return out

def states():
    on = False; res = []
    for l in open(src):
        if re.match(r'^\S.*:\s*$', l): on = l.startswith(proc + '_init')
        elif on and l.strip().startswith('(PredState'):
            res.append(sexprs(l.strip())[0][1:])
    return res

V = {}
def var(n):
    if n not in V:
        if n in PTR: V[n] = Array(n, IntSort(), IntSort())
        elif n == MEM: V[n] = Array(n, IntSort(), ArraySort(IntSort(), IntSort()))
        else: V[n] = Int(n)
    return V[n]

def tr(e):
    if isinstance(e, str):
        return IntVal(int(e)) if re.fullmatch(r'-?\d+', e) else (BoolVal(e == 'true') if e in ('true','false') else var(e))
    h, a = e[0], e[1:]
    if h == 'array': return K(IntSort(), IntVal(int(a[0][1])))
    A = [tr(x) for x in a]
    ops = {'and': lambda: And(*A), 'or': lambda: Or(*A), 'not': lambda: Not(A[0]), '=': lambda: A[0] == A[1],
           '<=': lambda: A[0] <= A[1], '<': lambda: A[0] < A[1], '>=': lambda: A[0] >= A[1], '>': lambda: A[0] > A[1],
           '+': lambda: Sum(*A), '*': lambda: Product(*A), '-': lambda: A[0] - A[1] if len(A) > 1 else -A[0],
           'div': lambda: A[0] / A[1], 'mod': lambda: A[0] % A[1], 'ite': lambda: If(*A),
           'read': lambda: Select(*A), 'write': lambda: Store(*A)}
    return ops[h]()

this = proc + '::this'
def path(t, base):
    if is_const(t) and str(t).startswith(proc + '::'): return str(t).split('::')[-1]
    # name a select term relative to the parameters: this->data, this->len, size(this->data), ...
    if is_select(t):
        arr, idx = t.arg(0), t.arg(1)
        if is_select(arr) and str(arr.arg(0)) == MEM:  # memory read (read (read mem 0) addr)
            ix = simplify(idx - base)
            if is_int_value(ix): return {0: 'this->data', 1: 'this->len'}.get(ix.as_long(), 'mem[this+%s]' % ix)
            inner = path(idx, base)
            return '*(%s)' % inner if inner else None
        if str(arr) in PTR:
            inner = path(idx, base) if not (is_int_value(simplify(idx - base)) and simplify(idx - base).as_long() == 0) else 'this'
            return '%s(%s)' % (PTR[str(arr)], inner) if inner else None
    return None

def purify(f, base, pv):
    def go(t):
        if is_select(t) and t.sort() == IntSort():
            p = path(t, base)
            if p:
                pv.setdefault(p, Int(p)); return pv[p]
            return Int('elim!%d' % t.get_id())  # unknown read: unconstrained
        if is_app(t) and t.num_args() > 0:
            return t.decl()(*[go(c) for c in t.children()]) if not is_select(t) else t
        return t
    return go(f)

MODE = sys.argv[4] if len(sys.argv) > 4 else 'qe'
disj = []
for st in states():
    f = simplify(And(*[tr(c) for c in st]))
    base = None; subs = []
    for c in st:  # constant facts v == N (this, the client's object pointer)
        if c[0] == '=' and len(c) == 3 and isinstance(c[1], str) and isinstance(c[2], str):
            n, v = (c[1], c[2]) if re.fullmatch(r'-?\d+', c[1]) else (c[2], c[1])
            if re.fullmatch(r'-?\d+', n) and not re.fullmatch(r'-?\d+', v):
                subs.append((var(v), IntVal(int(n))))
                if v == this: base = IntVal(int(n))
    f = simplify(substitute(f, *subs)) if subs else f
    pv = {}
    g = purify(f, base if base is not None else var(this), pv)
    keep = set(pv.values()) | {var(proc + '::' + p) for p in params if p != 'this'}
    elim = []
    for v in z3util.get_vars(g):
        if all(not v.eq(k) for k in keep) and all(not v.eq(e) for e in elim): elim.append(v)
    q = Exists(elim, g) if elim else g
    r = Then(MODE, 'ctx-solver-simplify')(q).as_expr()
    disj.append(r)
print('states:', len(disj))

for d in disj: print(' ', d)
print('join:', Tactic('ctx-solver-simplify')(Or(*disj)).as_expr())
if len(sys.argv) > 5:  # compare the join with a readable candidate: report equivalence or implication
    J = Or(*disj); env = {}
    for d in disj:
        for v in z3util.get_vars(d): env[str(v).split('::')[-1].replace('->', '_').replace('(', '_').replace(')', '')] = v
    C = eval(sys.argv[5], {**env, 'And': And, 'Or': Or, 'Not': Not, 'M': 2**64})
    def valid(f): s = Solver(); s.add(Not(f)); return s.check() == unsat
    print('candidate:', C); print('join => candidate:', valid(Implies(J, C)), ' candidate => join:', valid(Implies(C, J)))
    s = Solver(); s.add(J, Not(C))
    if s.check() == sat:
        m = s.model(); print('join, not candidate:', [(c, m.eval(c)) for c in C.children() if is_false(m.eval(c))], m)
