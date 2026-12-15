"""Compile the production state transitions against small offline engine fixtures."""
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
source = '\n'.join(path.read_text(encoding='utf-8-sig') for path in (root/'native').glob('*.cpp'))

def function(name):
    match = re.search(r'^\w+\s+'+name+r'\s*\(', source, re.M)
    start = source.index('{', match.end())
    depth = 0
    for pos in range(start, len(source)):
        if source[pos] == '{': depth += 1
        if source[pos] == '}':
            depth -= 1
            if depth == 0: return source[match.start():pos+1]
    raise ValueError(name)

fixture = r'''
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <limits>
#include <numeric>
#include <tuple>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <vector>
#include <utility>
#include <cstdio>
#include <map>
#include <random>
#include <set>
#include <string>
#include "IniConfig.h"
#include "WearablePick.h"
namespace wearable = bss::wearable;
bss::IniConfig ini;
float bss::IniConfig::maxVibratorMultiplier() const {return std::accumulate(vibrators.begin(),vibrators.end(),0.f);}
namespace spdlog {template<typename... T> void info(T...) {}}
constexpr std::array<float, 6> defaultZoneCaps{.25f, .25f, .18f, .16f, .08f, .08f};
constexpr int damage=0,stamina=0;
using Clock = std::chrono::steady_clock;
using Tag = void;
namespace RE {
using FormID = unsigned;
struct BGSKeyword { int id{}; };
struct Tagged {
 std::set<int> tags;
 bool HasKeyword(BGSKeyword *kw){return tags.contains(kw->id);}
};
struct Effect {Tagged *baseEffect;};
struct Enchantment {std::vector<Effect*> effects;};
struct TESBoundObject : Tagged {
 Enchantment *formEnchanting{};
 bool IsArmor(){return true;}
 template<class T>T *As(){return this;}
};
using TESObjectARMO = TESBoundObject;
struct Entry { bool worn=true; bool IsWorn(){return worn;} };
struct Actor {
 std::map<TESBoundObject*,std::pair<int,Entry*>> inventory;
 template<class Predicate> auto GetInventory(Predicate){return inventory;}
 Actor *AsMagicTarget(){return this;}
 bool HasMagicEffectWithKeyword(BGSKeyword*,int){return false;}
 bool IsSneaking(){return false;}
 float energy=100,max=100,minCharge=0; bool dead=false;
 Actor* AsActorValueOwner(){return this;} Actor* AsActorState(){return this;}
 float GetActorValue(int){return energy;} float GetActorValueModifier(int,int){return energy-max;}
 void RestoreActorValue(int,int,float v){if(std::abs(v)>=minCharge || energy+v<=0)energy+=v;}
 bool IsDead(){return dead;} bool IsInCombat(){return false;} bool IsSwimming(){return false;}
 bool IsOnMount(){return false;} bool GetCurrentScene(){return false;}
};
using PlayerCharacter=Actor;
struct UI {static inline UI* active{}; static UI* GetSingleton(){return active;} template<class T>T* GetMenu(){static T m;return &m;} int numPausesGame=1; std::set<std::string> menus; bool IsMenuOpen(const char* key){return menus.contains(key);}};
struct TESObjectREFR {bool locked=true;bool IsLocked(){return locked;}} ref;
struct TESForm {template<class T>static T* LookupByID(int id){if(!id)return nullptr;
 if constexpr(std::is_same_v<T,TESObjectREFR>)return &ref;
 else {static std::map<int,BGSKeyword> keys;keys[id].id=id;return &keys[id];}}};
struct LockpickingMenu {float sweetSpotAngle{},partialPickAngle{};bool animating{},init3DElements{},menuCleared{};std::uint32_t numBrokenPicks{}; LockpickingMenu& GetRuntimeData2(){return *this;} static inline TESObjectREFR* target=&ref; static TESObjectREFR* GetTargetReference(){return target;}};
}
struct Setting{float value,lo,hi;};
std::map<std::string,Setting> config{
#include "settings.inc"
};
// METER_DECLARATIONS

bool cancel=false,gate=false;std::mt19937 rng{42};std::array<bool,282> keys{};
std::recursive_mutex lock;std::chrono::steady_clock::time_point previous{};
// HUD_DECLARATIONS
void resetHudTransient(){hudState={};} int flashes=0; void flashHud(){++flashes;}
namespace SKSE {
struct SerializationInterface {
 std::vector<unsigned char> bytes; std::uint32_t tag=0,version=0;size_t at=0;bool delivered=false;
 bool OpenRecord(std::uint32_t t,std::uint32_t v){tag=t;version=v;bytes.clear();at=0;delivered=false;return true;}
 template<class T>void WriteRecordData(T v){auto p=reinterpret_cast<const unsigned char*>(&v);bytes.insert(bytes.end(),p,p+sizeof(T));}
 bool GetNextRecordInfo(std::uint32_t &t,std::uint32_t &v,std::uint32_t &n){if(delivered)return false;delivered=true;t=tag;v=version;n=static_cast<std::uint32_t>(bytes.size());return true;}
 template<class T>size_t ReadRecordData(T& v){if(at+sizeof(T)>bytes.size())return 0;memcpy(&v,bytes.data()+at,sizeof(T));at+=sizeof(T);return sizeof(T);}
};}
using String = std::string;
int closeCount=0; void closeMenu(const char*){++closeCount;} int bssOrgasmSends=0;
using Event=std::tuple<std::string,std::string,float>;
std::vector<Event> events;
void send(const char* name,const char* arg = "",float n = 0){
    if(std::strcmp(name,"BSS_Orgasm")==0)++bssOrgasmSends;
    events.emplace_back(name,arg,n);
}
void resist(bool,bool = false);

'''
header = (root/'native/Core.h').read_text()
fixture = fixture.replace('// METER_DECLARATIONS', header[header.index('enum DeviceKeyword'):header.index('struct HudState')])
fixture = fixture.replace('// HUD_DECLARATIONS', header[header.index('struct HudState'):header.index('inline bool gate')])
functions = ('setting','wantsMeter','efficiency','multiplier','resist','sampleResistKey','NotifyPlayerVibrationStart','NotifyPlayerVibrationStop','Reserve','StartEffort','Result','PickBudget','PickSearch','IsOurPickMenu','spend','spendEffort','fraction','roll','stepAction','stepPick','observePickExit','resumeAfterBreak','SetDeviceKeywords','refreshEquipmentStats','gearSensitivity','zoneSensitivity','sensitivity',
             'vibratorMultiplier','vibrationInput','vibrationRate','resistRate',
             'GetPlayerArousal','GetVibrationGainPerSecond','GetResistReductionPerSecond',
             'GetOrgasmMeter','GetSetting','GetResistEfficiency','GetVibratorMultiplier','GetSensitivity','IsBusyAction','IsResisting',
             'SetExternalStimulation','ClearExternalStimulation','AddOrgasmProgress','SetDenialOverride','SetOrgasmDeferred','validZone','AddZoneSensitivity','ResetOrgasmMeter','SetCachedArousal','settleExternal','NotifyExternalOrgasm','SceneOrgasm','ExpectDeviceEcho','DeviceOrgasm','MeterReady','NotifyPlayerShock','hasKeyword','interruptResist','applyPendingShock','edge','finish','finishOrDefer','stepMeter','resetTransient','save','load')
