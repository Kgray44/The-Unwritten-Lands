#pragma once
#include "CovePatch.h"

namespace Terra::Valley::Terrain {template<class Position> class Surface;}
namespace Terra::Valley::Cove
{
// Island-local cm. Slot and SourceSlot index the FIRST of three indices
// in the new and old buffers respectively. Weights are (1-U-V,U,V).
struct GroundHit
{
    int Slot,SourceSlot;
    bool Refined;
    double HeightCm,NX,NY,NZ,U,V;
};

// One immutable offline candidate. Source arrays, the live floor and the
// Confluence wet queries stay with Core. No dependency on UObject lifetime.
template<class Position>
class Surface
{
    static constexpr int Side=Width-1,CellCm=Step*100;
    static constexpr int Divisions=16,Pitch=CellCm/Divisions;
    static constexpr int Dense=6*Divisions*Divisions;
    Permit Id{};
    std::vector<Position> Bed;
    std::vector<int> Faces,Offsets;
    std::vector<Range> Edits; // original index slot -> contiguous FINAL range

    template<class> friend class Terrain::Surface;
    template<class Batch>
    bool Assemble(const Batch& change,std::span<const int> faces,std::span<const Position> pos)
    {
        Id=change.Id;
        Bed.reserve(pos.size()+change.Added);
        for (const auto& p:pos)
        {
            if (!(std::abs(p.X)<=Half*100 && std::abs(p.Y)<=Half*100 && std::abs(p.Z)<=Half*100))
                return false;
            Bed.push_back(p);
        }
        for (const auto& p:change.Points)
            if (p.Index>=Id.Vertices) Bed.emplace_back(100.*p.X,100.*p.Y,p.Zcm);

        // FBedLayout emits the original lattice in row order, including
        // the deferred fans. Only splice whole parent triples, once.
        int replaced=0;
        for (const auto& r:change.Map) replaced+=int(r.Count!=0);
        Faces.reserve(faces.size()-3*replaced+change.Indices.size());
        Edits.reserve(replaced);
        int from=0;
        for (const auto& r:change.Map)
        {
            if (!r.Count) continue;
            if (r.Slot<from) return false;
            Faces.insert(Faces.end(),faces.begin()+from,faces.begin()+r.Slot);
            Edits.push_back({r.Slot,int(Faces.size()),r.Count});
            for (int i=r.First;i<r.First+r.Count;++i)
                Faces.push_back(change.Points[change.Indices[i]].Index);
            from=r.Slot+3;
        }
        Faces.insert(Faces.end(),faces.begin()+from,faces.end());
        return IndexFaces();
    }

    // A duplicated fan sector can have exactly the same area as a missing
    // one. Check each centroid ring in order, including a possible stock
    // half-cell across the untouched diagonal.
    bool ClosedFans(int k,int n,int end) const
    {
        const int a=k+k/Side;
        for (int side=0;side<2;++side)
        {
            const int start=a+side,b=a+Width,c=a+(side?Width+1:1);
            if (n>=end) return false;
            if (Faces[n]==start)
            {
                if (Faces[n+1]!=b || Faces[n+2]!=c) return false;
                n+=3;
                continue;
            }
            const int mid=Faces[n];
            if (mid<Count) return false;
            int prev=start;
            for (int corner:{b,c,start})
            {
                int steps=0;
                do
                {
                    if (n>=end || Faces[n]!=mid || Faces[n+1]!=prev || ++steps>Divisions) return false;
                    prev=Faces[n+2];
                    n+=3;
                } while (prev!=corner);
                if (steps!=1 && steps!=Divisions) return false;
            }
        }
        return n==end;
    }

    // One offset per parent cell. Dense creek cells retain RillPatch
    // order, so they need only one subcell test instead of 512 faces.
    bool IndexFaces()
    {
        Offsets.reserve(Side*Side+1);
        int cell=-1;
        double area=0.;
        for (int n=0;n<int(Faces.size());n+=3)
        {
            const auto& a=Bed[Faces[n]];
            const auto& b=Bed[Faces[n+1]];
            const auto& c=Bed[Faces[n+2]];
            const int i=int((a.X+b.X+c.X)/(3.*CellCm)+128.);
            const int j=int((a.Y+b.Y+c.Y)/(3.*CellCm)+128.);
            const int k=i+j*Side;
            if (k!=cell)
            {
                if (k!=cell+1 || (cell>=0 && std::abs(area-2.*CellCm*CellCm)>1.e-5)) return false;
                Offsets.push_back(n);
                cell=k;
                area=0.;
            }
            const double x=(i-128)*CellCm,y=(j-128)*CellCm;
            const auto inside=[&](const Position& p)
            {
                return p.X>=x && p.X<=x+CellCm && p.Y>=y && p.Y<=y+CellCm;
            };
            const double twice=(c.X-a.X)*(b.Y-a.Y)-(c.Y-a.Y)*(b.X-a.X);
            if (!(twice>0.) || !inside(a) || !inside(b) || !inside(c)) return false;
            area+=twice;
        }
        if (cell!=Side*Side-1 || std::abs(area-2.*CellCm*CellCm)>1.e-5) return false;
        Offsets.push_back(int(Faces.size()));
        for (int k=0;k<Side*Side;++k)
        {
            const int begin=Offsets[k],length=Offsets[k+1]-begin;
            if (length==6)
            {
                const int a=k+k/Side;
                const int pair[]={a,a+Width,a+1,a+1,a+Width,a+Width+1};
                if (!std::equal(pair,pair+6,Faces.begin()+begin)) return false;
                continue;
            }
            if (length!=Dense)
            {
                if (length>6*(3+2*(Divisions-1))) return false;
                if (Parent(begin)->Count==3 && !ClosedFans(k,begin,begin+length)) return false;
                continue; // centroid fans and dry replacement cells
            }
            for (int q=0;q<Divisions*Divisions;++q)
            {
                const int n=begin+6*q;
                const int x=(k%Side-128)*CellCm+q%Divisions*Pitch;
                const int y=(k/Side-128)*CellCm+q/Divisions*Pitch;
                const auto vertex=[&](int slot,int u,int v)
                {
                    const auto& p=Bed[Faces[n+slot]];
                    return p.X==u && p.Y==v;
                };
                if (!vertex(0,x,y) || !vertex(1,x,y+Pitch) || !vertex(2,x+Pitch,y) ||
                    Faces[n+3]!=Faces[n+2] || Faces[n+4]!=Faces[n+1] ||
                    !vertex(5,x+Pitch,y+Pitch)) return false;
            }
        }
        return true;
    }

public:
    // Stage only the known v8 tidal carve. Build the change inside this
    // call so no stale or externally modified splice can be submitted.
    template<class Read>
    static std::optional<Surface> Stage(const World& world,const Permit& p,std::span<const int> faces,
        std::span<const Position> pos,std::span<const Exclusion> areas,const Read& read)
    {
        if (p.Vertices!=129673 || p.Indices!=257700*3 ||
            world.Field.Radius!=Half || world.Field.Relief!=84.) return {};
        const auto change=Prepare(world,p,faces,pos,areas,read);
        if (!change) return {};
        std::optional<Surface> result(std::in_place);
        if (!result->Assemble(*change,faces,pos)) return {};
        return result;
    }

