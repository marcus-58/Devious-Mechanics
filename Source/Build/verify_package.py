"""Check an assembled MO2 folder, including VM bindings and plugin metadata."""
import configparser
import ctypes
import hashlib
import json
import math
import re
import struct
import sys
from pathlib import Path

repo = Path(__file__).resolve().parents[2]
if len(sys.argv) != 2:
    raise SystemExit("Usage: verify_package.py <candidate>")
mod = Path(sys.argv[1])
native = mod / 'SKSE/Plugins'
from script_policy import check_payload, PACKAGE
from build_plugin import check_release_records, rebind, TARGET, MASTERS, clean_pex
from test_search import parse
if mod.resolve() == repo:
    raise SystemExit("Verify an assembled package outside the development tree. Legacy overrides must never be shipped.")
if not __debug__:
    raise SystemExit("Verification requires Python assertions. Run without -O.")
check_payload(mod)
check_release_records(mod)
names = PACKAGE
sources = {p.stem:p.read_text(encoding='utf-8-sig') for p in (mod/'Source/Scripts').glob('*.psc')}
assert names == sources.keys() == {p.stem for p in (mod/'Scripts').glob('*.pex')}
for name in names:
    data=(mod/f'Scripts/{name}.pex').read_bytes()
    assert data == clean_pex(data, name), name
    original, = (repo/'Source').glob(f'*/{name}.psc')
    assert (mod/f'Source/Scripts/{name}.psc').read_bytes() == original.read_bytes(), name
    types = {}
    parse(mod/f'Scripts/{name}.pex', types)
    assert list(types) == [name.lower()], (name, types)
    if name == 'BSSDeviceLibrary':
        assert types[name.lower()] == 'zadlibs'
    assert b'bsspick_' not in data.lower(), name
controller = (mod/'Scripts/BSSCoreController.pex').read_bytes().lower()
assert b'oslaroused_modinterface' not in controller
assert b'oslaroused_modinterface' in (mod/'Scripts/BSSOSLBridge.pex').read_bytes().lower()
for symbol in (b'bssoslbridge', b'getfactionrank', b'getactorarousal', b'sendedgeevent', b'sexlaborgasmseparate'):
    assert symbol in controller, symbol
print(f'Papyrus: {len(names)} source/PEX pairs, arousal paths and DD/SLSO event bindings verified.')
pick = sources['BSSPickReference'].split('Bool Function OpenFor(', 1)[1].split('EndFunction', 1)[0]
ownership = ['GetParentCell()', 'Lock(True)', 'SetLockLevel(', 'GetActorOwner()', 'GetFactionOwner()', 'Activate(playerRef)']
positions = [pick.index(call) for call in ownership]
assert positions == sorted(positions)
compiled_pick = (mod/'Scripts/BSSPickReference.pex').read_bytes().lower()
for call in ownership:
    assert call.split('(')[0].lower().encode() in compiled_pick, call
for forbidden in ('SetActorOwner', 'SetFactionOwner', 'MoveTo'):
    assert forbidden not in pick and forbidden.lower().encode() not in compiled_pick
start = sources['BSSCoreController'].split('Function RunLockpick(',1)[1].split('EndFunction',1)[0]
assert 'anchor.PlaceAtMe(PracticeLock' in start and 'PlayerRef.PlaceAtMe' not in start
assert 'anchor.GetParentCell() != lockCell' in start and b'getparentcell' in controller
for local in ('0x00000807','0x00000808'):
    assert f'Game.GetFormFromFile({local}, "DeviousMechanics.esp")' in start
