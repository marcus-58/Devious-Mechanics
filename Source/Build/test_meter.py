"""Run the compiled player input branches without loading the game."""
from itertools import product
from math import isclose
import operator
from pathlib import Path
import sys
from test_search import parse

BINARY = {1:operator.add, 2:operator.add, 3:operator.sub, 4:operator.sub, 5:operator.mul, 6:operator.mul,
          7:lambda a,b:int(a/b), 8:operator.truediv, 9:operator.mod, 15:operator.eq, 16:operator.lt, 17:operator.le, 18:operator.gt,
          19:operator.ge, 27:lambda a,b:str(a)+str(b)}


def execute(code, env, call):
    def value(x):
        return env.get(x,x)
    pc = 0
    for _ in range(5000):
        if pc==len(code):
            return None
        op,a = code[pc]
        step = 1
        if op==26:
            return value(a[0])
        if op in (13,14):
            env[a[0]] = value(a[1])
            if op==14 and env[a[0]] is None:
                env[a[0]] = False
        elif op==10:
            env[a[0]] = not value(a[1])
        elif op in BINARY:
            env[a[0]] = BINARY[op](value(a[1]),value(a[2]))
        elif op==20:
            step = a[0]
        elif op in (21,22):
            if bool(value(a[0]))==(op==21):
                step = a[1]
        elif op==24:
            env[a[1]] = call("parent",a[0],list(map(value,a[2:])))
        elif op in (23,25):
            obj,method = (value(a[1]),a[0]) if op==23 else (a[0],a[1])
            env[a[2]] = call(obj,method,list(map(value,a[3:])))
        elif op==28:
            env[a[2]] = call(value(a[1]),a[0],[])
        elif op==29:
            call(value(a[1]),a[0],[value(a[2])])
        elif op==30:
            env[a[0]] = [False]*a[1]
        elif op==31:
            env[a[0]] = len(value(a[1]))
        elif op==32:
            env[a[0]] = value(a[1])[value(a[2])]
        elif op==33:
            value(a[0])[value(a[1])] = value(a[2])
        else:
            raise AssertionError((pc,op,a))
        pc += step
    raise AssertionError('nonterminating branch')