    bool Current(const Permit& p) const {return Id==p && Offsets.size()==Side*Side+1;}
    std::span<const Position> Positions() const {return Bed;}
    std::span<const int> Indices() const {return Faces;}
    std::span<const int> CellOffsets() const {return Offsets;}
    std::span<const Range> Replacements() const {return Edits;}
    size_t Bytes() const
    {
        return sizeof(Surface)+Bed.capacity()*sizeof(Position)+
            (Faces.capacity()+Offsets.capacity())*sizeof(int)+Edits.capacity()*sizeof(Range);
    }

    // Both directions keep unchanged faces addressable past each splice.
    // Slot is the original offset, First and Count refer to staged indices.
    std::optional<Range> Final(int original) const
    {
        if (original<0 || original>=Id.Indices || original%3 || Faces.empty()) return {};
        auto it=std::upper_bound(Edits.begin(),Edits.end(),original,
            [](int n,const Range& r){return n<r.Slot;});
        if (it==Edits.begin()) return Range{original,original,3};
        --it;
        if (original==it->Slot) return *it;
        return Range{original,it->First+it->Count+original-(it->Slot+3),3};
    }

    std::optional<Range> Parent(int slot) const
    {
        if (slot<0 || slot>=int(Faces.size()) || slot%3) return {};
        auto it=std::upper_bound(Edits.begin(),Edits.end(),slot,
            [](int n,const Range& r){return n<r.First;});
        if (it==Edits.begin()) return Range{slot,slot,3};
        --it;
        if (slot<it->First+it->Count) return *it;
        return Range{it->Slot+3+slot-(it->First+it->Count),slot,3};
    }

    // Exact plane of the staged mesh. Do not replace creek depth, stage,
    // current or nearshore wave phase with this geometric measurement.
    std::optional<GroundHit> SampleCm(const Permit& p,double x,double y) const
    {
        if (!Current(p)) return {};
        const double gx=x/CellCm+128.,gy=y/CellCm+128.;
        if (!(gx>=8. && gx<248. && gy>=8. && gy<248.)) return {};
        const int i=int(gx),j=int(gy),k=i+j*Side;
        int first=Offsets[k],last=Offsets[k+1];
        if (last-first==Dense)
        {
            const int u=std::clamp(int((x-(i-128)*CellCm)/Pitch),0,Divisions-1);
            const int v=std::clamp(int((y-(j-128)*CellCm)/Pitch),0,Divisions-1);
            first+=6*(u+Divisions*v);
            last=first+6;
        }
        for (int n=first;n<last;n+=3)
        {
            const auto& a=Bed[Faces[n]];
            const auto& b=Bed[Faces[n+1]];
            const auto& c=Bed[Faces[n+2]];
            const double bx=b.X-a.X,by=b.Y-a.Y,cx=c.X-a.X,cy=c.Y-a.Y;
            const double nz=cx*by-cy*bx;
            const double u=cx*(y-a.Y)-cy*(x-a.X),v=by*(x-a.X)-bx*(y-a.Y);
            // Allow cancellation at a centroid fan or a shared grid line.
            constexpr double eps=1.e-8;
            if (u< -eps || v< -eps || u+v>nz+eps) continue;
            const double bz=b.Z-a.Z,cz=c.Z-a.Z;
            const double nx=cy*bz-cz*by,ny=cz*bx-cx*bz;
            const double inv=1./std::sqrt(nx*nx+ny*ny+nz*nz);
            const auto r=*Parent(n);
            return GroundHit{n,r.Slot,r.Count>3,a.Z+(u*bz+v*cz)/nz,nx*inv,ny*inv,nz*inv,u/nz,v/nz};
        }
        return {};
    }
};
}
