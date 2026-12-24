#pragma once
#include "Units.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <locale>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace Compass::Laboratory {
// These are explicitly theoretical comparisons. Actual gameplay evidence
// comes only from an admitted isolated owner and its fixed-step observations.
struct JumpPreview {double HeightM=0.,AirTimeS=0.,WeightN=0.,HorizontalAcceleration=0.;};
inline std::optional<JumpPreview> Jump(double speed,double gravity,double mass,double horizontalForce){
    if(!std::isfinite(speed)||!std::isfinite(gravity)||!std::isfinite(mass)||!std::isfinite(horizontalForce)||speed<0.||gravity<=0.||mass<=0.)return {};
    JumpPreview r{speed*speed/(2.*gravity),2.*speed/gravity,mass*gravity,horizontalForce/mass};
    if(!std::isfinite(r.HeightM)||!std::isfinite(r.AirTimeS)||!std::isfinite(r.WeightN)||!std::isfinite(r.HorizontalAcceleration))return {};
    return r;
}
struct WingPreview {double StallMs=0.,LiftN=0.;};
inline std::optional<WingPreview> Wing(double mass,double gravity,double density,double area,double clmax,double speed,double cl){
    if(!std::isfinite(mass)||!std::isfinite(gravity)||!std::isfinite(density)||!std::isfinite(area)||!std::isfinite(clmax)||!std::isfinite(speed)||!std::isfinite(cl)||mass<=0.||gravity<=0.||density<=0.||area<=0.||clmax<=0.||speed<0.||std::abs(cl)>clmax)return {};
    WingPreview w{std::sqrt(2.*mass*gravity/(density*area*clmax)),.5*density*speed*speed*area*cl};
    if(!std::isfinite(w.StallMs)||!std::isfinite(w.LiftN))return {};
    return w;
}
struct MotorPreview {double InputW=0.,ShaftW=0.,UnaccountedW=0.;std::optional<double> Efficiency;};
inline std::optional<MotorPreview> Motor(double volts,double amps,double torque,double rpm){
    for(double v:{volts,amps,torque,rpm})if(!std::isfinite(v))return {};
    // This is only a steady motoring comparison, not a regenerative or
    // transient network model. Signed source/returned energy needs the owner.
    if(volts<0.||amps<0.||torque<0.||rpm<0.)return {};
    const double input=volts*amps,output=torque*rpm*(Units::Pi/30.);
    if(!std::isfinite(input)||!std::isfinite(output)||output>input+1.e-9)return {};
    return MotorPreview{input,output,input-output,input>0.?std::optional<double>(output/input):std::nullopt};
}
struct HydraulicPreview {double AvailableW=0.,DisplacedM3=0.,ShaftW=0.,RemainingW=0.;};
inline std::optional<HydraulicPreview> Hydraulic(double density,double gravity,double head,double flow,double seconds,double shaftW){
    for(double v:{density,gravity,head,flow,seconds,shaftW})if(!std::isfinite(v))return {};
    if(density<=0.||gravity<=0.||head<0.||flow<0.||seconds<0.||shaftW<0.)return {};
    const double available=density*gravity*head*flow,displaced=flow*seconds;
    if(!std::isfinite(available)||!std::isfinite(displaced)||shaftW>available+1.e-9)return {};
    // Analytic upper bound only; no water is debited and no port may be claimed.
    return HydraulicPreview{available,displaced,shaftW,available-shaftW};
}