def check(out,dd):
    types = {}
    lib,props = parse(out/'BSSDeviceLibrary.pex',types)
    assert types=={'bssdevicelibrary':'zadlibs'} and not props
    parent,_ = parse(dd/'zadLibs.pex')
    core,_ = parse(out/'BSSCoreController.pex')
    alias,_ = parse(out/'BSSPlayerAlias.pex',types)
    assert types['bssplayeralias']=='bsswearablepick'
    def calls(code):
        return [a[1] if op==25 else a[0] for op,a in code if op in (23,24,25)]
    assert calls(alias[':onplayerloadgame']).count('resetwearablepick')==1
    assert calls(alias[':onplayerloadgame']).count('resetafterload')==1
    sync = calls(core[':sync'])
    assert sync.count('syncarousal')==1 and sync.index('syncarousal')<sync.index('ready')
    assert 'getsetting' not in sync and 'registercontroller' in calls(core[':resetafterload'])
    assert 'sync' in calls(core[':registercontroller']) and 'sync' in calls(core[':onupdate'])
    assert sync.index('playerbinding') < sync.index('setdevicekeywords') < sync.index('setshockcontext') < sync.index('ready')
    assert calls(core[':onnative']).count('actororgasm')==1
    assert calls(core[':onnative']).index('expectdeviceecho')+1==calls(core[':onnative']).index('actororgasm')
    # Replay the compiled routing without requiring each optional provider.
    for osl,slo,source,sample,expected in (
            (True,False,'readarousal',43.5,43.5),
            (False,True,'getactorarousal',0,0),
            (False,False,'getfactionrank',79,79),
            (False,False,'getfactionrank',-1,50),
            (False,False,None,None,50)):
        observed=[]
        def provider(obj,name,args):
            if name=='aroused': return 'api' if source else None
            if name=='slaarousal': return 'rank'
            if name=='trace': return
            if name=='setcachedarousal':
                observed.append(args[0])
                return
            assert name==source, (name,source)
            return sample
        execute(core[':syncarousal'],dict(libs='lib',useosl=osl,useslo=slo,warnedarousal=False,
                                          **{'::playerref_var':'P'}),provider)
        assert observed==[expected], observed
    print('PASS compiled OSL, SLO, faction, valid zero and unavailable arousal branches')
    for method in ('deflateanalplug','deflatevaginalplug'):
        assert ':'+method not in lib and calls(parent[':'+method]).count('sendinflationevent')==1
    for who,source,arousal in product(('P','N',None),('DD','other',None),(-1,10)):
        log = []
        env = {'::playerref_var':'P','who':who,'source':source,'libs':'DD','arousal':arousal,'tid':9,'hasplayer':who=='P'}
        for method in ('onsl','onseparate','ondevice'):
            execute(core[':'+method],env,lambda obj,name,args:log.append((name,args)))
        assert log==([('sceneorgasm',[9,0]),('sceneorgasm',[9,1]),('deviceorgasm',[source=='DD' and arousal==-1])] if who=='P' else [])
    for who,enabled in product(('P','N',None),(0,1)):
        log = []
        def call(obj,name,args):
            if name=='bsshandlesplayer':
                return execute(lib[':'+name],{'::playerref_var':'P','who':args[0]},call)
            if name=='getplayer': return 'P'
            if name=='getsetting': return enabled
            log.append((obj,name,args))
        execute(lib[':shockactor'],{'akactor':who},call)
        handled = who=='P' and enabled
        assert log==([('bssnative','notifyplayershock',[1])] if handled else [])+[('parent','shockactor',[who])]
        for method in ('inflateanalplug','inflatevaginalplug'):
            log.clear()
            execute(lib[':'+method],{'akactor':who,'amount':2},call)
            assert len(log)==1 and log[0][:2]==(('self','bssinflate') if handled else ('parent',method))
        for up in (False,True):
            log.clear()
            execute(lib[':sendinflationevent'],{'who':who,'::playerref_var':'P','wasinflated':up,'plugisvaginal':True,'plugstate':4},call)
            assert log==[('parent','sendinflationevent',[who,True,up,4])]+([('self','bssrefreshpressure',[])] if who=='P' and not up else [])
    for vag,start,amount,combat,worn in product((True,False),range(6),(1,3),(True,False),(True,False)):
        log = []
        def pump(obj,name,args):
            if name=='wornhaskeyword': return worn
            if name=='getvalue': return start if obj=='pressure' else 123
            if name=='isincombat': return combat
            log.append((name,args))
            if name=='getsensitivity': return 1.25
        env={'::playerref_var':'P','vaginal':vag,'amount':amount}
        execute(lib[':bssinflate'],env,pump)
        if not worn:
            assert not log
            continue
        level = min(start+amount,5)
        names = [k for k,v in log]
        events = dict(log)
        assert len(events)==len(log)
        assert names.count('setvalue')==int(start<5)
        if start<5: assert events['setvalue']==[level]
        assert events['sendinflationevent']==['P',vag,1,level]
        assert events['updateactorexposure'][:2]==['P',15]
        assert names.index('bssrefreshpressure') < names.index('addzonesensitivity') < names.index('getsensitivity')
        zone,delta = events['addzonesensitivity']
        assert zone==(0 if vag else 3) and isclose(delta,.02,abs_tol=1e-6)
        assert events['addorgasmprogress']==[(6 if vag else 4)*(1.5 if start==5 else 1)*1.25]
        assert ('sexlabmoan' in names)==(not combat)
        assert env['::lastinflationadjustment'+('vaginal' if vag else 'anal')+'_var']==123
    print('PASS compiled player callbacks, load ordering, shock forwarding, deflation and 96 inflation cases')


    check_resist_pose(core)
    check_pulse(lib,parent,dd)