print('Pick lock: verified private marker placement and unowned reference checks.')
apis=set(re.findall(r'\bFunction\s+(\w+)\(',sources['BSSNative'],re.I))
bindings=(repo/'native/PapyrusAPI.cpp').read_text()
assert len(apis)==47
declarations = re.findall(r'(?im)^(?:\w+[ \t]+)?function[ \t]+\w+\([^\n]*',sources['BSSNative'])
assert sorted(' '.join(x.split()) for x in declarations) == sorted((repo/'Source/Build/native_api.txt').read_text().splitlines())
pex_api = parse(mod/'Scripts/BSSNative.pex')[0]
assert set(pex_api) == {':'+n.lower() for n in apis} | {':getstate', ':gotostate', ':onbeginstate', ':onendstate'}
assert all(not pex_api[':'+n.lower()] for n in apis)
sync = parse(mod/'Scripts/BSSCoreController.pex')[0][':sync']
assert [a[0] for op,a in sync if op==23].count('syncarousal')==1
assert not any(op==25 and a[1]=='getsetting' and 'orgasmenabled' in a for op,a in sync)
assert b'resumepick' not in controller
assert start.count('anchor.PlaceAtMe(')==1 and start.count('.OpenFor(')==1
assert pick.count('Activate(playerRef)')==1 and pick.count('BSSNative.SetPick(')==1
assert b'isourmenu' in controller and b'searchseconds' in controller
assert 'controller.EndPick(' not in sources['BSSPickReference']
assert apis==set(re.findall(r'BIND\((\w+)\);',bindings))
print(f'Papyrus API: all {len(apis)} native declarations registered.')
settings=json.loads((native/'DeviousMechanics.json').read_text())
defaults=json.loads((repo/'SKSE/Plugins/DeviousMechanics.json').read_text())
labels={f'$BSC_{k}' for k in defaults}
assert defaults['MeterDisplayMode']==2
assert len(defaults)==21 and defaults['IncreaseBaseSpeed']==0.8
assert len(settings)==21 and settings == defaults
for pattern in ['SKSE/Plugins/DeviousMechanics.ini', 'SKSE/Plugins/DeviousMechanics.json',
                'Interface/Translations/DeviousMechanics_english.txt','Interface/Translations/DeviousMechanics_chinesesimp.txt']:
    assert (repo/pattern).read_bytes() == (mod/pattern).read_bytes(), pattern
assert all(isinstance(settings[k], bool) for k in ('OrgasmEnabled', 'MeterVertical'))
assert all(math.isfinite(settings[k]) for k in settings)
assert all(label in sources['BSSMCM'] for label in labels)

expected=set(re.findall(r'"(\$BSS_\w+)"','\n'.join(sources.values())))|labels
expected.update(re.findall(r'"(\$BSS_Route\w+)"',(repo/'native/MenuPick.cpp').read_text()))
translation_keys=[]
for lang in ('english','chinesesimp'):
    raw=(mod/f'Interface/Translations/DeviousMechanics_{lang}.txt').read_bytes()
    assert raw.startswith(bytes.fromhex('fffe')), lang
    t=raw.decode('utf-16')
    if lang=='english':
        assert t.isascii()
    rows=[line.split('\t') for line in t.splitlines()]
    assert all(len(row)==2 and row[0].startswith('$') and row[1].strip() for row in rows), lang
    translations=dict(rows)
    assert len(translations)==len(rows), lang
    assert expected<=translations.keys(),expected-translations.keys()
    translation_keys.append(translations.keys())
assert translation_keys[0]==translation_keys[1]

mcm=sources['BSSMCM']
page=mcm.split('Event OnPageReset',1)[1].split('EndEvent',1)[0]
option_states=set(re.findall(r'(?:Add\w+OptionST|AddZoneRow)\("([\w]+)"',page))
help_states=set(re.findall(r'^State (\w+)\s*\n(?:(?!^EndState)[\s\S])*?Event OnHighlightST\(',mcm,re.M))
assert len(option_states)==38 and option_states==help_states, option_states^help_states
print('MCM: all 38 options have help, two translations cover all referenced keys, and all 21 JSON settings are present.')

ini=configparser.ConfigParser(interpolation=None)
ini.optionxform=str
with (native/'DeviousMechanics.ini').open(encoding='utf-8-sig') as stream:
    ini.read_file(stream)
