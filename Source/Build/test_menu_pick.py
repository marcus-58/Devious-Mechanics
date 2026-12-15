"""Run the compiled DD choice and the two Mechanics queue entrances separately.
The runtime stack and delivery still need a player test. No device list or patch.
"""
from pathlib import Path
import sys
from test_meter import execute
from test_search import parse


def check(out, dd):
    eq = parse(dd/'zadEquipScript.pex')[0]
    kinds = {}
    pick = parse(out/'BSSWearablePick.pex',locals_by_method=kinds)[0]
    assert kinds[':acceptmenuaction']['d']=='zadequipscript'
    assert kinds[':acceptmenuaction']['request']=='int'
    wear = parse(out/'BSSWearable.pex')[0]
    core = parse(out/'BSSCoreController.pex')[0]

    def branch(code,types,absent):
        # Emulate failed Papyrus downcasts using the compiled destination type.
        return [(13,[a[0],False]) if op==14 and types.get(a[0])==absent else (op,a) for op,a in code]

    def menu(choice,confirm=1,top=2):
        env = {'::zad_devicemsg_var':'wear', '::zad_deviceescapemsg_var':'attempt',
               '::zad_dd_escapedevicemsg_var':'choice', '::libs_var':'L','::zad_dd_repairlockmsg_var':'repair'}
        called = []
        def call(obj, method, args):
            if method=='show': return {'wear':top, 'attempt':0, 'choice':choice,'repair':confirm}[obj]
            if method=='devicemenuremovewithoutkey':
                return execute(eq[':'+method],env.copy(),call)
            if method=='playerref': return 'P'
            if method=='isunequipdeviceconflict': return False
            if method=='lookupdevicetype':return 'type'
            if method=='getintvalue':return 1
            if method=='repairjammedlock':
                called.append(method)
                return -1
            called.append(method)
        execute(eq[':devicemenu'],env,call)
        return called

    for i,name in enumerate(('escapeattemptstruggle','escapeattemptlockpick','escapeattemptcut','displaydifficultymsg')):
        assert menu(i)==[name,'devicemenuext']
    assert menu(-1)==['devicemenuext']
    assert menu(4,0)==['repairjammedlock','devicemenuext']
    assert menu(4,1)==menu(4,-1)==['devicemenuext']
    assert menu(0,top=1)==['devicemenuremovewithkey','devicemenuext']
    assert menu(0,top=-1)==['devicemenuext']
    print('PASS DD NG menu choices including unclaimed Pick Lock and consumed return')

    methods = {'queueescape':(pick,'d picklock service request'), 'playermenu':(wear,'player device'),
               'escapeblock':(wear,'player device inventoryitem rendered picking service'),
               'strugglechance':(wear,'basechance cutchance'),'plugblocked':(pick,'plug p'),
               'matches':(wear,'player device inventoryitem rendered'), 'begin':(core,'device'),
               'isbusy':(core,'')}

    def run(*, trial=True, wearer=None, removal=0, worn=True, protected=False, stale=False, replay=False,
            op=1, manipulated=False, jam=False, blocked=False, key=True,
            chance=15., count=10, notice=False):
        calls=[]
        props=dict(libs='L',playerref='P',getalias='alias',getactorreference='P',getplayer='P',
                   deviceinventory='I',devicerendered='R',zad_deviousdevice='K',devicewearer=wearer,
                   getbaseobject='I',isequipped=worn,getintvalue=removal,isdead=False,zad_questitem='Q',
                   zad_blockgeneric='B',zad_deviousheavybondage='H',lockpick='tool',allowlockpick=True,
                   allowedlockpicks=[],lockpickescapechance=chance,lockaccessdifficulty=0.,islockjammed=int(jam),
                   getitemcount=count,notification=None,wornhaskeyword=False,getowningquest='host',pauserecovery='spell',
                   practicelock='practice',isbusyaction=False,isrecoverygateactive=False,getactorvalue=100,
                   budget=60,reserve=True,trace=None,registerforsingleupdate=None,ismenuopen=True,
                   closemenu=None,note=None,baseescapechance=20.,cutdeviceescapechance=20.,
                   getsetting=10.,devicekey='key',zad_nonuniquekey='generic',lookupdevicetype='gloves',
                   isunequipdeviceconflict=False,devicemenuremovewithkey=None,
                   removepluglock=None,zad_deviousbelt='belt',zad_deviouspluganal='anal',
                   zad_kw_inflatableplugvaginal='v',zad_kw_inflatablepluganal='a',zad_dd_escapedevicemsg='choice')
        ticket=None if stale else [7,'I','R']
        def call(obj,name,a):
            nonlocal ticket
            calls.append((name,a))
            if name in methods:
                lib,params=methods[name]
                env=dict(zip(params.split(),a,strict=True))
                env.update(ticket=0,releasing=False,target=False,cleaningup=False,actionid=0,
                           **{'::pauserecovery_var':'spell','::playerref_var':'P'})
                code=lib[':'+name]
                if name=='queueescape' and op!=6:
                    code=branch(code,kinds[':'+name],'zadplugscript')
                return execute(code,env,call)
            if name=='getformfromfile':
                return {(0x63013,'devious devices - integration.esm'):'choice',(0x800,'deviousmechanics.esp'):'host'}[tuple(a)]
            if name=='haskeyword': return (protected and a[0]=='Q') or (key and a[0]=='generic')
            if name=='wornhaskeyword' and a[0]=='belt': return blocked
            if name=='getintvalue' and 'manipulated' in a[1]:return int(manipulated)
            if name=='claimmenuaction':
                if a!=ticket: return 0
                ticket=None
                return op
            return props[name]
        for _ in range(2 if replay else 1):
            if trial:
                execute(pick[':acceptmenuaction'],dict(d='D',request=7),call)
            else:
                execute(pick[':tryqueue'],dict(d='D',picklock=True,service=0),call)
        names=[k for k,_ in calls]
        assert names.count('claimmenuaction')==int(trial)*(1+replay)
        assert names.count('reserve')==names.count('registerforsingleupdate')==names.count('closemenu')
        assert names.count('devicemenuremovewithkey')==int(op==5 and manipulated)
        assert names.count('removepluglock')==int(op==6 and (blocked or manipulated))
        notifications = [args for name,args in calls if name=='notification']
        assert notifications == ([['$bss_unpickable']] if notice else []), notifications
        if notice:
            assert not {'begin','reserve','registerforsingleupdate','closemenu','getactorvalue',
                        'budget','getitemcount','removeitem','runlockpick','escapeattemptlockpick'} & set(names)
            assert sum('unpickable' in args[0] for name,args in calls if name=='note') == 1
        return names.count('reserve')

    assert run()==run(replay=True)==run(wearer='P')==1
    assert run(chance=0,notice=True,replay=True)==run(chance=0,count=0,notice=True)==0
    assert run(chance=0,protected=True)==run(chance=0,stale=True)==run(chance=0,wearer='NPC')==0
    assert run(chance=0,op=6)==1
    print('PASS zero-chance wearable pick: one denial, no search, stamina, tool use or DD retry')
    assert run(wearer='NPC')==run(stale=True)==run(worn=False)==run(protected=True)==0
    assert run(trial=False,removal=1)==run(trial=False,wearer='P')==1
    assert run(trial=False)==run(trial=False,wearer='NPC',removal=1)==0
    for op in (2,3,4,5,6):
        assert run(op=op,jam=op==4,replay=True)==1
        assert run(op=op,jam=op==4,stale=True)==0
    assert not run(op=4)
    for op in (5,6):
        assert not run(op=op,manipulated=True)
        assert not run(op=op,key=False)
    assert not run(op=6,blocked=True)
    print('PASS compiled receiver, single reservation, stale/replay, owner, removal, protected gear and R2 guards')

    decl,local={},{}
    parse(dd/'zadcFurnitureScript.pex',declarations=decl)
    assert decl['islockmanipulated']=='bool'
    furniture=parse(out/'BSSFurniture.pex',locals_by_method=local)[0]

    assert local[':acceptfurnitureaction']['device']=='zadcfurniturescript'
    assert local[':acceptfurnitureaction']['request']=='int'

    def placed(op,*,bound=False,occupied=True,scripted=False,shield=True,valid=True,effort=1,total=1,opened=0,events=True):
        log=[]
        values=dict(getcontroller='host',user='P',getplayer='P',playerref='P',pauserecovery=True,
                    isbusy=False,isrecovering=False,devicekey='key',practicelock=True,allowlockpick=True,
                    lockpickescapechance=20.,allowedlockpicks=[],libs='DD',lockpick='tool',getitemcount=1,
                    zad_deviousheavybondage='heavy',wornhaskeyword=False,stamina=100,budget=60,
                    zad_nonuniquekey='generic',haskeyword=True,checklockshield=shield,lockaccessdifficulty=0.,
                    numberofkeysneeded=total,senddevicemodevents=events,getintvalue=opened,begin=-1,
                    calculatedifficultymodifier=1.,runlockpick=effort,runkey=effort==1,isvalid=valid,
                    clib='C',scripteddevice=scripted,getdevice='D' if occupied else None,getvalue=0.,
                    zaddeviceescapesuccesscount='counter',claimfurnitureaction=op)
        def invoke(name,**env):
            code=furniture[':'+name]
            if not bound: code=branch(code,local[':'+name],'bssfurniture')
            def call(obj,method,args):
                log.append(method)
                if method=='playerin':return invoke(method,device=args[0])
                if method=='unlockactor':values['user']=None
                if method in ('removeitem','unlockactor','note','finish','setintvalue','unsetintvalue',
                              'showprogressaftermenu','notification','setvalue'):return None
                return values[method]
            return execute(code,env,call)
        invoke('acceptfurnitureaction',device='D',request=1)
        assert log.count('finish')==log.count('begin')
        return [x for x in log if x in ('claimfurnitureaction','runkey','runlockpick','removeitem','unlockactor',
                                        'setvalue','setintvalue','showprogressaftermenu')]
    claim=['claimfurnitureaction']
    for op,action in [(7,'runlockpick'),(8,'runkey')]:
        assert not placed(op,bound=True)
        assert placed(op,occupied=False)==placed(op,scripted=True)==placed(op,total=2,events=False)==claim
        assert placed(op,valid=False)==placed(op,effort=-1)==claim+[action]
        assert placed(op,total=2)==claim+[action]+(['removeitem'] if op==8 else [])+['setintvalue','showprogressaftermenu']
    assert placed(8,shield=False)==claim
    assert placed(8,total=2,opened=1)==claim+['runkey','removeitem','unlockactor']
    assert placed(7)==claim+['runlockpick','unlockactor','setvalue']
    print('PASS unbound furniture, bound exclusion, shield, cancel, invalidation and shared multi-lock progress')


if __name__=='__main__':
    check(*map(Path,sys.argv[1:]))
