"""Parse compiled Papyrus for ABI checks and the Playtime test runner."""
import struct

class Literal(str):
    """PEX value tag 2 is text, even if a field has the same spelling."""


class Instructions(list):
    """PEX body plus its real declared receiver. Preserve normal list semantics."""
    def __init__(self, owner, method, path):
        super().__init__()
        self.owner = owner
        self.method = method
        self.path = path

def parse(p, types=None, locals_by_method=None, declarations=None, signatures=None, details=None):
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
        if t==1:return name()
        if t==2:return Literal(name() if details is None else table[num()])
        if t==3:return int.from_bytes(read(4),'big',signed=True)
        if t==4:return struct.unpack('>f',read(4))[0]
        assert t==5,(t,i)
        return num(1)
    funcs={}
    def fn(key):
        result=name()
        read(6)  # docstring index, user flags
        flags=num(1)
        params=[]
        for section in range(2):
            if locals_by_method is None and (signatures is None or section):
                read(4*num())
            else:
                for _ in range(num()):
                    var,kind = name(),name()
                    if not section:
                        params.append((var,kind))
                    if locals_by_method is not None:
                        locals_by_method.setdefault(key,{})[var] = kind
        if signatures is not None:
            signatures[key]=(result,flags,params)
        ops=Instructions(obj,key,p)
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
            flags=num(4)
            initial=val()
            if details is not None:
                details["field",var]=(flags, type(initial).__name__,initial)
        for _ in range(num()):
            key=name();props.add(key)
            kind=name()
            read(2)
            user_flags=num(4)
            flags=num(1)
            if details is not None:
                details["prop",key]=(kind,user_flags,flags)
            if flags&4:
                backing=name()
                if details is not None: details["backing",key]=backing
            else:
                if flags&1:fn('read_'+key)
                if flags&2:fn('write_'+key)
        for _ in range(num()):
            state=name()
            for _ in range(num()):fn(state+':'+name())
        assert i==end,(i,end)
    assert i==len(data)
    return funcs,props
