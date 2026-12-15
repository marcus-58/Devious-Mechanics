"""Exercise the compiled search function, using only the local adapter PEX."""
from pathlib import Path
import math
import struct
import sys

def parse(p, types=None, locals_by_method=None, declarations=None):
    data=p.read_bytes()
    i=16
    def read(n):
        nonlocal i
        i+=n
        return data[i-n:i]
    def num(n=2):return int.from_bytes(read(n),'big')
    def string():return read(num()).decode('utf8','replace')
    assert data[:8]==bytes.fromhex('fa57c0de03020001')
    for _ in range(3): string()
    table=[string() for _ in range(num())]
    def name():return table[num()].lower()
    if num(1):
        read(8)
        for _ in range(num()):
            read(7);read(2*num())
    read(3*num())
    def val():
        t=num(1)
        if t==0:return None
        if t in (1,2):return name()
        if t==3:return int.from_bytes(read(4),'big',signed=True)
        if t==4:return struct.unpack('>f',read(4))[0]
        assert t==5,(t,i)
        return num(1)
    funcs={}
    def fn(key):
        read(9)
        for _ in range(2):
            if locals_by_method is None:
                read(4*num())
            else:
                for _ in range(num()):
                    var,kind = name(),name()
                    locals_by_method.setdefault(key,{})[var] = kind
        ops=[]
        for _ in range(num()):
            op=num(1)
            n=[0,3,3,3,3,3,3,3,3,3,2,2,2,2,2,3,3,3,3,3,1,2,2,3,2,3,1,3,3,3,2,2,3,3,4,4][op]
            args=[val() for _ in range(n)]
            if op in (23,24,25):args.extend(val() for _ in range(val()))
            ops.append((op,args))
        funcs[key]=ops
    props=set()
    for _ in range(num()):
        obj=name();size=num(4);end=i+size-4
        parent=name()
        if types is not None: types[obj]=parent
        read(8)
        for _ in range(num()):
            var,kind = name(),name()
            if declarations is not None: declarations[var] = kind
            read(4);val()
        for _ in range(num()):
            key=name();props.add(key);read(8);flags=num(1)
            if flags&4:read(2)
            else:
                if flags&1:fn('read_'+key)
                if flags&2:fn('write_'+key)
        for _ in range(num()):
            state=name()
            for _ in range(num()):fn(state+':'+name())
        assert i==end,(i,end)
    assert i==len(data)
    return funcs,props


def evaluate(code, base, access):
    values = {'baseseconds':base, 'access':access}
    binary = {19:lambda a,b:a>=b, 17:lambda a,b:a<=b, 16:lambda a,b:a<b,
              8:lambda a,b:a/b, 2:lambda a,b:a+b, 6:lambda a,b:a*b}
    def val(x):
        return values[x] if isinstance(x,str) else x
    pc=0
    for _ in range(64):
        op,args=code[pc]
        jump=1
        if op==26:
            return val(args[0])
        if op==20:
            jump=args[0]
        elif op in (21,22):
            if bool(val(args[0]))==(op==21):
                jump=args[1]
        elif op in (13,14):
            values[args[0]]=val(args[1])
        elif op in binary:
            values[args[0]]=binary[op](val(args[1]),val(args[2]))
        else:
            raise ValueError(op)
        pc+=jump
    raise ValueError("Unexpected loop")

if __name__=='__main__':
    code=parse(Path(sys.argv[1]))[0][':searchseconds']
    for access,ratio in [(-1,1),(0,1),(20,1.2),(50,1.5),(99.9,1.999),(100,None),(101,None)]:
        for base in (1,10,60):
            expected=base*ratio if ratio else -1
            assert math.isclose(evaluate(code,base,access),expected,rel_tol=1e-6)
    assert evaluate(code,0,0)==-1
    print('PASS 22 compiled search cases')