def check_resist_pose(core):
    # Run the compiled event and its helpers with separate locals and the same
    # controller fields. Simulate a graph that ignores a reset during blend-in.
    def run(seconds=.117, interrupt='', takeover='', furniture=False, finish=False, camera=0):
        fields = dict(libs='DD', target=None, actionid=0, animationlibs=None,
                      resistpaused=False, ownedpose=False, firstperson=False,
                      updatingresist=False, handingoffresist=False, resistrevision=0,
                      resistposeat=-1., **{'::playerref_var':'P','::pauserecovery_var':'spell'})
        now = 10.
        held = True
        moving = True
        animating = paused = other = False
        pose = ''
        resets = []
        log = []
        params = {'setresistpresentation':['transition'],'startresist':[], 'stopresist':['transition']}
        def invoke(method, **args):
            env = dict(fields,**args)
            def call(obj,name,a):
                nonlocal held, moving, animating, paused, pose, now, other, camera
                log.append(name)
                if name in params:
                    fields.update({k:env[k] for k in fields})
                    result = invoke(name, **dict(zip(params[name],a,strict=True)))
                    env.update(fields)
                    return result
                if name==interrupt:
                    assert env['updatingresist']
                    held = False
                if name=='addspell': paused=True
                if name=='removespell': paused=False
                if name=='disablecontrols': moving=False
                if name=='updatecontrols': moving=True
                if name=='setanimating': animating=bool(a[1])
                if name=='forcethirdperson': camera=8
                if name=='forcefirstperson': camera=0
                if name=='sendanimationevent':
                    assert a[0]=='P'
                    if a[1]=='idleforcedefaultstate':
                        resets.append(now)
                        if now>=10.50: pose=''
                    else:
                        assert a[1]=='resist' and not moving and animating
                        pose='resist'
                if name=='wait':
                    assert not paused and moving and not animating and not env['updatingresist']
                    now+=a[0]
                    if takeover=='new':
                        env['resistrevision']+=1
                    if takeover=='held': held=True
                    if takeover=='action': env['actionid']-=1
                    if takeover=='scene': other=True
                if name=='actororgasm':
                    assert moving and not paused and not animating and not resets
                    pose='finish'
                return {'isresisting':held,'getcamerastate':camera,'ismovementcontrolsenabled':moving,
                        'getcurrentrealtime':now,'getdevice':furniture,'isanimating':animating or other,
                        'playerisincancellableanimation':False,'is3dloaded':True,'isdead':False,
                        'getcurrentscene':None,'animswitchkeyword':'resist'}.get(name)
            execute(core[':'+method],env,call)
            fields.update({k:env[k] for k in fields})
        invoke('onnative',kind='start')
        assert paused
        now+=seconds
        held=False
        invoke('onnative',kind='finish' if finish else 'stop',value=0)
        assert not paused and moving and not animating and not fields['ownedpose']
        assert not fields['updatingresist'] and not fields['handingoffresist']
        assert log.count('addspell')==log.count('removespell')==1
        if furniture or interrupt:
            assert not pose and not resets
        elif finish:
            assert pose=='finish' and not resets
        elif takeover:
            assert len(resets)==1
        else:
            assert not pose and len(resets)==(2 if seconds<.55 else 1)
            assert isclose(resets[0],10+seconds)
            if len(resets)==2:
                assert isclose(resets[1],10.55,abs_tol=1e-5)
            invoke('onnative',kind='stop')
            invoke('onnative',kind='start')
            assert log.count('disablecontrols')==log.count('updatecontrols')==1
        return camera
    for duration in (.084,.117,.134,.34,.49,.51,.56,1.934):
        assert run(seconds=duration)==0
    assert run(seconds=1.934,camera=8)==8 and run(camera=3)==3
    for step in ('addspell','getdevice','animswitchkeyword','disablecontrols','setanimating'):
        run(interrupt=step)
    for owner in ('new','held','action','scene'):
        run(takeover=owner)
    run(furniture=True)
    assert run(finish=True)==0
    print('PASS compiled resist tap/hold, interrupted setup, stale release, takeover, camera and furniture')