assert set(ini.sections())=={'Vibrators','Sensitivity','Orgasm','Struggle','HUD'}
ini_keys={(section,key) for section in ini.sections() for key in ini[section]}
ini_source=(repo/'native/IniConfig.cpp').read_text(encoding='utf-8')
known_keys=set(re.findall(r'file\.(?:number|find)\("([^"]+)", "([^"]+)"',ini_source))
assert len(ini_keys)==45 and ini_keys==known_keys, ini_keys^known_keys
for section,key in ini_keys:
    value=ini[section][key]
    if key.startswith('f'):
        assert math.isfinite(float(value)), key
    elif key.startswith('i'):
        int(value)
    else:
        assert key=='sHiddenMenus' and all(menu.strip() for menu in value.split(','))
print('INI: all 45 balance keys and five sections verified.')

paths={}
def records(buf,path=()):
    i=0
    while i<len(buf):
        tag,n,flags,fid=struct.unpack_from('<4sIII',buf,i)
        if tag==b'GRUP':
            assert 24 <= n <= len(buf)-i
            yield from records(buf[i+24:i+n],path+((fid,flags),));i+=n
        else:
            paths[fid]=path
            yield tag,flags,fid,buf[i+24:i+24+n];i+=24+n
    assert i==len(buf)
def fields(data):
    i=0
    while i<len(data):
        tag,n=struct.unpack_from('<4sH',data,i);i+=6
        yield tag,data[i:i+n];i+=n
    assert i==len(data)
def vmad(data):
    pos=0
    def take(fmt):
        nonlocal pos
        result=struct.unpack_from(fmt,data,pos);pos+=struct.calcsize(fmt)
        return result
    def string():
        n,=take('<H'); return take(f'<{n}s')[0].decode()
    def script():
        name=string();flags,n=take('<BH');props={}
        for _ in range(n):
            key=string();kind,active=take('<BB');assert active==1
            props[key]=take('<HhI')[2] if kind==1 else string()
        return name,props
    ver,fmt,n=take('<HHH');assert (ver,fmt)==(5,2)
    attached=dict(script() for _ in range(n))
    alias=None
    if pos<len(data):
        assert take('<BBHHB')==(2,0,0,0x100,0)
        assert take('<HhI')==(0,0,0x08000800) and take('<HHH')==(5,2,1)
        alias=script()
    assert pos==len(data)
    return attached,alias

esp=(mod/'DeviousMechanics.esp').read_bytes()
entries=list(records(esp))
assert len(entries) == len({fid for _,_,fid,_ in entries}) == 9
assert all(tag not in (b'ARMO',b'ACTI',b'FURN') for tag,_,_,_ in entries)
r={fid:(tag,flags,dict(fields(data))) for tag,flags,fid,data in entries}
assert paths[TARGET] == ((0,int.from_bytes(b'QUST','little')),)
assert [fid for tag,_,fid,_ in entries if tag==b'QUST'] == [TARGET,0x08000800]
assert [fid for _,_,fid,_ in entries if fid and fid>>24 != len(MASTERS)] == [TARGET]
assert r[TARGET][:2] == (b'QUST',0) and r[TARGET][2][b'EDID'] == b'zadQuest\0'
body = next(data for _,_,fid,data in entries if fid == TARGET)
header = struct.pack('<4sIII', b'QUST',len(body),0,TARGET)
assert esp.count(header)==1
offset=esp.index(header)
rebind(esp[offset:offset+24+len(body)], reverse=True)
print('PASS unique reversible zadQuest binding, complete 272-property library and both aliases, zero device overrides')
quest,effect,spell,container,msg=[0x08000800+i for i in (0,1,3,5,6)]
cell,marker=0x08000807,0x08000808
assert set(r)=={0,TARGET,quest,effect,spell,container,msg,cell,marker}
assert paths[cell]==((0,int.from_bytes(b'CELL','little')),(2,5),(3,5))
assert paths[marker]==paths[cell]+((6,cell),(8,cell))
assert r[cell][:2]==(b'CELL',0) and r[cell][2][b'DATA']==b'\x01\x00'
assert len(r[cell][2][b'XCLL'])==92
assert r[marker][:2]==(b'REFR',0x400) and struct.unpack('<I',r[marker][2][b'NAME'])==(0x3b,)
assert len(r[marker][2][b'DATA'])==24
assert all(b'XOWN' not in r[i][2] for i in (cell,marker,container))
assert r[0][1]==0 and struct.unpack('<fII',r[0][2][b'HEDR'])[1:]==(18,0x809)
assert [v.rstrip(b'\0').decode() for t,v in fields(next(records(esp))[3]) if t==b'MAST']==[
    'Skyrim.esm','Update.esm','SexLab.esm','SexLabAroused.esm','Devious Devices - Assets.esm',
    'Devious Devices - Integration.esm','Devious Devices - Contraptions.esm','SkyUI_SE.esp']
