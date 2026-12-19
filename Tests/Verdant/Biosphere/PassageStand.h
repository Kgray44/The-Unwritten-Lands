#pragma once
#include "PrecisionStand.h"
#include "Verdant/Terra/BoulderSupport.h"
#include "Verdant/Terra/CoveArrival.h"
#include "Verdant/Biosphere/PilotWork.h"
#include "BankDepth.h"
#include <numbers>

// Test-only full pass for 9a807b3b. Use a fresh island for each seed.
// Only positions and scales feed Occupancy. The signed fit itself is
// checked by Terra before adding the shallow tidal tail.
struct PassageStand:PrecisionStand
{
    int Boulders=0;
    std::vector<Coast::ChannelRock> Obstacles;
    static constexpr double Ex=1.1020941162109375,Ey=.834791030883789,Ez=.8763725280761719;

    void Rocks()
    {
        const auto height=[&](int k){return Grid.at(k);};
        std::map<std::pair<int,int>,Coast::ChannelRock> contacts;
        for (int j=-93;j<93;++j)
        for (int i=-93;i<93;++i)
        {
            Coast::StoneSite s;
            if (!Coast::BoulderAt(Field,i,j,true,height,s) ||
                !Terra::Valley::BoulderSupported(8,s,height)) continue;
            const double yaw=s.Yaw*std::numbers::pi/180.,roll=s.Roll*std::numbers::pi/180.;
            const double u=-.022149391174316406*s.Scale;
            const double v=-.07550971984863281*s.ScaleY,w=.09458621978759766*s.ScaleZ;
            const double side=v*std::cos(roll)+w*std::sin(roll);
            const double x=s.X+u*std::cos(yaw)-side*std::sin(yaw);
            const double y=s.Y+u*std::sin(yaw)+side*std::cos(yaw);
            Stones.push_back({x,y,std::hypot(Ex,Ey,Ez)*std::max({s.Scale,s.ScaleY,s.ScaleZ})});
            const auto base=River.Vertex(Field,s.X,s.Y,.01*s.GroundCm);
            if (!(base.Depth>0. || base.Gravel>0.)) continue;
            const double a=Ex*s.Scale,b=Ey*s.ScaleY*std::cos(roll);
            if (std::min(a,b)<.12) continue;
            const double top=base.Bed-.15*s.Scale+(Ez*s.ScaleZ+w)*std::cos(roll)+
                Ey*s.ScaleY*std::abs(std::sin(roll))-v*std::sin(roll);
            contacts[{i,j}]={x,y,std::cos(yaw),std::sin(yaw),a,b,top};
        }
        Boulders=int(Stones.size());
        // Populate owns row-major stone masks. Creek.cpp visits cells
        // upstream first and deduplicates before building the flow array.
        for (int k=0;k<River.Count && !contacts.empty();++k)
        {
            const int x=int(std::floor(River.Path[k].X/5.5)),y=int(std::floor(River.Path[k].Y/5.5));
            for (int j=y-2;j<=y+2;++j)
            for (int i=x-2;i<=x+2;++i)
            {
                auto it=contacts.find({i,j});
                if (it==contacts.end()) continue;
                Obstacles.push_back(it->second);
                contacts.erase(it);
            }
        }
        River.Rocks=Obstacles;
    }