def check_alias_dispatch(player,parent,lib):
    # A saved libs property may still reference the base object on the same
    # quest. Check the actual receiver before exercising the child in isolation.
    assert [a[1] for op,a in parent[':spellcastvibrate']
            if op==23 and a[0]=='vibrateeffect']==['self']
    for instance,methods in [('saved-base',parent),('current-child',lib)]:
        seen = []
        def route(obj,name,args):
            if name=='playerref':
                assert obj==instance
                return 'P'
            if name=='spellcastvibrate':
                assert obj==instance and args==['P','spell']
                # Assume DD already accepted the cast. Its chance and effective
                # spell cost are outside the receiver identity check.
                return execute(parent[':vibrateeffect'],dict(self=obj,akactor='P',vibstrength=4,
                               duration=20,teaseonly=False,silent=False),route)
            assert name=='vibrateeffectv2' and args[0]=='P'
            seen.append(obj)
        execute(player[':onspellcast'],{'::libs_var':instance,'akspell':'spell'},route)
        execute(player[':onrequestvibration'],{'::libs_var':instance,'akactor':'P','vibstrength':4,
                'duration':20,'teaseonly':False,'silent':False,'allowactorinscene':False},route)
        assert seen==[instance,instance]
        notifications=[a[1] for op,a in methods[':vibrateeffectv2'] if op==25 and a[0]=='bssnative']
        expected=['notifyplayervibrationstart','notifyplayervibrationstop'] if methods is lib else []
        assert notifications==expected
    print('PASS spell and async receivers follow alias.libs. Saved base bypasses meter. Live binding still required.')


