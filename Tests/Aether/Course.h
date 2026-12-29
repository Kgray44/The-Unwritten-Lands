#pragma once
#include "Aether/Channel.h"
#include "CoastDischarge.h"

// A real drainage fit feeding a test installation. No UE placements.
struct Course {
    Coast::Rill r;
    Coast::Discharge q;
    Course(){
        using namespace Coast;
        // Same v7 generation path as Tests/Confluence/ReachFields.
        const Field f{1166,512.,84.};
        std::vector<double> h(257*257);
        for (int k=0;k<257*257;k++) h[k]=100.*TerrainHeight(f,7,4.*(k%257-128),4.*(k/257-128));
        auto height=[&](int k){return h.at(k);};
        auto land=[&](double x,double y) {
            const auto q=RillFace(x*.25,y*.25);
            const int k=(q.Y+128)*257+q.X+128;
            return q.At(h.at(k),h.at(k+q.Step),h.at(k+257*q.Step))*.01;
        };
        const auto route=TraceCreek(f,7,true,height);
        Catchment basin;
        basin.Gather(route,height);
        r.Build(f,route,height,true,true,true);
        r.FocusRapids();
        q.Build(f,r,land,true,&route,&basin);
    }
    Aether::SurveyPoint ground(Aether::BankPoint p,int* depth=nullptr)const{
        const Coast::Field field{1166,512.,84.};
        if(std::abs(double(p.x))>51000||std::abs(double(p.y))>51000)return {};
        const double x=p.x*.01,y=p.y*.01;
        const auto f=Coast::RillFace(x*.25,y*.25);
        auto z=[&](int a,int b){return Coast::TerrainHeight(field,7,4.*a,4.*b);};
        const auto h=f.At(z(f.X,f.Y),z(f.X+f.Step,f.Y),z(f.X,f.Y+f.Step));
        const auto v=r.Vertex(field,x,y,h);
        if(!std::isfinite(v.Depth)||!(v.Bed>=-500&&v.Bed<=500))return {};
        if(depth)*depth=int(std::lround(std::clamp(v.Depth,0.,6.)*100));
        return {true,v.Bed<=0||v.Depth>0,int(std::lround(v.Bed*100))};
    }
    // Find a dry work surface beside the actual generating reach.
    // Lamp, wheel and loose items here are still test fixtures.
    std::optional<Aether::Shore> millBank(const Confluence::Stroke& stroke)const{
        if(!stroke.valid()||stroke.inlet>=r.Count)return {};
        const auto& center=r.Path[stroke.inlet];
        Aether::BankPoint water{int(std::lround(center.X*100)),int(std::lround(center.Y*100)),0};
        const auto flow=ground(water);
        if(!flow.valid||!flow.wet)return {};
        water.z=flow.height;
        for(int radius=180;radius<=600;radius+=30)for(int i=0;i<32;++i){
            const double angle=i*Kestrel::Pi/16;
            auto point=[&](int d,int side){
                Aether::BankPoint p{water.x+int(std::round(d*std::cos(angle)-side*std::sin(angle))),
                    water.y+int(std::round(d*std::sin(angle)+side*std::cos(angle))),0};
                auto hit=ground(p);p.z=hit.valid&&!hit.wet?hit.height:2000001;
                return p;
            };
            Aether::Shore site{point(radius+250,0),point(radius,0),point(radius,100),water};
            if(Aether::courierFooting(site,[&](auto p){return ground(p);}))return site;
        }
        return {};
    }
    // Choose the highest fall with a dry approach, never a remote
    // intake simply because its discharge is more convenient.
    Confluence::Stroke cascade(const Confluence::RunOfRiver& book)const{
        Confluence::Stroke best;
        for(int i=0;i<q.End;++i){
            double length=0;
            for(int j=i+1;j<q.End;++j){
                const auto& a=r.Path[j-1];
                const auto& b=r.Path[j];
                length+=std::hypot(a.X-b.X,a.Y-b.Y,a.Z-b.Z);
                if(!(length<=12.))break;
                const auto span=book.propose(i,j,r.Path[i].Z-b.Z);
                if(!span.valid()||span.dropMm<=best.dropMm)continue;
                auto site=millBank(span);
                if(!site)continue;
                const auto& p=site->crystal;
                const auto& water=site->water;
                // Creek.cpp measures from the brass fitting's centre
                // plus a 30 cm offset. Use the bed as a conservative end.
                if(std::hypot(p.x-water.x,p.y-water.y,p.z+35-water.z)<=350.)best=span;
            }
        }
        return best;
    }
    bool tray(const Aether::Reach& field)const{
        auto p=field.shore.crystal;
        for(int x:{-51,-13})for(int y:{-20,20}){
            auto hit=ground({p.x+x,p.y+y,p.z});
            if(!hit.valid||hit.wet||std::abs(hit.height-p.z)>5)return false;
        }
        return true;
    }
    std::optional<Aether::FallLine::Site> survey(const Aether::Reach& field)const{
        if(field.terrain!=36||field.model.origin!=1166)return {};
        Confluence::RunOfRiver book(q);
        const auto span=cascade(book);
        if(!span.valid()||millBank(span)!=field.shore)return {};
        const auto p=field.shore.crystal;
        Aether::FallLine::Site site{field.model.stock.graph.World,field.terrain,field.model.host,span,{},{}};
        for(int i=span.inlet;i<=span.tail;++i){
            const auto v=r.Path[i];
            int depth=0;
            const Aether::BankPoint water{int(std::round(v.X*100)),int(std::round(v.Y*100)),int(std::round(v.Z*100))};
            auto h=ground(water,&depth);
            if(!h.valid||!h.wet||depth<8||std::abs(h.height+depth-water.z)>2||
               (i>span.inlet&&v.Z>r.Path[i-1].Z))return {};
            Aether::FallLine::Point mark{water.x-p.x,water.y-p.y,water.z-p.z};
            if(i==span.inlet)site.lip=mark;
            if(i==span.tail)site.tail=mark;
        }
        if(!site.valid())return {};
        return site;
    }
    bool matches(const Aether::Reach& field)const{
        Confluence::RunOfRiver book(q);
        const auto span=field.terrain==36?cascade(book):first(book);
        if(!span.valid()||millBank(span)!=field.shore)return false;
        const auto& notes=field.model.race;
        if(notes.first){
            const auto local=survey(field);
            if(!local||!notes.site.matches(*local)||(notes.proof&&!tray(field)))return false;
            const auto p=field.shore.crystal;
            for(auto feet:{notes.upperBank,notes.lowerBank}){
                const auto h=ground({p.x+feet.x,p.y+feet.y,p.z});
                if(!h.valid||h.wet||h.height!=p.z+feet.z||feet.x%100||feet.y%100)return false;
            }
        }
        const auto oldHigh=steepest(book);
        const auto legacy="tank1 "+std::to_string(oldHigh.inlet)+" "+std::to_string(oldHigh.tail)+" "+
            std::to_string(oldHigh.millilitres)+" "+std::to_string(oldHigh.dropMm);
        const auto expected=std::to_string(span.inlet)+" "+std::to_string(span.tail)+" "+
            std::to_string(span.millilitres)+" "+std::to_string(span.dropMm);
        for(const auto& e:field.model.log){
            // Prior millbank trials also offered fill high. Preserve their
            // exact tank receipts, but never attribute those to this study.
            if(field.terrain==35&&oldHigh.valid()&&e.command==legacy&&
               field.model.fall.echo==std::array<int,3>{})continue;
            if(e.command.starts_with("tank1 ")&&e.command!="tank1 "+expected)return false;
            if(e.command.starts_with("runner2 ")&&e.command!="runner2 "+expected)return false;
            if(e.command.starts_with("runner1 ")&&e.command!="runner1 "+expected)return false;
        }
        return true;
    }
    Confluence::Stroke steepest(const Confluence::RunOfRiver& book)const{
        Confluence::Stroke best;
        for(int i=0;i<q.End;++i)
            for(int j=i+1;j<q.End&&r.Path[j].Along-r.Path[i].Along<=12.;++j){
                auto s=book.propose(i,j,r.Path[i].Z-r.Path[j].Z);
                if(s.valid()&&s.dropMm>best.dropMm)best=s;
            }
        return best;
    }
    Confluence::Stroke first(const Confluence::RunOfRiver& book)const{
        Confluence::Stroke s;
        for(int i=0;i<q.End&&!s.valid();++i)
            for(int j=i+1;j<q.End&&r.Path[j].Along-r.Path[i].Along<=12.;++j){
                s=book.propose(i,j,r.Path[i].Z-r.Path[j].Z);
                if(s.valid())break;
            }
        return s;
    }
};
