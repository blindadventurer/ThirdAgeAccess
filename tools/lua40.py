r"""lua40.py: read a Lua 4.0 bytecode chunk (a level's 'LuaS' resource) and print it as rough pseudo-code.

  python -I tools\lua40.py LuaS_1.bin [--asm]
Header (this game: int 4, size_t 4, Instruction 4, SIZE_OP 6, SIZE_B 9, Number = 4-byte float). Function:
source, lineDefined, numparams, is_vararg (byte), maxstacksize, locals {name, startpc, endpc}, lineinfo, strings,
numbers, protos (recursive), code. Instructions (lopcodes.h 4.0): OP bits 0-5, B bits 6-14, A bits 15-31,
U bits 6-31, S = U - MAXARG_S.
The pseudo-code is a stack simulation per instruction: calls, global and table stores and jumps are printed with
the expressions that built their arguments, so SendMsg(self, 900, 0, 0, {...}) reads as such.
"""
import struct
import sys

OPS = ['END', 'RETURN', 'CALL', 'TAILCALL', 'PUSHNIL', 'POP', 'PUSHINT', 'PUSHSTRING', 'PUSHNUM', 'PUSHNEGNUM',
       'PUSHUPVALUE', 'GETLOCAL', 'GETGLOBAL', 'GETTABLE', 'GETDOTTED', 'GETINDEXED', 'PUSHSELF', 'CREATETABLE',
       'SETLOCAL', 'SETGLOBAL', 'SETTABLE', 'SETLIST', 'SETMAP', 'ADD', 'ADDI', 'SUB', 'MULT', 'DIV', 'POW', 'CONCAT',
       'MINUS', 'NOT', 'JMPNE', 'JMPEQ', 'JMPLT', 'JMPLE', 'JMPGT', 'JMPGE', 'JMPT', 'JMPF', 'JMPONT', 'JMPONF', 'JMP',
       'PUSHNILJMP', 'FORPREP', 'FORLOOP', 'LFORPREP', 'LFORLOOP', 'CLOSURE']
MAXARG_S = (1 << 25) - 1


class R:
    def __init__(self, b):
        self.b, self.o = b, 0

    def byte(self):
        self.o += 1
        return self.b[self.o - 1]

    def int(self):
        self.o += 4
        return struct.unpack_from('<i', self.b, self.o - 4)[0]

    def num(self):
        self.o += 4
        return struct.unpack_from('<f', self.b, self.o - 4)[0]

    def str(self):
        n = struct.unpack_from('<I', self.b, self.o)[0]
        self.o += 4
        s = self.b[self.o:self.o + n]
        self.o += n
        return s[:-1].decode('latin-1') if n else None


def load(r):
    f = {'source': r.str(), 'line': r.int(), 'nparams': r.int(), 'vararg': r.byte(), 'maxstack': r.int()}
    f['locals'] = [(r.str(), r.int(), r.int()) for _ in range(r.int())]
    f['lines'] = [r.int() for _ in range(r.int())]
    f['k'] = [r.str() for _ in range(r.int())]
    f['n'] = [r.num() for _ in range(r.int())]
    f['p'] = [load(r) for _ in range(r.int())]
    f['code'] = [struct.unpack_from('<I', r.b, r.o + 4 * i)[0] for i in range(r.int())]
    r.o += 4 * len(f['code'])
    return f


def fmtnum(v):
    return str(int(v)) if v == int(v) and abs(v) < 1e9 else repr(v)


def localname(f, i, pc):
    act = [n for (n, s, e) in f['locals'] if s <= pc < e]
    return act[i] if i < len(act) else 'L%d' % i