def pulse_runner(lib,parent,dd):
    params = {
        'vibrateeffectv2':'akactor vibstrength duration teaseonly silent allowactorinscene',
        'bsshandlesplayer':'who', 'bsssites':'', 'bsswaitforturn':'', 'bsssignalweight':'sites',
        'bssplaypulse':'strength weight allowscene', 'bsspulseactive':'elapsed allowscene',
        'stopvibrating':'akactor'}
    player,_ = parse(dd/'zadPlayerScript.pex')
    receiver = player[':onrequestvibration']
    check_alias_dispatch(player,parent,lib)
    spell = parse(dd/'zadActivateVibratorSpell.pex')[0][':oneffectstart']
    assert [a[1] for o,a in spell if o==23 and a[0]=='vibrateeffect']==['::libs_var']*2
    assert ':vibrateeffectasync' not in lib and ':vibrateeffect' not in lib
    sites = ['plugvaginal','pluganal','piercingsvaginal','piercingsnipple','blindfold']

    def run(route='direct',actor='P',enabled=True,mask=1,strength=5,duration=6,tease=True,
            silent=False,allow=False,scene=False,combat=False,replace=0,interrupt='',invalid=False,toggle=False):
        log = []
        rank = 10 if replace else None
        ticks = waited = 0
        shared = {'::playerref_var':'P','::libs_var':'self','bssinpulse':False,'bssinterrupted':False}
        request = [actor,strength,duration,tease,silent,allow]
        pushed = []

        def invoke(code,method,args):
            env = dict(shared,**dict(zip(params[method].split(),args,strict=True)))
            def call(obj,name,a):
                nonlocal rank,ticks,waited
                if obj=='self' and name in params:
                    shared.update({k:env[k] for k in shared})
                    result = invoke(lib[':'+name],name,a)
                    env.update(shared)
                    return result
                if obj=='modevent':
                    if name=='create':
                        assert a==['ddng_requestvibration']
                        return 42
                    assert a[0]==42
                    if name.startswith('push'): pushed.append(a[1])
                    if name=='send':
                        assert pushed==request
                        invoke(receiver,'vibrateeffectv2',pushed)
                    return True
                log.append((name,a))
                if name=='vibrateeffectv2':
                    assert obj=='parent' and a==request
                    return 7
                if name=='wornhaskeyword':
                    if interrupt=='unwear' and ticks>=2: return False
                    tag = a[0].removeprefix('::zad_devious').removesuffix('_var')
                    return bool(mask & (3 if tag=='plug' else 1<<sites.index(tag)))
                if name=='isvalidactorv2':
                    assert a==['P',allow]
                    return not invalid and (allow or not scene) and not (ticks>=2 and interrupt=='invalid')
                if name=='setvibrating': rank=a[1]
                if name=='stopvibrating': rank=None
                if name=='isvibrating': return rank is not None
                if name=='getvibrating': return rank or 0
                if name=='wait':
                    assert a==[1.]
                    if not shared['bssinpulse']:
                        waited+=1
                        if waited==replace: rank=None
                    else:
                        ticks+=1
                        if ticks==2 and interrupt=='cancel':
                            invoke(lib[':stopvibrating'],'stopvibrating',['P'])
                            env.update(shared)
                        if ticks==2 and interrupt=='replace': rank=0
                if name=='randomint': assert a==[5,20]
                return {'getplayer':'P','getsetting':enabled and not (toggle and ticks>=2),'getname':'Player','play':55,'volumevibrator':.8,
                        'getactorexposure':100,'ceiling':60,'randomint':7,'isincombat':combat,
                        'isinfaction':False}.get(name)
            ret = execute(code,env,call)
            shared.update({k:env[k] for k in shared})
            return ret

        method = 'vibrateeffectv2'
        code = {'direct':lib[':'+method],'spell':parent[':vibrateeffect'],'async':parent[':vibrateeffectasync']}[route]
        ret = invoke(code,method,request)
        names = [n for n,a in log]
        def args(name):
            return [a for n,a in log if n==name]
        assert not set(names)&{'actororgasm','edgeactor','startthirdpersonanimation','strugglescene','setanimating','disablecontrols'}
        if not enabled or actor!='P':
            assert ret==7 and names.count('vibrateeffectv2')==1 and 'sendmodevent' not in names
            return
        if invalid or not mask&15 or (scene and not allow) or replace>30:
            assert ret==-2 and not set(names)&{'play','sendmodevent','notifyplayervibrationstart','notifyplayervibrationstop'}
            assert waited==(30 if replace>30 else 0)
            return
        assert ret==(None if route=='async' else 0)
        assert waited==replace and ticks==(2 if interrupt else duration or 7)
        assert not shared['bssinpulse'] and rank is None
        assert names.count('notifyplayervibrationstart')==names.count('notifyplayervibrationstop')==1
        assert names.count('stopvibrating')==1 and args('stopinstance')==[[55]]
        assert names.count('notifyplayer')==(0 if silent else 2)
        assert names.count('applyexpression_v2')==1 and names.count('resetexpressionraw')==int(interrupt!='invalid')
        assert args('setvibrating')==([['P',0]] if replace else [])+[['P',duration or 7]]
        weight = sum(w for i,w in enumerate([.7,.3,.5,.25]) if mask&(1<<i))*(1.15 if mask&16 else 1)
        value,dd_weight = args('notifyplayervibrationstart')[0]
        assert value==strength and isclose(dd_weight,weight,rel_tol=1e-6)
        assert args('sendmodevent')==[['devicevibrateeffect'+kind,'Player',strength*dd_weight] for kind in ('start','stop')]
        assert names.index('notifyplayervibrationstart')<names.index('play')<names.index('stopinstance')<names.index('notifyplayervibrationstop')
        assert args('updateexposure')==([] if combat else [['P',5*dd_weight,1] for i in range(0,ticks,6-strength)])
        assert args('createdetectionevent')==[['P',strength*10] for i in range(0,ticks,2)]

        return args('sendmodevent')

    return run


def check_pulse(lib,parent,dd):
    run = pulse_runner(lib,parent,dd)
    for route,tease,silent in product(('direct','spell','async'),(True,False),(True,False)):
        run(route=route,tease=tease,silent=silent)
    for mask,strength in product(range(32),range(1,6)):
        run(mask=mask,strength=strength)
    for delay in (1,3,30,31): run(replace=delay)
    for kind in ('unwear','invalid','cancel','replace'): run(interrupt=kind)
    run(actor='NPC',allow=True);run(enabled=False);run(invalid=True);run(duration=0)
    run(scene=True);run(route='async',scene=True,allow=True);run(combat=True);run(toggle=True)
    print('PASS compiled DD request/async paths, weights, cadence, replacement timeout, cancellation, scene and fallback')


if __name__=='__main__':
    check(Path(sys.argv[1]),Path(sys.argv[2]))