enum class Fixture : std::uint8_t { JumpAndGearbox,KestrelRidge,MotorTransmission,ReservoirWheel };
enum class Channel : std::uint8_t { Time,DisplacementX,DisplacementY,DisplacementZ,VelocityX,VelocityY,VelocityZ,ForceX,ForceY,ForceZ,AngularSpeed,Torque,Energy,Power,Heat,Airspeed,Lift,Drag,Stall,Altitude,Voltage,Current,Flow,Storage,Head,Count };
enum class Unit : std::uint8_t { Seconds,Metres,MetresPerSecond,Newtons,RadiansPerSecond,NewtonMetres,Joules,Watts,Boolean,Volts,Amperes,CubicMetresPerSecond,CubicMetres };
constexpr Unit CanonicalUnit(Channel key){
    switch(key){case Channel::Time:return Unit::Seconds;case Channel::DisplacementX:case Channel::DisplacementY:case Channel::DisplacementZ:case Channel::Altitude:case Channel::Head:return Unit::Metres;
    case Channel::VelocityX:case Channel::VelocityY:case Channel::VelocityZ:case Channel::Airspeed:return Unit::MetresPerSecond;
    case Channel::ForceX:case Channel::ForceY:case Channel::ForceZ:case Channel::Lift:case Channel::Drag:return Unit::Newtons;
    case Channel::AngularSpeed:return Unit::RadiansPerSecond;case Channel::Torque:return Unit::NewtonMetres;
    case Channel::Energy:case Channel::Heat:return Unit::Joules;case Channel::Power:return Unit::Watts;case Channel::Stall:return Unit::Boolean;
    case Channel::Voltage:return Unit::Volts;case Channel::Current:return Unit::Amperes;case Channel::Flow:return Unit::CubicMetresPerSecond;case Channel::Storage:return Unit::CubicMetres;default:return Unit::Seconds;}
}
inline const char* Name(Channel c){constexpr const char* names[]={"time","displacement_x","displacement_y","displacement_z","velocity_x","velocity_y","velocity_z","force_x","force_y","force_z","angular_speed","torque","energy","power","heat","airspeed","lift","drag","stall","altitude","voltage","current","flow","storage","head"};auto i=static_cast<unsigned>(c);return i<static_cast<unsigned>(Channel::Count)?names[i]:"invalid";}
inline const char* Symbol(Unit u){constexpr const char* units[]={"s","m","m/s","N","rad/s","N*m","J","W","bool","V","A","m^3/s","m^3"};auto n=static_cast<unsigned>(u);return n<std::size(units)?units[n]:"invalid";}
enum class Validity : std::uint8_t { Measured, Missing, Clamped, Invalid };
enum class Event : std::uint8_t { None, Baseline, RulesChanged, Discontinuity, Reset, Limit };
struct Observation {Channel Key=Channel::Time;Unit Units=Unit::Seconds;std::optional<double> Value;Validity State=Validity::Missing;};
struct Sample {std::uint64_t Tick=0,Revision=0;double Elapsed=0.;Observation Reading;Event Marker=Event::None;};
struct Checkpoint {
    std::uint64_t World=0,Terrain=0,Stock=0,Equipment=0,Rules=0,Chronicle=0;
    bool Valid()const{return World&&Terrain&&Stock&&Equipment&&Rules&&Chronicle;}
    bool operator==(const Checkpoint&)const=default;
};
struct Identity {
    std::uint64_t Run=0,Experiment=0,SeparateStorage=0,Build=0,SeedAlias=0,PresetRevision=0,Solver=0;
    Fixture Kind=Fixture::JumpAndGearbox;
    bool Valid()const{return Run&&Experiment&&SeparateStorage&&Build&&SeedAlias&&PresetRevision&&Solver&&static_cast<unsigned>(Kind)<=static_cast<unsigned>(Fixture::ReservoirWheel);}
};
struct Admission {Identity Id;Checkpoint Parent;std::uint64_t ParentStorage=0,AvailableBytes=0,RequiredBytes=0;bool IndependentOwner=false,ParentReadOnly=false,SeparateWritableStorage=false,NoInheritedCredentials=false,NoSharedRewards=false;};
// Native integration must implement this through the existing world/save and
// simulation owners. No new copy mechanism, filesystem writes or solver
// ownership is invented by Compass. Tests use a labeled synthetic owner.
class Owner {
public:
    virtual ~Owner()=default;
    virtual bool Prepare(const Admission& request)=0;
    virtual bool SourceMatches(const Checkpoint& checkpoint)=0;
    virtual bool Advance(std::uint64_t experiment,std::uint64_t tick,double fixedSeconds,std::uint64_t revision,std::vector<Observation>& readings)=0;
    virtual bool ApplyRules(std::uint64_t experiment,std::uint64_t expectedRevision,std::uint64_t nextRevision)=0;
    virtual bool RestoreFixture(std::uint64_t experiment,std::uint64_t expectedRevision,std::uint64_t nextRevision)=0;
    virtual bool Close(std::uint64_t experiment,bool retain)=0;
};
enum class State { Closed,Paused,Running,Blocked };
class Bench {
    static constexpr std::size_t MaxSamples=8192,MaxChannels=static_cast<std::size_t>(Channel::Count);
    Admission Request{};Owner* Domain=nullptr;State Mode=State::Closed;
    double Fixed=0.;std::uint64_t Tick=0,Revision=0;unsigned Every=1;bool Recording=false,Full=false,CloseCommitted=false;
    std::vector<Sample> Data;Event Pending=Event::None;
    static bool Valid(const Observation& r){
        if(static_cast<unsigned>(r.Key)>=MaxChannels||r.Units!=CanonicalUnit(r.Key)||static_cast<unsigned>(r.State)>static_cast<unsigned>(Validity::Invalid))return false;
        if(r.State==Validity::Missing||r.State==Validity::Invalid)return !r.Value;
        if(!r.Value||!std::isfinite(*r.Value))return false;
        if(r.Key==Channel::Stall&&*r.Value!=0.&&*r.Value!=1.)return false;
        return true;
    }
public:
    Bench()=default;Bench(const Bench&)=delete;Bench& operator=(const Bench&)=delete;
    bool Open(Owner& owner,const Admission& request,double fixedSeconds){
        if(Mode!=State::Closed||!request.Id.Valid()||!request.Parent.Valid()||!request.ParentStorage||request.Id.Experiment==request.Parent.World||request.Id.SeparateStorage==request.ParentStorage||!request.IndependentOwner||!request.ParentReadOnly||!request.SeparateWritableStorage||!request.NoInheritedCredentials||!request.NoSharedRewards||!request.RequiredBytes||request.AvailableBytes<request.RequiredBytes||!std::isfinite(fixedSeconds)||fixedSeconds<1./240.||fixedSeconds>.1)return false;
        if(!owner.SourceMatches(request.Parent)||!owner.Prepare(request))return false;
        if(!owner.SourceMatches(request.Parent)){owner.Close(request.Id.Experiment,false);return false;}
        Domain=&owner;Request=request;Fixed=fixedSeconds;Revision=request.Parent.Rules;Tick=0;Mode=State::Paused;Every=1;Recording=false;Full=false;CloseCommitted=false;Data.clear();Pending=Event::Baseline;return true;
    }
    State Status()const{return Mode;}std::uint64_t CurrentTick()const{return Tick;}std::uint64_t RulesRevision()const{return Revision;}double SimulationSeconds()const{return static_cast<double>(Tick)*Fixed;}
    const std::vector<Sample>& Samples()const{return Data;}bool CaptureFull()const{return Full;}
    bool Record(unsigned every){if(Mode==State::Closed||Mode==State::Blocked||!every||every>2400||Full)return false;Every=every;Recording=true;return true;}
    void StopRecording(){Recording=false;}
    bool Resume(){if(Mode!=State::Paused)return false;Mode=State::Running;return true;}
    bool Pause(){if(Mode!=State::Running)return false;Mode=State::Paused;return true;}
    bool Step(){if(Mode!=State::Paused)return false;return AdvanceOne();}
    unsigned Advance(unsigned steps){if(Mode!=State::Running||!steps||steps>16)return 0;unsigned done=0;while(done<steps&&AdvanceOne())++done;return done;}
    bool ChangeRules(std::uint64_t expected,std::uint64_t next,bool validated){
        if(Mode!=State::Paused||!validated||expected!=Revision||next<=expected||!Domain->ApplyRules(Request.Id.Experiment,expected,next))return false;
        Revision=next;Pending=Event::RulesChanged;return true;
    }
    bool ResetFixture(std::uint64_t expected,std::uint64_t next){
        if(Mode!=State::Paused||expected!=Revision||next<=expected||!Domain->RestoreFixture(Request.Id.Experiment,expected,next))return false;
        // Existing observations remain intact; a reset is a marked timeline
        // discontinuity, not an invented rollback of the measurement clock.
        Revision=next;Pending=Event::Reset;return true;
    }
    bool Close(bool retain){
        if(Mode==State::Closed||Mode==State::Running||!Domain)return false;
        if(!Domain->SourceMatches(Request.Parent)){Mode=State::Blocked;return false;}
        if(!CloseCommitted){if(!Domain->Close(Request.Id.Experiment,retain)){Mode=State::Blocked;return false;}CloseCommitted=true;}
        if(!Domain->SourceMatches(Request.Parent)){Mode=State::Blocked;return false;}
        Domain=nullptr;Mode=State::Closed;Recording=false;return true;
    }
    // Explicitly requested numeric CSV only, no arbitrary user text, photos,
    // coordinates, paths, credentials or raw world ID. No automatic sharing.
    std::optional<std::string> Export(bool reviewed)const{
        if(!reviewed||!Request.Id.Valid())return {};
        std::ostringstream out;out.imbue(std::locale::classic());out<<std::setprecision(17);
        out<<"run,fixture,build,seed_alias,preset_revision,solver,step_seconds,rules_revision,tick,elapsed_seconds,channel,canonical_unit,value,validity,event\n";
        for(const auto& s:Data){out<<Request.Id.Run<<','<<unsigned(Request.Id.Kind)<<','<<Request.Id.Build<<','<<Request.Id.SeedAlias<<','<<Request.Id.PresetRevision<<','<<Request.Id.Solver<<','<<Fixed<<','<<s.Revision<<','<<s.Tick<<','<<s.Elapsed<<','<<Name(s.Reading.Key)<<','<<Symbol(s.Reading.Units)<<',';if(s.Reading.Value)out<<*s.Reading.Value;out<<','<<unsigned(s.Reading.State)<<','<<unsigned(s.Marker)<<'\n';}
        return out.str();
    }
private:
    bool AdvanceOne(){
        if(!Domain||Tick==std::numeric_limits<std::uint64_t>::max())return false;
        std::vector<Observation> reads;reads.reserve(MaxChannels);
        const auto next=Tick+1;
        // The owner reports success only for one actually committed fixed tick.
        if(!Domain->Advance(Request.Id.Experiment,next,Fixed,Revision,reads)){Mode=State::Blocked;return false;}
        Tick=next;
        if(reads.size()>MaxChannels){Mode=State::Blocked;return false;}
        std::array<bool,MaxChannels> seen{};
        for(const auto& r:reads){if(!Valid(r)||seen[static_cast<std::size_t>(r.Key)]){Mode=State::Blocked;return false;}seen[static_cast<std::size_t>(r.Key)]=true;}
        if(Recording&&((Tick%Every)==0||Pending!=Event::None)){
            if(reads.empty())reads.push_back({Channel::Time,Unit::Seconds,{},Validity::Missing});
            if(reads.size()>MaxSamples-Data.size()){Full=true;Recording=false;return true;}
            for(const auto& r:reads)Data.push_back({Tick,Revision,SimulationSeconds(),r,Pending});
            Pending=Event::None;
        }
        return true;
    }
};
}