    void TidalBed()
    {
        const int mouth=River.Count-1;
        const auto a=River.Path[mouth],b=River.Path[mouth-3];
        const double dx=a.X-b.X, dy=a.Y-b.Y, factor=1./std::sqrt(dx*dx+dy*dy);
        for (int n=1;n<=24 && River.Count<Coast::BendCapacity;++n)
        {
            const double run=1.25*n;
            const double x=a.X+dx*factor*run,y=a.Y+dy*factor*run;
            if (std::max(std::abs(x),std::abs(y))>=119.*River.Cell) break;
            const double z=Base(x,y);
            if (z>.02 || z< -1.65) break;
            const int i=River.Count++;
            River.Path[i]={x,y,-.012*run,a.Along+run};
            River.Width[i]=std::min(Coast::Rill::MaxWidth-.09,River.Width[mouth]+.042*run);
            River.Stone[i]=River.Stone[mouth];
            River.Apron[i]=River.Apron[mouth];
        }
        for (int i=mouth-1;i>=0 && River.Path[i].Z<.69;--i)
            River.Path[i].Z=std::max(River.Path[i].Z,River.Path[i+1].Z+.002);
        // AIsland keeps ChannelPath only to the original mouth.
        for (int k=0;k<=mouth;++k)
        {
            const auto& p=River.Path[k];
            Course.Add({100.*p.X,100.*p.Y,100.*p.Z});
        }
        IndexBed();
        Coast::ScatterShingle(Field,River,[&](const Coast::Shingle& s){
            const double pitch=100.*River.Pitch;
            const auto f=Coast::RillFace(s.X*100./pitch,s.Y*100./pitch);
            if (!Node(f.X,f.Y) || !Node(f.X+f.Step,f.Y) || !Node(f.X,f.Y+f.Step)) return;
            Stones.push_back({s.X,s.Y,.5*std::hypot(Ex,Ey,Ez)*std::max({s.Length/Ex,s.Width/Ey,s.Height/Ez})});
        });
    }

    void Canopy()
    {
        for (int j=-140;j<140;++j)
        for (int i=-140;i<140;++i)
        {
            auto roll=[&](int n){return Coast::Unit(Field.Seed,i,j,16+n);};
            const double x=(i+.12+.76*roll(0))*3.65,y=(j+.12+.76*roll(1))*3.65;
            if (x*x+y*y>.90*512.*512. || x*x+y*y<36. || (x>0. && std::abs(y)<3.)) continue;
            const double z=Base(x,y);
            if (z<4.2) continue;
            const int k=int(x*.25+128.)+257*int(y*.25+128.);
            const double slope=std::max(std::abs(Grid[k+1]-Grid[k]),std::abs(Grid[k+257]-Grid[k]))/400.;
            const auto patch=Coast::HabitatAt(Field,x,y,z,slope);
            if (slope>.58 || roll(2)>.64f*(.014+.16*(1.-patch.Meadow)+1.26*patch.Woods)) continue;
            const double scale=(.87+.31*patch.Woods)*(roll(9)<.16 ? .56 : 1.)*(.64+.78*roll(3));
            if (BankDistance(x,y)<1.96+1.28*scale) continue;
            Trees.push_back({i,j,x,y,z-.02*scale,6.*(roll(5)-.5),scale,scale*(.83+.34*roll(6)),scale*(.78+.44*roll(7))});
        }
    }

    double Ground(double x,double y) const
    {
        if (x< -480. || y< -480. || x>=480. || y>=480.) return -100.;
        return PrecisionStand::Ground(x,y);
    }
    // Same winning face and grade as SampleGround and BedAt. Reject
    // unqualified near-sea contacts instead of inferring tidal state.
    Regional::Contact Sample(double x,double y,double wetness) const
    {
        const double z=Ground(x,y),pitch=100.*River.Pitch;
        const auto f=Coast::RillFace(x*100./pitch,y*100./pitch);
        const auto a=Node(f.X,f.Y),b=Node(f.X+f.Step,f.Y),c=Node(f.X,f.Y+f.Step);
        if (a && b && c)
            return {z,std::hypot(*a-*b,*a-*c)/pitch,z>=1.2 && !Submerged(*this,x,y,wetness)};
        const auto q=Coast::RillFace(128.+x*100./400.,128.+y*100./400.);
        const int k=257*q.Y+q.X;
        return {z,std::hypot(Grid[k]-Grid[k+q.Step],Grid[k]-Grid[k+257*q.Step])/400.,z>=1.2};
    }
    bool Floodplain(double x,double y,double z) const
    {
        for (int k=1;k<Course.Num();++k)
        {
            const auto a=Course[k-1],d=Course[k]-a;
            const double u=x*100.-a.X,v=y*100.-a.Y;
            const double t=Mosaic::Sat((u*d.X+v*d.Y)/std::max(1.,d.X*d.X+d.Y*d.Y));
            if (z*100.<a.Z+t*d.Z+7. && std::hypot(u-t*d.X,v-t*d.Y)<435.) return true;
        }
        return false;
    }
    Mosaic::Patch Site(double x,double y,double z,double wet,double shade) const
    {
        const double e=Ground(x+1.,y),w=Ground(x-1.,y),n=Ground(x,y+1.),s=Ground(x,y-1.);
        return Mosaic::Survey(Field,x,y,z,(e-w)*.5,(n-s)*.5,e+w+n+s-4.*z,wet,shade);
    }