def decompile(f, name, depth, out, asm):
    pad = '  ' * depth
    params = ', '.join(localname(f, i, 0) for i in range(f['nparams']))
    out.append('%sfunction %s(%s)  -- line %d' % (pad, name, params, f['line']))
    st = [localname(f, i, 0) for i in range(f['nparams'])] + (['arg'] if f['vararg'] else [])
    for pc, ins in enumerate(f['code']):
        op = ins & 0x3f
        u = ins >> 6
        b = (ins >> 6) & 0x1ff
        a = ins >> 15
        s = u - MAXARG_S
        nm = OPS[op] if op < len(OPS) else 'OP%d' % op
        if asm:
            out.append('%s  ; %4d %-11s U=%d A=%d B=%d S=%d' % (pad, pc, nm, u, a, b, s))
        try:
            if nm == 'PUSHINT':
                st.append(str(s))
            elif nm == 'PUSHSTRING':
                st.append(repr(f['k'][u]))
            elif nm in ('PUSHNUM', 'PUSHNEGNUM'):
                st.append(('-' if nm == 'PUSHNEGNUM' else '') + fmtnum(f['n'][u]))
            elif nm == 'PUSHNIL':
                st.extend(['nil'] * u)
            elif nm == 'POP':
                del st[len(st) - u:]
            elif nm == 'GETLOCAL':
                st.append(localname(f, u, pc))
            elif nm == 'GETGLOBAL':
                st.append(f['k'][u])
            elif nm == 'PUSHUPVALUE':
                st.append('%%up%d' % u)
            elif nm == 'GETDOTTED':
                t = st.pop()
                st.append('%s.%s' % (t, f['k'][u]))
            elif nm == 'GETINDEXED':
                t = st.pop()
                st.append('%s[%s]' % (t, localname(f, u, pc)))
            elif nm == 'GETTABLE':
                k = st.pop()
                t = st.pop()
                st.append('%s[%s]' % (t, k))
            elif nm == 'PUSHSELF':
                t = st.pop()
                st.append('%s:%s' % (t, f['k'][u]))
                st.append('<self>')
            elif nm == 'CREATETABLE':
                st.append('{')
            elif nm in ('SETLIST', 'SETMAP'):
                n = b if nm == 'SETLIST' else u
                cnt = n if nm == 'SETLIST' else 2 * n
                items = st[len(st) - cnt:]
                del st[len(st) - cnt:]
                if nm == 'SETMAP':
                    items = ['%s=%s' % (items[i], items[i + 1]) for i in range(0, len(items), 2)]
                st[-1] = st[-1] + ', '.join(items) + '}'
            elif nm == 'SETLOCAL':
                out.append('%s  %s = %s' % (pad, localname(f, u, pc), st.pop()))
            elif nm == 'SETGLOBAL':
                out.append('%s  %s = %s' % (pad, f['k'][u], st.pop()))
            elif nm == 'SETTABLE':
                v = st[-1]
                t = st[len(st) - a] if a <= len(st) else '?'
                k = st[len(st) - a + 1] if a - 1 <= len(st) else '?'
                out.append('%s  %s[%s] = %s' % (pad, t, k, v))
                del st[len(st) - b:]
            elif nm in ('CALL', 'TAILCALL'):
                fn = st[a] if a < len(st) else '?'
                args = [x for x in st[a + 1:] if x != '<self>']
                expr = '%s(%s)' % (fn, ', '.join(args))
                del st[a:]
                if nm == 'CALL' and b != 0:
                    st.extend([expr] + ['%s#%d' % (expr, i) for i in range(1, b if b != 255 else 1)])
                else:
                    out.append('%s  %s' % (pad, expr))
            elif nm in ('ADD', 'SUB', 'MULT', 'DIV', 'POW'):
                y, x = st.pop(), st.pop()
                st.append('(%s %s %s)' % (x, {'ADD': '+', 'SUB': '-', 'MULT': '*', 'DIV': '/', 'POW': '^'}[nm], y))
            elif nm == 'ADDI':
                st.append('(%s + %d)' % (st.pop(), s))
            elif nm == 'CONCAT':
                items = st[len(st) - u:]
                del st[len(st) - u:]
                st.append(' .. '.join(items))
            elif nm == 'MINUS':
                st.append('-' + st.pop())
            elif nm == 'NOT':
                st.append('not ' + st.pop())
            elif nm in ('JMPNE', 'JMPEQ', 'JMPLT', 'JMPLE', 'JMPGT', 'JMPGE'):
                y, x = st.pop(), st.pop()
                rel = {'JMPNE': '~=', 'JMPEQ': '==', 'JMPLT': '<', 'JMPLE': '<=', 'JMPGT': '>', 'JMPGE': '>='}[nm]
                out.append('%s  if %s %s %s goto %d' % (pad, x, rel, y, pc + 1 + s))
            elif nm in ('JMPT', 'JMPF', 'JMPONT', 'JMPONF'):
                x = st.pop() if nm in ('JMPT', 'JMPF') else st[-1]
                out.append('%s  if %s%s goto %d' % (pad, '' if nm in ('JMPT', 'JMPONT') else 'not ', x, pc + 1 + s))
            elif nm == 'JMP':
                out.append('%s  goto %d' % (pad, pc + 1 + s))
            elif nm == 'RETURN':
                vals = st[u:]
                out.append('%s  return %s   -- @%d' % (pad, ', '.join(vals), pc))
                del st[u:]
            elif nm == 'CLOSURE':
                sub = f['p'][a]
                st.append('<closure %d>' % a)
                decompile(sub, '<closure %d of %s>' % (a, name), depth + 1, out, asm)
            elif nm == 'END':
                pass
            else:
                out.append('%s  -- %s U=%d A=%d B=%d' % (pad, nm, u, a, b))
            if asm is False and nm in ('JMP', 'JMPF', 'JMPT', 'JMPNE', 'JMPEQ'):
                pass
        except (IndexError, KeyError) as e:
            out.append('%s  -- pc %d %s: stack trouble (%s)' % (pad, pc, nm, e))
            st = [localname(f, i, 0) for i in range(f['nparams'])]
        out.append('%s  ::%d::' % (pad, pc + 1)) if asm else None
    out.append('%send' % pad)


def main():
    b = open(sys.argv[1], 'rb').read()
    assert b[:5] == b'\x1bLua\x40', b[:5]
    r = R(b)
    r.o = 13 + 4  # header + test number (float)
    f = load(r)
    out = []
    decompile(f, 'main', 0, out, '--asm' in sys.argv)
    sys.stdout.reconfigure(encoding='utf-8')
    print('\n'.join(out))


main()