q=r[quest][2];assert struct.unpack_from('<H',q[b'DNAM'])[0]&1 and struct.unpack('<I',q[b'ALFR'])==(0x14,)
assert vmad(q[b'VMAD'])==({'BSSCoreController':{'PlayerRef':0x14,'PracticeLock':container,'LockProgress':msg,'PauseRecovery':spell},
                           'BSSMCM':{'ModName':'Devious Mechanics'},
                           'BSSMeterWidget':{'WidgetName':'Devious Mechanics Orgasm Meter'}},('BSSPlayerAlias',{}))
assert vmad(r[container][2][b'VMAD'])==({'BSSPickReference':{}},None)
assert struct.unpack_from('<ii',r[effect][2][b'DATA'],64)==(34,157)
assert struct.unpack('<I',r[spell][2][b'EFID'])==(effect,)
assert struct.unpack('<I',(mod/'Seq/DeviousMechanics.seq').read_bytes())==(quest,)
print('ESP/SEQ: private interior and persistent marker plus five legacy records; MCM, player alias, spell, container and message bindings validated.')
class PluginInfo(ctypes.Structure):
    _fields_=[('version',ctypes.c_uint32),('name',ctypes.c_char_p),('pluginVersion',ctypes.c_uint32)]
dll=(native/'DeviousMechanics.dll').resolve()
pe=dll.read_bytes();peoff=struct.unpack_from('<I',pe,0x3c)[0]
assert pe[peoff:peoff+6]==b'PE\0\0\x64\x86'
assert all(name.encode()+b'\x00' in pe for name in apis)
assert all(key in pe for key in (b'DD menu installed=', b'MenuStatus', b'AcceptMenuAction', b'AcceptFurnitureAction'))
assert not any(k in pe.lower() for k in (b'questbinding',b'inititemimpl',b'questtrial',b'questinitse'))
assert not re.search(rb'[a-zA-Z]:\\[A-Za-z0-9 _.()-]+\\',pe), 'Local source path in DLL'
lib=ctypes.CDLL(str(dll))
lib.SKSEPlugin_Query.argtypes=[ctypes.c_void_p,ctypes.POINTER(PluginInfo)]
lib.SKSEPlugin_Query.restype=ctypes.c_bool
info=PluginInfo()
assert lib.SKSEPlugin_Query(None,ctypes.byref(info)) and info.name==b'DeviousMechanics'
version=(ctypes.c_uint32*195).in_dll(lib,'SKSEPlugin_Version')
assert lib.SKSEPlugin_Load and tuple(version[:2]) == (1,0x01010010) and version[194]&1
assert info.pluginVersion == 0x01010010
print('DLL: x64 image, CRT dependencies resolved, offline SKSE metadata query passed. SKSEPlugin_Load was not invoked.')
print('DLL SHA-256:',hashlib.sha256(pe).hexdigest())


print('PASS v1.1.1 candidate. In-game menu dispatch and player binding require live verification.')