    // Bind the five original methods to the carved Ground above. Run
    // every cell so earlier scarps consume the same global 1200 slots.
// The historical methods contain UE-only counters and logging. Keep
    // the editor terrain types for the host while excluding those counters.
#pragma push_macro("WITH_EDITOR")
#undef WITH_EDITOR
#define WITH_EDITOR 0
#include "LivingReplay.inl"
#pragma pop_macro("WITH_EDITOR")

    using EarlyRows=std::array<List<PoseSample>,31>;
    void Floor(EarlyRows* early)
    {
        const Mosaic::ArrivalGrid grid{72};
        constexpr double pitch=512./72;
        auto colony=[&](auto cell){
            const int i=cell.X,j=cell.Y;
            Colony((i+Coast::Unit(Field.Seed,i,j,911))*pitch,(j+Coast::Unit(Field.Seed,i,j,912))*pitch,i,j,0.,0.);
        };
        for (int i=0;i<grid.Nearby();++i) colony(grid.Early(i));
        for (int i=0;i<grid.Turf();++i) ShortTurf(i);
        // Submit(Early) leaves the already uploaded prefix in Plants.
        // Snapshot its occupancy fields before any later appends.
        if (early)
            for (const auto kind:{Herb::Fescue,Herb::Sorrel,Herb::Yarrow,Herb::Fireweed,
                                 Herb::Oat,Herb::Fern,Herb::Litter,Herb::Bilberry})
                (*early)[5+int(kind)]=Plants[5+int(kind)];
        for (int i=0;i<grid.All();++i)
        {
            const auto c=grid.Island(i);
            for (int k=0;k<4;++k) FacesOfRock(2*c.X+k%2,2*c.Y+k/2,.5*pitch);
            if (!grid.IsEarly(c)) colony(c);
        }
        for (int k=1;k+1<Course.Num();++k) DressReach(k);
        for (int k=0;k<384;++k) Strand(k);
    }

    explicit PassageStand(const Terra::Valley::World& world):
        PassageStand(world,[](const auto& w,const auto& river,const auto& q){
            return Terra::Valley::Arrival::Inspect(w.Field,8,w,river,q).has_value();
        }) {}

    // Fresh Wildwood has no retained flora. Share only the channel fit,
    // boulders, shingle and bed, without running either legacy population.
    struct WaterOnly {};
    template<class Inspect>
    PassageStand(WaterOnly,const Terra::Valley::World& world,const Inspect& inspect):
        PrecisionStand(TerrainOnly{},world)
    {
        FitWater(world,inspect);
        TidalBed();
    }
    template<class Inspect>
    void FitWater(const Terra::Valley::World& world,const Inspect& inspect)
    {
        River.FocusRapids();
        Rocks();
        Coast::Catchment basin;
        basin.Gather(world.Course,[&](int k){return Grid.at(k);});
        Coast::Discharge q;
        q.Build(Field,River,[&](double x,double y){return Base(x,y);},true,&world.Course,&basin);
        assert(inspect(world,River,q));
    }

    template<class Inspect>
    PassageStand(const Terra::Valley::World& world,const Inspect& inspect,EarlyRows* early=nullptr):
        PrecisionStand(TerrainOnly{},world)
    {
        FitWater(world,inspect);
        Canopy();
        TidalBed();
        Floor(early);
    }
};
