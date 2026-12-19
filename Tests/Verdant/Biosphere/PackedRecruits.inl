// Stress the margin using binary16 basis columns and float translations.
// This simulated format is not an engine readback. Require live readback
// through CheckPacked and a final owner-side terrain/mask callback.
{
    using Packed=W::PlantContact;
    const auto half=[](double value){
        const float a=float(value);
        int exponent;
        std::frexp(a,&exponent);
        const double tick=std::ldexp(1.,std::max(-24,exponent-11));
        return tick*std::nearbyint(a/tick);
    };
    std::vector<Packed::Readback> posed;
    for (const auto& entry:rows139)
    {
        const auto& b=entry.Site.Plant;
        const double yaw=b.Yaw*std::numbers::pi/180.;
        const double ax=half(b.Scale*std::cos(yaw)),ay=half(b.Scale*std::sin(yaw));
        posed.push_back({b.Id,b.Form,{.01*float(100.*b.X),.01*float(100.*b.Y),.01*float(100.*b.Z)},
                         {ax,ay,0.},{-ay,ax,0.},{0.,0.,half(b.Scale)}});
    }
    const auto packedContact=[&](Plan::Row q,const Packed::Readback& sample,double edge){
        auto& b=q.Plant;
        b.X=sample.Pivot[0];b.Y=sample.Pivot[1];b.Z=sample.Pivot[2];
        if (std::abs(s.Ground(b.X,b.Y)-b.Z)>.00025) return Plan::Right::Closed;
        b.Z=s.Ground(b.X,b.Y);
        return oracle139(q,edge-Packed::MotionErrorM);
    };
    assert(plan139.CheckPacked(key,p,posed,packedContact));
    assert(!plan139.CheckPacked(stale139,p,posed,packedContact));
    const auto saved=posed[0];
    posed[0].Pivot[0]+=.0004;
    assert(!plan139.CheckPacked(key,p,posed,packedContact));
    posed[0]=saved;
    posed[0].Z[1]+=.01;
    assert(!plan139.CheckPacked(key,p,posed,packedContact));
    posed[0]=saved;
    posed[0].X[2]=std::numeric_limits<double>::quiet_NaN();
    assert(!plan139.CheckPacked(key,p,posed,packedContact));
    posed[0]=saved;
    ++posed[0].Id;
    assert(!plan139.CheckPacked(key,p,posed,packedContact));
    posed.pop_back();
    assert(!plan139.CheckPacked(key,p,posed,packedContact));
}
