"""Verify the Mechanics native API and adapter signatures without Playtime."""
from pathlib import Path
import re
from pex_reader import parse

def declarations(path):
    table={}
    for raw in path.read_text(encoding='utf-8-sig').splitlines():
        line=raw.partition(';')[0].strip().lower()
        if not line.endswith(' native'):continue
        m=re.fullmatch(r'(?:(\w+)\s+)?function\s+(\w+)\((.*)\)\s+global\s+native',line)
        assert m,raw
        result,name,args=m.groups()
        assert name not in table
        params=[]
        for param in filter(str.strip,args.split(',')):
            decl,_,default=param.partition('=')
            typ,label=decl.split()
            params.append((label,typ,default.strip()))
        table[name]=(result or 'none',params)
    return table

def verify():
    m=Path(__file__).resolve().parents[1]
    expected=declarations(m/'Source/Release/BSSNative.api')
    assert expected and expected==declarations(m/'Source/Scripts/BSSNative.psc')
    signatures={}
    parse(m/'out/mod/Scripts/BSSNative.pex',signatures=signatures)
    emitted={k[1:]:(r,p) for k,(r,flags,p) in signatures.items() if flags==3}
    assert all(flags in (0,3) for _,flags,_ in signatures.values())
    assert set(emitted)==set(expected),set(emitted)^set(expected)
    cpp=(m/'native/PapyrusAPI.cpp').read_text()
    assert re.search(r'#define BIND\(fn\)\s+vm->RegisterFunction\(#fn, "BSSNative", fn\)',cpp)
    binds=re.findall(r'^\s*BIND\((\w+)\);',cpp,re.M)
    assert len(binds)==len(expected) and {x.lower() for x in binds}==set(expected)
    source=cpp+'\n'+(m/'native/Settings.cpp').read_text()
    types={'RE::Actor*':'actor','RE::TESForm*':'form','RE::FormID':'int','std::vector<int>':'int[]','void':'none'}
    def kind(t):
        t=t.strip().replace(' ','')
        return types.get(t,t.lower())
    for label in binds:
        name=label.lower()
        result,params=expected[name]
        assert emitted[name]==(result,[(x,y) for x,y,_ in params]),(name,emitted[name],expected[name])
        match=re.search(r'^([\w:]+[ *]+)'+label+r'\(Tag \*([^)]*)\)\s*\{',source,re.M)
        assert match,label
        native=[kind(re.sub(r'\w+$','',x.strip())) for x in match[2].split(',')[1:]]
        assert (kind(match[1]),native)==(result,[y for _,y,_ in params]),(label,native,match.groups(),params)
    print('PASS Mechanics public declarations, signatures, actual bindings and PEX:',len(expected))
    adapter={}
    parse(m/'out/mod/Scripts/BSSDeviceLibrary.pex',signatures=adapter)
    assert adapter[':partneridleseconds']==('float',0,[('token','int'),('who','actor'),('request','int'),('free','bool')])
    assert adapter[':wornlayerblocks']==('bool',3,[('who','actor'),('layer','keyword'),('opening','keyword')])
    assert 'RegisterFunction("WornLayerBlocks", "BSSDeviceLibrary", WornLayerBlocks, false)' in cpp
    assert ':partneridledue' in adapter and ':equipmentapi' in adapter
    cached=cpp.split('if (k == "effective" || k == "limited")')[1].split('if (k == "flattouch"')[0]
    assert 'GetInventory' not in cached and 'refreshEquipmentStats' not in cached
    assert 'HasMagicEffectWithKeyword' in cached and 'equipmentLimited' in cached
    assert 'if (k == "pairapi") return 6;' in cpp and 'if (k == "blocked")' in cpp and 'if (k == "sources")' in cpp
    print('PASS adapter signatures and cached status keys')
    # Papyrus emits optional arguments in the caller. Check unchanged callers
    # too, including the controller's worn lock recheck.
    scripts=m/'out/mod/Scripts'
    pick={}
    parse(scripts/'BSSPickNative.pex',signatures=pick)
    for name,method,result,args in [('InventoryVisit','inventoryVisit','int',[('request','int')]),
                                    ('CloseInventory','closeInventory','none',[('id','int'),('visit','int')])]:
        assert pick[':'+name.lower()]==(result,3,args)
        assert f'RegisterFunction("{name}", "BSSPickNative", menu::{method})' in cpp
    queue=parse(scripts/'BSSWearablePick.pex')[0][':queueescape']
    calls=[args[1] for op,args in queue if op==25 and args[0]=='bsspicknative']
    assert calls.index('inventoryvisit') < calls.index('claimmenuaction') < calls.index('closeinventory')
    assert calls.count('closeinventory')==1
    print('PASS private wearable inventory bindings and compiled handoff')
    wearable={}
    parse(scripts/'BSSWearable.pex',signatures=wearable)
    for file in scripts.glob('BSS*.pex'):
        for code in parse(file)[0].values():
            for op,args in code:
                if op==25 and args[0]=='bsswearable':
                    method=':'+args[1]
                    assert method in wearable and len(args[3:])==len(wearable[method][2]),(file,method)
    print('PASS compiled BSSWearable calls')
    return expected

if __name__ == '__main__':
    verify()