cases = r'''
void near(float a,float b){if(std::abs(a-b)>=0.002f){fprintf(stderr,"expected %f, got %f\n",b,a);exit(2);}}
void testPulse(){
 RE::Actor p;
 resetTransient();events.clear();bssOrgasmSends=0;
 SetCachedArousal(nullptr,100);
 NotifyPlayerVibrationStart(nullptr,5,.7f);
 meter.level=50;stepMeter(&p,1,false);near(meter.level,52.8f);
 stepMeter(&p,1,true);near(meter.level,52.8f);
 keys[34]=true;stepMeter(&p,1,false);near(meter.level,49.1f);near(p.energy,97.5f);
 stepMeter(&p,1,true);near(p.energy,97.5f);keys[34]=false;
 assert((events==std::vector<Event>{{"BSS_Internal","start",0.f},{"BSS_ResistStateChanged","",1.f},
                                     {"BSS_Internal","stop",0.f},{"BSS_ResistStateChanged","",0.f}}));
 config["OrgasmEnabled"].value=0;stepMeter(&p,1,false);near(meter.level,49.1f);
 assert(meter.vibStrength==5);near(multiplier(),1);
 config["OrgasmEnabled"].value=1;stepMeter(&p,1,false);near(meter.level,51.9f);
 NotifyPlayerVibrationStop(nullptr);stepMeter(&p,1,false);near(meter.level,49.9f);
 NotifyPlayerVibrationStart(nullptr,2,.3f);stepMeter(&p,1,false);near(meter.level,50.38f);
 meter.level=99.9f;events.clear();
 stepMeter(&p,1,false);near(meter.level,0);assert(meter.performance && bssOrgasmSends==1);
 assert((events==std::vector<Event>{{"BSS_Orgasm","",0.f},{"BSS_Internal","finish",0.f}}));
 ExpectDeviceEcho(nullptr);stepMeter(&p,1,false);DeviceOrgasm(nullptr,true);
 near(meter.level,.48f);assert(bssOrgasmSends==1);
 meter.performance=false;meter.sexScene=true;meter.level=100;stepMeter(&p,0,false);
 assert(!meter.performance && bssOrgasmSends==2 && events.back()==Event("BSS_Internal","finish",2.f));
 RE::TESObjectARMO gear; RE::Entry worn;gear.tags.insert(101);p.inventory[&gear]={1,&worn};
 for(int mode=0;mode<2;++mode){
    meter.edgeOnly=mode?0:101;meter.edgeRandom=mode?101:0;ini.edgeRandomChance=1;
    meter.level=100;events.clear();stepMeter(&p,0,false);stepMeter(&p,1.5f,false);
    near(meter.level,80);assert(bssOrgasmSends==2);
    assert((events==std::vector<Event>{{"BSS_Internal","edge",0.f},{"BSS_Edged","",0.f}}));
 }
 ini.edgeRandomChance=.75f;
 NotifyPlayerVibrationStop(nullptr);near(meter.fallbackMult,0);
 assert(!meter.vibStrength);resetTransient();
 puts("PASS player pulse, resistance, pause, stop, replacement, full, scene, EdgeOnly/Random and DD echo");
}
void testPlaytime(){
 RE::Actor p;
 resetTransient();events.clear();bssOrgasmSends=0;
 // An update replaces its channel. Stopping a pulse must not clear another source.
 SetExternalStimulation(nullptr,"dpt_surf",2);
 SetExternalStimulation(nullptr,"dpt_surf",1);
 SetExternalStimulation(nullptr,"dpt_reward",5.5f);
 SetExternalStimulation(nullptr,"other",.5f);
 SetCachedArousal(nullptr,100);
 NotifyPlayerVibrationStart(nullptr,5,.7f);
 AddOrgasmProgress(nullptr,65);
 near(GetVibratorMultiplier(nullptr),.7f);near(GetSensitivity(nullptr),1);
 stepMeter(&p,1,false);near(GetOrgasmMeter(nullptr),74.8f);
 NotifyPlayerVibrationStop(nullptr);
 ClearExternalStimulation(nullptr,"dpt_surf");
 stepMeter(&p,1,false);near(GetOrgasmMeter(nullptr),80.8f);
 assert(!IsBusyAction(nullptr) && !IsResisting(nullptr));
 near(GetSetting(nullptr,"ResistBaseSpeed")*GetResistEfficiency(nullptr),6.5f);
 keys[34]=true;stepMeter(&p,1,false);keys[34]=false;
 assert(IsResisting(nullptr));near(GetOrgasmMeter(nullptr),80.3f);
 stepMeter(&p,0,false);assert(!IsResisting(nullptr));
 // The refusal override wins even with a shock-on-full toy.
 RE::TESObjectARMO gear;RE::Entry worn;gear.tags.insert(101);p.inventory[&gear]={1,&worn};
 meter.shockOnFull=101;events.clear();
 SetDenialOverride(nullptr,true);AddOrgasmProgress(nullptr,30);stepMeter(&p,0,false);
 assert(bssOrgasmSends==0 && events.size()==2 && events.back()==Event("BSS_Edged","",0.f));
 stepMeter(&p,1.5f,false);near(GetOrgasmMeter(nullptr),80);
 SetDenialOverride(nullptr,false);gear.tags.clear();
 SetOrgasmDeferred(nullptr,true);AddOrgasmProgress(nullptr,30);stepMeter(&p,0,false);
 near(GetOrgasmMeter(nullptr),100);assert(!bssOrgasmSends);
 for(auto key:{"dpt_reward","dpt_sl","dpt_surf","dpt_overload","dpt_public","dpt_rgl"}){
     SetExternalStimulation(nullptr,key,3);ClearExternalStimulation(nullptr,key);
 }
 assert(meter.channels.size()==1 && meter.channels.contains("other"));
 SetOrgasmDeferred(nullptr,false);stepMeter(&p,0,false);assert(bssOrgasmSends==1);
 ExpectDeviceEcho(nullptr);DeviceOrgasm(nullptr,true);assert(bssOrgasmSends==1);
 stepMeter(&p,1,false);near(GetOrgasmMeter(nullptr),.5f);
 // Repeated overload completions remain distinct while the first animation runs.
 SetExternalStimulation(nullptr,"dpt_overload",7.5f);
 for(int i=0;i<2;++i){
    AddOrgasmProgress(nullptr,93);stepMeter(&p,1,false);near(GetOrgasmMeter(nullptr),0);
    assert(bssOrgasmSends==2+i);
 }
 resetTransient();assert(meter.channels.empty() && !meter.denial && !meter.orgasmDeferred);
 puts("PASS Playtime channel isolation, surf suppression, denial priority, deferred release and overload");
}
void testResistKey(){
 RE::Actor p;
 resetTransient();events.clear();
 config["ResistKey"].value=33;
 meter.level=65;meter.arousal=100;
 NotifyPlayerVibrationStart(nullptr,5,.7f);
 // At 120 Hz, reject individual debits below 0.1 to exercise carry.
 p.minCharge=.1f;
 auto frame=[&](bool pressed,bool paused=false){
     sampleResistKey(33,pressed,paused,p.energy);stepMeter(&p,1.f/120,paused);
 };
 for(int i=0;i<600;++i){
     // Simulate an absent down edge and spurious up after 0.1 s.
     if(i==12)keys[33]=false;
     frame(true);assert(meter.resisting);
 }
 near(meter.resistTime,5);near(meter.resistCharge.seconds,5);
 near(float(meter.resistCharge.charged+meter.resistCharge.remainder),12.5f);
 assert(p.energy>=87.49f && p.energy<87.61f && meter.level>46.4f && meter.level<46.7f);
 const auto left=p.energy;
 frame(false);assert(!meter.resisting && p.energy==left);
 assert(std::count(events.begin(),events.end(),Event("BSS_ResistStateChanged","",1.f))==1);
 assert(std::count(events.begin(),events.end(),Event("BSS_ResistStateChanged","",0.f))==1);
 meter.performance=true;frame(true);assert(!meter.resisting);
 meter.performance=false;frame(true);assert(meter.resisting);
 frame(true,true);assert(!meter.resisting && p.energy==left);
 frame(true);assert(meter.resisting);
 NotifyPlayerShock(nullptr,true);frame(true);
 assert(!meter.resisting && !keys[33]);
 keys[33]=true;frame(true);assert(!meter.resisting);
 frame(false);frame(true);assert(meter.resisting);
 p.minCharge=0;p.energy=.01f;frame(true);assert(!meter.resisting && !gate);
 p.energy=100;frame(true);assert(!meter.resisting);
 frame(false);frame(true);assert(meter.resisting);
 frame(false);config["ResistStaminaCost"].value=0;
 p.energy=90;frame(true);assert(meter.resisting && p.energy==90);
 config["ResistStaminaCost"].value=2.5f;config["ResistKey"].value=34;
 resetTransient();keys[34]=true;meter.level=25;stepMeter(&p,.1f,false);
 assert(meter.resisting && meter.releaseRequired==-1);
 resetTransient();
 puts("PASS five-second F hold, missed/early events, small debits, menu, performance, shock, exhaustion and release");
}
void testShock(){
 RE::Actor p;
 RE::Entry worn;RE::TESObjectARMO armor;RE::Tagged base;
 RE::Effect effect{&base};RE::Enchantment enchant{{&effect}};
 armor.formEnchanting=&enchant;p.inventory[&armor]={1,&worn};
 meter={};meter.level=60;meter.resisting=true;keys[34]=true;
 events.clear();meter.edgeTime=1;meter.resistTime=9;meter.interactSensitivity[0]=.2f;flashes=0;
 NotifyPlayerShock(nullptr,false);stepMeter(&p,0,false);
 assert(events.back()==Event("BSS_Shocked","punish",-20.f));
 near(meter.level,40);near(meter.edgeTime,0);near(meter.interactSensitivity[0],.2f);
 near(meter.resistTime,9);assert(!meter.resisting && !keys[34] && flashes==1);
 NotifyPlayerShock(nullptr,true);stepMeter(&p,0,false);near(meter.level,40);assert(flashes==1);
 meter.arousal=100;NotifyPlayerShock(nullptr,false);stepMeter(&p,2,false);near(meter.level,20);
 meter.shockCooldown=0;meter.level=70;
 NotifyPlayerShock(nullptr,true);NotifyPlayerShock(nullptr,false);stepMeter(&p,0,false);near(meter.level,30);
 meter.electroStim=1001;base.tags.insert(1001);
 for(bool strong : {false,true}){
     meter.level=20;meter.shockCooldown=0;NotifyPlayerShock(nullptr,strong);stepMeter(&p,0,false);
     near(meter.level,20+(strong?15.f:10.f)*1.2f);
     assert(events.back()==Event("BSS_Shocked","electrostim",(strong?15.f:10.f)*1.2f));
 }
 meter.level=100;meter.shockOnFull=1002;base.tags.insert(1002);
 meter.edgeOnly=1003;armor.tags.insert(1003);
 events.clear();stepMeter(&p,0,false);near(meter.level,50);near(meter.shockCooldown,2);
 assert((events==std::vector<Event>{{"BSS_Shocked","full",-50.f},{"BSS_Internal","shock",0.f}}));
 assert(!meter.performance);near(meter.resistTime,9);near(meter.interactSensitivity[0],.2f);
 NotifyPlayerShock(nullptr,true);stepMeter(&p,0,false);near(meter.level,50);
 meter.denial=true;meter.level=100;stepMeter(&p,0,false);near(meter.edgeTime,1.5f);
 meter.denial=false;meter.edgeTime=0;meter.orgasmDeferred=true;meter.deferFlashed=true;
 for(bool stim : {false,true}){
     meter.electroStim=stim?1001:0;meter.shockCooldown=0;
     NotifyPlayerShock(nullptr,true);stepMeter(&p,0,false);near(meter.level,100);
 }
 resetTransient();
}
void testRates(){
 const auto defaults=config;
 const auto originalIni=ini;
 RE::Actor p;
 resetTransient();
 assert(GetPlayerArousal(nullptr)==50 && !GetVibrationGainPerSecond(nullptr,5));
 for(float value : {-1.f,101.f,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()}){
   SetCachedArousal(nullptr,value);
   assert(GetPlayerArousal(nullptr)==50);
 }
 int n=0;
 for(bool custom : {false,true})
 for(float arousal : {0.f,50.f,100.f})
 for(float weight : {0.f,.25f,.7f,1.75f})
 for(float bonus : {0.f,.2f})
 for(float fatigue : {0.f,30.f,300.f})
 for(int strength=1;strength<=5;++strength){
   resetTransient();events.clear();p.energy=100;
   config=defaults;ini=originalIni;
   if(custom){
     ini.arousalBaseFactor=.27f;ini.arousalScaleFactor=.013f;
     config["IncreaseBaseSpeed"].value=1.6f;
     config["ResistBaseSpeed"].value=11.f;
     config["ResistHalfLifeSeconds"].value=15.f;
     config["ResistEfficiencyMin"].value=.45f;
   }
   SetCachedArousal(nullptr,arousal);
   meter.keywordsReady=true;meter.vibratorMult=weight;meter.fallbackMult=1.f;
   meter.resistTime=fatigue;meter.interactSensitivity[1]=bonus;
   meter.level=45.f;meter.channels["other"]=2.5f;
   const auto channels=meter.channels;
   const auto held=keys;
   // Independent v1.1.0 expectations, including the old multiplication order.
   const float expected=setting("IncreaseBaseSpeed")*((custom?.27f:.6f)+(custom?.013f:.004f)*arousal)*(strength*weight)*(1.f+bonus);
   const double h=custom?15:30, low=custom?.45:.8;
   const double reduction=setting("ResistBaseSpeed")*(low+(1-low)*h*h/(h*h+fatigue*fatigue));
   assert(GetPlayerArousal(nullptr)==arousal);
   for(int invalid : {-1,0,6,999}) assert(GetVibrationGainPerSecond(nullptr,invalid)==0);
   const float rate=GetVibrationGainPerSecond(nullptr,strength);
   const float resistRateNow=GetResistReductionPerSecond(nullptr);
   near(rate,expected);near(resistRateNow,float(reduction));
   assert(!meter.vibStrength && !meter.resisting && meter.resistTime==fatigue && keys==held);
   assert(events.empty() && meter.level==45 && meter.channels==channels && meter.interactSensitivity[1]==bonus);
   assert(p.energy==100 && !meter.resistCharge.seconds && !meter.resistCharge.charged);
   meter.vibStrength=strength;
   stepMeter(&p,.1f,false);near(meter.level,45.f+.1f*(rate+2.5f));
   keys[34]=true;
   const float previousLevel=meter.level;
   stepMeter(&p,.1f,false);near(meter.level,previousLevel+(rate+2.5f)*.1f-float(.1f*reduction));
   near(float(meter.resistCharge.suppressed),.1f*resistRateNow);
   ++n;
 }
 config=defaults;ini=originalIni;resetTransient();
 meter.fallbackMult=.7f;
 config["OrgasmEnabled"].value=0;
 SetCachedArousal(nullptr,0);
 assert(!GetPlayerArousal(nullptr) && !GetVibrationGainPerSecond(nullptr,3) && !GetResistReductionPerSecond(nullptr));
 config["OrgasmEnabled"].value=1;
 near(GetVibrationGainPerSecond(nullptr,3),1.008f);near(GetResistReductionPerSecond(nullptr),6.5f);
 meter.level=40;meter.vibStrength=3;ini.arousalBaseFactor=0;ini.arousalScaleFactor=0;
 stepMeter(&p,.1f,false);near(meter.level,40); // Zero coefficient is not an idle device.
 SKSE::SerializationInterface sample;
 save(&sample);load(&sample);
 assert(GetPlayerArousal(nullptr)==50 && !GetVibrationGainPerSecond(nullptr,1));
 SetCachedArousal(nullptr,100);MeterReady(nullptr);assert(GetPlayerArousal(nullptr)==100);
 resetTransient();ini=originalIni;
 printf("PASS %d forecast/tick pairs, invalid strengths, cache reload, disabled module, external rate and read-only queries\n",n);
}
int main(){
 testRates();
 near(meter.arousal,50);
 {
  RE::Actor player;
  RE::UI menus;
  RE::UI::active=&menus;
  // The alias reserves a negative ID for both Cut and Struggle.
  action={}; gate=false; meter={};
  assert(Reserve(nullptr,-9) && !Reserve(nullptr,-10) && !Reserve(nullptr,12));
  StartEffort(nullptr,-10,1,1); assert(action.mode==0 && Result(nullptr,-10)==-1);
  StartEffort(nullptr,-9,1,0);
  stepAction(&player,.25f); near(player.energy,97.5f);
  cancel=true; stepAction(&player,.1f);
  assert(Result(nullptr,-9)==0 && !gate); near(player.energy,97.5f);
  action={}; assert(Reserve(nullptr,-10) && !cancel);
  player.energy=10; StartEffort(nullptr,-10,1,0);
  stepAction(&player,1.1f); assert(Result(nullptr,-10)==0 && gate); near(player.energy,0);
  action={}; gate=false; assert(Reserve(nullptr,-11));
  player.energy=100; StartEffort(nullptr,-11,1,2);
  stepAction(&player,.1f); assert(Result(nullptr,-11)==-2);
  stepAction(&player,.1f); assert(Result(nullptr,-11)==1 && !gate); near(player.energy,98);
  player.energy=100;
  puts("PASS shared negative-ID struggle: exclusion, cancellation, exhaustion and success");
  action={}; action.id=-17;
  assert(!PickSearch(nullptr,17,12) && !PickSearch(nullptr,-18,12));
  assert(!PickSearch(nullptr,-17,0) && !PickSearch(nullptr,-17,121));
  assert(!PickSearch(nullptr,-17,std::numeric_limits<float>::quiet_NaN()));
  assert(PickSearch(nullptr,-17,12) && !PickSearch(nullptr,-17,12));
  assert(PickBudget(nullptr,100)==60 && PickBudget(nullptr,1)==0);
  // Both admission and actual menu billing must use the same non-default divisor.
  const auto search=action;
  for(float divisor : {1.f,3.f,6.f,12.f,30.f}){
    ini.lockpickStaminaDivisor=divisor;
    action=search; player.energy=100;
    const int seconds=PickBudget(nullptr,player.energy);
    assert(seconds==int(10*divisor));
    action.mode=4; action.pick=45; action.duration=float(seconds);
    menus.menus.insert("Lockpicking Menu");
    stepPick(&player,&menus,.01f);
    stepPick(&player,&menus,seconds/2.f);
    near(player.energy,50); near(action.pickSpent,50);
    assert(action.result==-2 && !gate);
    menus.menus.clear();
  }
  player.energy=100; action=search; ini.lockpickStaminaDivisor=6;
  puts("PASS matching pick budget and drain for divisors 1, 3, 6, 12 and 30");
  stepAction(&player,11.75f); assert(action.result==-2);
  stepAction(&player,.25f); assert(action.result==1);
  near(player.energy,100);
  action.mode=4; action.pick=45;
  assert(!IsOurPickMenu(nullptr,-17,45));
  menus.menus.insert("Lockpicking Menu");
  assert(IsOurPickMenu(nullptr,-17,45));
  assert(!IsOurPickMenu(nullptr,-18,45) && !IsOurPickMenu(nullptr,-17,46));
  RE::TESObjectREFR foreign;
  RE::LockpickingMenu::target=&foreign; assert(!IsOurPickMenu(nullptr,-17,45));
  RE::LockpickingMenu::target=&RE::ref;
  RE::UI::active=nullptr; action={};
  puts("PASS wearable reservation, search, cost, divisor, owned menu and foreign reference");
 }
 for(float sample : {0.f, 37.25f, 50.f, 100.f}){
  SetCachedArousal(nullptr,sample); near(meter.arousal,sample);
 }
 for(float sample : {-2.f,-1.f,101.f,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()}){
  SetCachedArousal(nullptr,sample); assert(meter.arousal==50.f);
 }
 SetCachedArousal(nullptr,0); near(meter.arousal,0);
 {
  using namespace std::chrono_literals;
  auto t = Clock::time_point{} + 10s;
  meter.level = hudState.observedLevel = 45.f;
  assert(!wantsMeter(true,t));
  meter.level += .001f;
  assert(wantsMeter(true,t));
  assert(wantsMeter(true,t+2999ms));
  meter.level = 0;
  assert(wantsMeter(true,t+2999ms));
  assert(wantsMeter(true,t+5998ms));
  assert(!wantsMeter(true,t+5999ms));
  config["MeterDisplayMode"].value=1;
  assert(wantsMeter(true,t+6s) && !wantsMeter(false,t+6s));
  config["MeterDisplayMode"].value=0;
  meter.level=100;
  assert(!wantsMeter(true,t+7s));
  config["MeterDisplayMode"].value=2;
  assert(!wantsMeter(true,t+8s));
  meter={};
  resetHudTransient();
 }
 testPulse();testPlaytime();testResistKey();testShock();
 RE::Actor p;RE::UI ui;
 for(float sample : {0.f, 50.f, 100.f}){
  meter={};SetCachedArousal(nullptr,sample);meter.vibStrength=1;meter.fallbackMult=1;
  stepMeter(&p,1,false);near(meter.level,.8f*(.6f+.004f*sample));
  meter.vibStrength=0;meter.level=sample*.4f+1;
  stepMeter(&p,1,false);near(meter.level,sample*.4f);
 }
 meter={};meter.sexScene=true;meter.level=100;
 stepMeter(&p,1,false);near(meter.level,0);assert(!meter.performance);
 meter={};
 near(efficiency(),1);meter.resistTime=30;near(efficiency(),.9f);meter.resistTime=0;
 meter.level=100;near(multiplier(),.5);meter.performance=true;meter.level=0;near(multiplier(),.5);
 config["OrgasmEnabled"].value=0;near(multiplier(),1);meter.level=85;stepMeter(&p,1,false);near(meter.level,85);
 config["OrgasmEnabled"].value=1;meter={};meter.arousal=100;meter.vibStrength=2;meter.fallbackMult=1;meter.channels["a"]=1;meter.channels["b"]=3;
 stepMeter(&p,1,false);near(meter.level,5.6f);stepMeter(&p,1,true);near(meter.level,5.6f);
 meter.channels.clear();meter.vibStrength=0;meter.level=41;stepMeter(&p,1,false);near(meter.level,40);
 keys[34]=true;stepMeter(&p,1,false);near(meter.level,33.5f);near(meter.resistTime,1);near(p.energy,97.5f);
 p.energy=1;stepMeter(&p,1,false);near(p.energy,0);assert(!meter.resisting&&!gate&&!keys[34]);
 meter.edgeTime=1.5;stepMeter(&p,.75,false);near(meter.level,90);stepMeter(&p,.75,false);near(meter.level,80);
 meter={};meter.arousal=100;meter.vibStrength=5;
 std::vector<int> ids(KeywordCount);
 for(size_t i=0;i<ids.size();++i)ids[i]=static_cast<int>(i)+1;
 SetDeviceKeywords(nullptr,ids);
 RE::Entry worn;RE::TESObjectARMO plug,ring,nipples,anal,blindfold,gag;
 auto equip=[&](RE::TESObjectARMO &item,DeviceKeyword slot){
     item.tags.insert(ids[slot]);p.inventory[&item]={1,&worn};
 };
 equip(plug,PlugVaginal);plug.tags.insert(ids[InflatablePlugVaginal]);
 equip(ring,PiercingsVaginal);refreshEquipmentStats(&p);
 near(meter.vibratorMult,0);near(gearSensitivity(0),.04f);
 stepMeter(&p,1,false);near(meter.level,0);
 plug.tags.erase(ids[InflatablePlugVaginal]);plug.tags.insert(ids[Vibrating]);
 RE::Tagged effect;effect.tags.insert(ids[ChaosPlug]);
 RE::Effect enchantEffect{&effect};RE::Enchantment enchant{{&enchantEffect}};
 ring.formEnchanting=&enchant;equip(nipples,PiercingsNipple);nipples.formEnchanting=&enchant;
 equip(anal,PlugAnal);anal.tags.insert(ids[VibratingRandom]);
 equip(blindfold,Blindfold);equip(gag,Gag);
 RE::TESObjectARMO duplicate=plug;equip(duplicate,PlugVaginal);
 meter.nextScan={};refreshEquipmentStats(&p);near(meter.vibratorMult,1.75f);
 near(sensitivity(),1.45f);stepMeter(&p,1,false);near(meter.level,10.15f);
 meter.vibStrength=3;meter.level=50;p.energy=100;keys[34]=true;
 stepMeter(&p,1,false);near(meter.level,49.59f);
 meter.resistTime=10000;meter.level=50;stepMeter(&p,1,false);near(meter.level,50.89f);keys[34]=false;
 for(int i=0;i<6;++i){AddZoneSensitivity(nullptr,i,1);near(zoneSensitivity(i),defaultZoneCaps[i]);}
 near(zoneSensitivity(-1),0);near(zoneSensitivity(6),0);near(sensitivity(),2);
 for(bool timeout : {false,true})for(bool denial : {false,true}){
     meter={};meter.level=99;meter.denial=denial;meter.channels["test"]=2;
     AddZoneSensitivity(nullptr,3,.02f);SetOrgasmDeferred(nullptr,true);flashes=0;
     stepMeter(&p,1,false);near(meter.level,100);assert(!meter.performance && flashes==1);
     stepMeter(&p,13,false);assert(!meter.performance && flashes==1);
     for(int i=0;i<200;++i)stepMeter(&p,.1f,true);
     near(meter.deferElapsed,14);near(meter.level,100);near(meter.edgeTime,0);
     assert(meter.orgasmDeferred && !meter.performance && flashes==1);
     if(!timeout)SetOrgasmDeferred(nullptr,false);
     stepMeter(&p,1,false);assert(!meter.orgasmDeferred);
     if(denial){
         assert(meter.edgeTime>0 && !meter.performance);near(zoneSensitivity(3),.02f);
         stepMeter(&p,1.5f,false);near(meter.level,80);
     }else{
         assert(meter.performance);near(meter.level,0);near(zoneSensitivity(3),0);
         // UD-aligned chain orgasm: during performance anim, resist is blocked but meter still builds & triggers chained orgasms!
         meter.channels.clear();meter.channels["chain"]=60;keys[34]=true;p.energy=100;
         stepMeter(&p,1,false);assert(!meter.resisting);near(meter.level,60);near(p.energy,100);
         stepMeter(&p,1,false);assert(meter.performance);near(meter.level,0);
         keys[34]=false;meter.channels.clear();
     }
 }
 for(bool reset : {false,true}){
     meter={};meter.level=60;meter.resistTime=5;AddZoneSensitivity(nullptr,1,.03f);
     ResetOrgasmMeter(nullptr,reset);near(meter.level,0);near(zoneSensitivity(1),0);
     near(meter.resistTime,reset?0.f:5.f);
 }
 // External orgasm (SexLab / DD) emits unified BSS_Orgasm once with 2s deduplication
 meter={};meter.level=65;meter.resistTime=12;AddZoneSensitivity(nullptr,2,.04f);bssOrgasmSends=0;
 NotifyExternalOrgasm(nullptr,"sexlab");
 near(meter.level,0);near(meter.resistTime,0);near(zoneSensitivity(2),0);assert(bssOrgasmSends==1);
 meter.level=12;NotifyExternalOrgasm(nullptr,"sexlab");assert(bssOrgasmSends==1);near(meter.level,12);
 meter.lastExternalOrgasm=Clock::now()-std::chrono::milliseconds(2500);
 NotifyExternalOrgasm(nullptr,"device");assert(bssOrgasmSends==2);
 for(bool first:{true,false}){
    meter={};bssOrgasmSends=0;
    SceneOrgasm(nullptr,3,first);SceneOrgasm(nullptr,3,first);
    assert(events.back()==Event("BSS_Orgasm","sexlab",0.f));
    meter.level=31;meter.resistTime=4;meter.interactSensitivity[1]=.07f;
    SceneOrgasm(nullptr,3,!first);SceneOrgasm(nullptr,3,!first);
    assert(meter.unmatched.empty() && bssOrgasmSends==2);near(meter.level,31);
    near(meter.resistTime,4);near(zoneSensitivity(1),.07f);
    SceneOrgasm(nullptr,2,true);SceneOrgasm(nullptr,3,false);assert(bssOrgasmSends==4);
    meter.unmatched[0].received-=std::chrono::seconds(2);
    SceneOrgasm(nullptr,2,false);assert(bssOrgasmSends==5);
    ExpectDeviceEcho(nullptr);DeviceOrgasm(nullptr,false);assert(bssOrgasmSends==6);
    assert(events.back()==Event("BSS_Orgasm","device",0.f));
    meter.level=23;DeviceOrgasm(nullptr,true);near(meter.level,23);assert(bssOrgasmSends==6);
    DeviceOrgasm(nullptr,true);DeviceOrgasm(nullptr,true);assert(bssOrgasmSends==8);near(meter.level,0);
    ExpectDeviceEcho(nullptr);meter.expectedEcho-=std::chrono::seconds(2);
    DeviceOrgasm(nullptr,true);assert(bssOrgasmSends==9);
    config["OrgasmEnabled"].value=0;meter.level=18;
    SceneOrgasm(nullptr,5,true);DeviceOrgasm(nullptr,false);near(meter.level,18);assert(bssOrgasmSends==9);
    config["OrgasmEnabled"].value=1;
 }
 puts("PASS external event pairing, successive player requests, DD echo and disabled module");
 meter={};p.energy=100;action.id=1;action.mode=3;action.duration=10;action.cost=10;
 stepAction(&p,5);near(p.energy,100);cancel=true;stepAction(&p,1);assert(action.result==0&&!gate);near(p.energy,100);
 // DM-5: Cancelling active struggle preserves remaining stamina and does NOT activate recovery gate
 action={};action.id=11;action.mode=1;action.cost=10;action.chance=0;p.energy=100;cancel=false;gate=false;
 stepAction(&p,.5f);near(p.energy,95);cancel=true;stepAction(&p,.1f);assert(action.result==0&&!gate);near(p.energy,95);
 p.energy=100;
 action={};action.id=2;action.mode=2;action.duration=10;action.cost=10;cancel=false;
 for(int i=0;i<1001&&action.result==-2;i++)stepAction(&p,.01f);
 assert(action.result==1&&!gate);near(p.energy,0);
 // A key finishes only on the full duration, never on cancel or exhaustion.
 action={};action.id=-5;action.mode=2;action.duration=10;action.cost=10;p.energy=99;
 stepAction(&p,10);assert(action.result==0&&gate);near(p.energy,0);
 action={};action.id=-6;action.mode=2;action.duration=10;action.cost=10;p.energy=100;gate=false;
 stepAction(&p,3);cancel=true;stepAction(&p,.1f);assert(action.result==0&&!gate);near(p.energy,70);cancel=false;
 puts("PASS key exact stamina, exhaustion and manual cancellation");
 action={};action.id=3;action.mode=1;action.cost=10;action.chance=0;p.energy=1;
 stepAction(&p,.2f);assert(action.result==0&&gate);near(p.energy,0);
 action={};action.id=4;action.mode=1;action.cost=10;action.chance=3;p.energy=100;gate=false;
 stepAction(&p,.1f);assert(action.result==-2);stepAction(&p,.1f);assert(action.result==1);near(p.energy,98);
 action={};action.id=5;action.mode=4;action.pick=1;action.duration=1;action.cost=12;
 ui.menus.insert("Lockpicking Menu");
 assert(!observePickExit(&ui,true,1)); // opening, not yet owned
 stepPick(&p,&ui,.1f);near(p.energy,98);
 assert(!observePickExit(&ui,true,30) && !observePickExit(&ui,true,32));
 ui.menus.insert("Console");assert(!observePickExit(&ui,true,1));ui.menus.erase("Console");
 assert(observePickExit(&ui,true,1));
 action.exitAt-=std::chrono::seconds(1);stepPick(&p,&ui,0);assert(!action.exitRequested);
 stepPick(&p,&ui,.075f);near(p.energy,97.85f);near(action.pickSpent,.15f);near(action.pickStart,98);ui.menus.insert("Console");stepPick(&p,&ui,.1f);near(p.energy,97.85f);
 ui.menus.erase("Console");RE::ref.locked=false;stepPick(&p,&ui,.1f);assert(action.result==1&&!gate);near(p.energy,97.85f);
 RE::ref.locked=true;action.result=-2;action.elapsed=.99f;stepPick(&p,&ui,.1f);assert(action.result==0&&gate);near(p.energy,0);
 gate=false;action.result=-2;action.elapsed=0;p.energy=65;closeCount=0;
 RE::LockpickingMenu::target=nullptr;
 for(int i=0;i<10;++i)stepPick(&p,&ui,.1f);
 assert(action.result==-2 && !closeCount); near(p.energy,65);
 RE::TESObjectREFR other;RE::LockpickingMenu::target=&other;
 stepPick(&p,&ui,.1f);assert(action.result==-2 && !closeCount);
 RE::LockpickingMenu::target=&RE::ref;
 ui.menus.clear();stepPick(&p,&ui,.1f);assert(action.result==-2&&!gate);near(p.energy,65);
 ui.menus.insert("Lockpicking Menu");stepPick(&p,&ui,.1f);near(p.energy,64.8f);
 // The vanilla menu owns cancellation. A stale effort key cannot close it.
 cancel=true;stepPick(&p,&ui,.1f);assert(action.result==-2&&!gate&&!closeCount);near(p.energy,64.6f);
 cancel=false;assert(observePickExit(&ui,true,1));ui.menus.clear();
 action.exitAt-=std::chrono::seconds(1);
 for(int i=0;i<6;++i)stepPick(&p,&ui,.1f);
 assert(action.result==-1&&!gate&&!closeCount);near(p.energy,64.6f);
 assert(!resumeAfterBreak(5,1,2,0)); // last pick consumed
 assert(!resumeAfterBreak(5,1,2,2)); // ordinary close
 assert(!resumeAfterBreak(4,1,3,2) && !resumeAfterBreak(5,2,3,2));
 assert(action.exitRequested && !resumeAfterBreak(5,1,3,2));action.exitRequested=false;
 const float spent=action.elapsed;
 assert(resumeAfterBreak(5,1,3,2));near(action.elapsed,spent);near(action.duration,1);
 assert(action.result==-2 && !action.opened && !gate);near(p.energy,64.6f);
 ui.menus.insert("Lockpicking Menu");stepPick(&p,&ui,.1f);stepPick(&p,&ui,.1f);
 near(action.elapsed,spent+.1f);near(p.energy,64.4f);near(action.pickLast,64.4f);
 assert(resumeAfterBreak(5,1,2,1));near(action.elapsed,spent+.1f);
 ui.GetMenu<RE::LockpickingMenu>()->numBrokenPicks=1;
 stepPick(&p,&ui,.1f);assert(action.brokenPicks==1);
 assert(!resumeAfterBreak(5,1,1,1)); // last pick, inventory update still pending
 action.exitRequested=true;assert(!resumeAfterBreak(5,1,2,2));action.exitRequested=false;
 assert(resumeAfterBreak(5,1,2,2)); // break observed before inventory update
 assert(!action.brokenPicks && !resumeAfterBreak(5,1,2,2));
 action.result=1;assert(!resumeAfterBreak(5,1,2,1));
 action.result=0;assert(!resumeAfterBreak(5,1,2,1));
 action.result=-2;action.elapsed=action.duration;assert(!resumeAfterBreak(5,1,2,1));
 // Repeat the reported 8 -> 7 -> 6 sequence without resetting the budget.
 action={};action.id=6;action.mode=4;action.pick=1;action.duration=53;action.cost=10;
 auto &pins=*ui.GetMenu<RE::LockpickingMenu>();pins={};p.energy=90;
 pins.sweetSpotAngle=-.43f;pins.partialPickAngle=.12f;
 for(int tools=8;tools>=7;--tools){
   stepPick(&p,&ui,.01f);
   near(pins.sweetSpotAngle,tools==8?-.43f:.8f);
   assert(!observePickExit(&ui,true,30) && !observePickExit(&ui,true,32));
   for(int i=0;i<(tools==8?762:519);++i)stepPick(&p,&ui,.01f);
   ui.menus.clear();stepPick(&p,&ui,.1f);
   assert(resumeAfterBreak(6,1,tools,tools-1));ui.menus.insert("Lockpicking Menu");
   pins.sweetSpotAngle=.8f;pins.partialPickAngle=.04f;
   RE::LockpickingMenu::target=&other;stepPick(&p,&ui,.01f);near(pins.sweetSpotAngle,.8f);
   RE::LockpickingMenu::target=&RE::ref;
   near(action.pickSpent,(tools==8?7.62f:12.81f)*10/6);near(p.energy,90-action.pickSpent);
 }
 stepPick(&p,&ui,.01f);near(pins.sweetSpotAngle,.8f);near(pins.partialPickAngle,.04f);
 assert(action.retries==2);
 RE::ref.locked=false;stepPick(&p,&ui,.01f);
 assert(action.result==1);near(action.elapsed,12.81f);near(action.pickStart,90);near(action.pickLast,p.energy);
 // A fresh action gets its own solution. Vanilla breaks need no close or write.
 RE::ref.locked=true;action={};action.id=7;action.mode=4;action.pick=1;action.duration=53;action.cost=10;
 pins.sweetSpotAngle=.25f;closeCount=0;stepPick(&p,&ui,.01f);
 for(unsigned i=1;i<=6;++i){pins.numBrokenPicks=i;stepPick(&p,&ui,.1f);}
 assert(action.brokenPicks==6 && action.result==-2 && !closeCount && !action.retries);
 near(pins.sweetSpotAngle,.25f);near(action.elapsed,.6f);
 SKSE::SerializationInterface cosave;meter.level=48.5;meter.resistTime=30;meter.vibStrength=2;meter.fallbackMult=1;meter.resisting=true;gate=true;
 meter.interactSensitivity=defaultZoneCaps;meter.orgasmDeferred=true;
 save(&cosave);assert(cosave.version==2 && cosave.bytes.size()==33);gate=false;
 ExpectDeviceEcho(nullptr);SceneOrgasm(nullptr,5,true);load(&cosave);
 assert(meter.awaitingContext && meter.unmatched.empty() && meter.expectedEcho==Clock::time_point{});
 MeterReady(nullptr);assert(!meter.awaitingContext);
 near(meter.level,48.5f);near(meter.resistTime,30);assert(gate&&!meter.resisting&&meter.vibStrength==0&&!action.id);
 assert(meter.interactSensitivity==defaultZoneCaps && !meter.orgasmDeferred);
 auto legacy=cosave;legacy.version=1;legacy.bytes.resize(9);legacy.delivered=false;legacy.at=0;
 load(&legacy);near(meter.level,48.5f);near(meter.resistTime,30);assert(gate);near(sensitivity(),1);
 auto corrupt=cosave;float nan=std::numeric_limits<float>::quiet_NaN();
 memcpy(corrupt.bytes.data()+9,&nan,4);corrupt.delivered=false;corrupt.at=0;
 load(&corrupt);near(meter.level,0);near(sensitivity(),1);assert(!gate);
 cosave.delivered=false;cosave.at=0;cosave.bytes.pop_back();load(&cosave);near(meter.level,0);assert(!gate);
 puts("Offline state transitions and co-save round trip passed.");
}
'''
with tempfile.TemporaryDirectory() as work:
    directory = Path(work)
    (directory/'states.cpp').write_text(fixture+'\n'+'\n'.join(map(function,functions))+'\n'+cases)
    subprocess.run(['cl','/nologo','/EHsc','/std:c++20',f'/I{root / "native"}','states.cpp'],cwd=work,check=True)
    subprocess.run([str(directory/'states.exe')],cwd=work,check=True)


