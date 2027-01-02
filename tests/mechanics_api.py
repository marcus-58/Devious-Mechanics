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

def escape_codes(root,scripts):
    # Check the compiled constant getters, including the MCM, against the
    # contract exercised independently in escape.cpp. No runtime catalogue.
    actions={'struggle':1,'cut':2,'pick':3,'repair':4,'key':5}
    def codes(unit,prefix,expected):
        code=parse(scripts/(unit+'.pex'))[0]
        for name,value in expected.items():
            getter='read_'+prefix+'_'+name
            assert code.get(getter)==[(26,[value])],(unit,getter)
    codes('BSSWearablePick','action',actions)
    codes('BSSMCM','action',actions)
    codes('BSSCoreController','action',{k:actions[k] for k in ('struggle','cut','pick')})
    codes('BSSWearablePick','menu',dict(pick=1,struggle=2,cut=3,repair=4,unlock=5,plug_key=6,untie=9))
    codes('BSSWearablePick','service',dict(escape=0,key=1,repair=2,untie=3))
    codes('BSSCoreController','effort',dict(running=-2,interrupted=-1,unsuccessful=0,succeeded=1))
    codes('BSSPickReference','effort',dict(running=-2))
    codes('BSSWearablePick','effort',dict(running=-2,unsuccessful=0,succeeded=1))
    codes('BSSDeviceLibrary','player_pulse',dict(interrupted=-1,refused=0,completed=1))
    codes('BSSDeviceLibrary','paired_pulse',dict(playing=1))
    codes('BSSCoreController','effort',dict(probability=1,key=2,search=3))
    codes('BSSDeviceLibrary','method',dict(none=0,free_plug=1,probability=2,pick=3))
    codes('BSSDeviceLibrary','partner',dict(struggle=1,pick=2))
    hud=(root/'Source/Interface/EscapeHUD.as').read_text(encoding='utf-8')
    names=re.findall(r'this\.ACTION_([A-Z]+)\s*=\s*(\d+);',hud)
    assert {name.lower():int(value) for name,value in names}==actions and len(names)==len(actions)
    print('PASS DD menu, action, effort, paired routes and HUD codes')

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
    escape_codes(m,scripts)
    pick={}
    parse(scripts/'BSSPickNative.pex',signatures=pick)
    for name,method,result,args in [('InventoryVisit','inventoryVisit','int',[('request','int')]),
                                    ('CloseInventory','closeInventory','none',[('id','int'),('visit','int')])]:
        assert pick[':'+name.lower()]==(result,3,args)
        assert f'RegisterFunction("{name}", "BSSPickNative", menu::{method})' in cpp
    # A pending Active press has no native action yet. Check both rate selectors
    # and the emitted default argument in the unchanged furniture callers.
    assert pick[':budget']==('int',3,[('stamina','float'),('activepick','bool')])
    assert 'RegisterFunction("Budget", "BSSPickNative", PickBudget)' in cpp
    for unit,method,active in [('BSSWearablePick','tryescape',1),('BSSWearablePick','queueescape',0),
                               ('BSSFurniture','escapeattemptlockpick',0),('BSSFurniture','acceptfurnitureaction',0)]:
        code=parse(scripts/(unit+'.pex'))[0][':'+method]
        checks=[(i,args[-1]) for i,(op,args) in enumerate(code)
                if op==25 and args[:2]==['bsspicknative','budget']]
        assert len(checks)==1 and checks[0][1]==active,(unit,method,checks)
        if active:
            assert checks[0][0] < next(i for i,(op,args) in enumerate(code) if op==23 and args[0]=='begin')
    print('PASS Active preflight before reservation and Auto/furniture defaults')
    # Check the private bridge against its own PSC, never add it to the public API.
    bridge='\n'.join([cpp]+[(m/'native'/f).read_text() for f in ('EscapeMinigame.cpp','HudBridge.cpp','MenuPick.cpp')])
    private=declarations(m/'Source/Adapters/BSSPickNative.psc')
    types.update({'RE::TESObjectARMO*':'armor','Armor*':'armor','RE::TESObjectREFR*':'objectreference'})
    functions=re.findall(r'RegisterFunction\(\s*"(\w+)"\s*,\s*"BSSPickNative"\s*,\s*([\w:]+)\s*\)',bridge)
    names={name.lower() for name,_ in functions}
    assert len(functions)==len(names) and names==set(private),names^set(private)
    assert {key[1:] for key in pick if pick[key][1]==3}==names
    for name,qualified in functions:
        method=qualified.split('::')[-1]
        result,params=private[name.lower()]
        assert pick[':'+name.lower()]==(result,3,[(x,y) for x,y,_ in params])
        match=re.search(r'^([\w:]+[ *]+)'+method+r'\(Tag \*([^)]*)\)\s*\{',bridge,re.M)
        assert match,method
        native=[kind(re.sub(r'\w+$','',x.strip())) for x in match[2].split(',')[1:]]
        assert (kind(match[1]),native)==(result,[y for _,y,_ in params]),name
    print('PASS private escape bridge, signatures and PEX:',len(functions))
    queue=parse(scripts/'BSSWearablePick.pex')[0][':queueescape']
    calls=[args[1] for op,args in queue if op==25 and args[0]=='bsspicknative']
    assert calls.index('inventoryvisit') < calls.index('claimmenuaction') < calls.index('selectescape') < calls.index('closeinventory')
    print('PASS private wearable inventory bindings and compiled handoff')
    # Papyrus emits optional arguments in the caller. Check the whole local build.
    local={'bsspicknative':pick}
    for unit in ('BSSWearable','BSSCoreController','BSSWearablePick'):
        declared={}
        parse(scripts/(unit+'.pex'),signatures=declared)
        local[unit.lower()]=declared
    for file in scripts.glob('BSS*.pex'):
        for code in parse(file)[0].values():
            for op,args in code:
                if op==25 and args[0] in ('bsswearable','bsspicknative'):
                    target,method=args[:2]
                elif op==23 and args[0] in ('awaiteffort','runstruggle','runactiveescape','runlockpick','tryescape','startanimation'):
                    method=args[0]
                    target='bsswearablepick' if method=='tryescape' else 'bsscorecontroller'
                else:
                    continue
                signature=local[target].get(':'+method)
                assert signature and len(args[3:])==len(signature[2]),(file,target,method)
    print('PASS compiled wearable, effort and lock handoffs')
    return expected

if __name__ == '__main__':
    verify()
