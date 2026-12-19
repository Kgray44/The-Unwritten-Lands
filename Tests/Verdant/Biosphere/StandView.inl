// Shared portable projection and ordered ID checks for the SurveyA route.
struct View
{
    Point Eye,Target;
    bool In(double x,double y) const
    {
        const Point f=(Target-Eye).GetSafeNormal2D(),r(x-Eye.X,y-Eye.Y,0.);
        return Sq(r)>=9. && Sq(r)<=100. && Dot(r,f)*.885>std::abs(r.X*f.Y-r.Y*f.X);
    }
    int Pixel(Point p,const Stand& s,const StaticScene& scene) const
    {
        const Point f=(Target-Eye).GetSafeNormal(),u=Point(-f.Y,f.X,0.).GetSafeNormal();
        const Point v=f^u,d=p-Eye;
        const double k=640./std::tan(41.5*std::numbers::pi/180.)/Dot(f,d);
        const double a=640.+Dot(d,u)*k,b=360.-Dot(d,v)*k;
        if (a<0. || a>=1280. || b<0. || b>=720.) return 1;
        if (TerrainHit(s,Eye,p)) return 2;
        if (scene.Wood(Eye,p)) return 3;
        if (scene.Stone(Eye,p)) return 4;
        return 0;
    }
};
struct Receipt
{
    unsigned Count=0;
    std::uint64_t Hash=14695981039346656037ull;
    void Add(const W::Bud& b){++Count;Hash=((Hash^b.Id)*1099511628211ull^b.Code)*1099511628211ull;}
    bool operator==(const Receipt&) const=default;
};
