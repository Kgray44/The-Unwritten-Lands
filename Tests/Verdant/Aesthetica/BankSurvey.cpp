// Isolated bank controls. Use db5178aa for 204 or 0585fa59 for Corries.
// Only the inland bed and bank masks. No film, mouth extension or velocity.
#include <CoastRill.h>
#include <Verdant/Terra/Drumlins.h>
#ifdef VERDANT_CORRIES_SURVEY
#include <Verdant/Terra/Corries.h>
#endif
#include <cstdio>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

int main()
{
#ifdef VERDANT_CORRIES_SURVEY
    const auto W=Terra::Valley::Corries::Generate({232,512.,84.});
    if (!W.Valid() || W.Producer!=0x54530110u || W.Digest!=0x996ef6ceu) return 1;
#else
    const auto W=Terra::Valley::Drumlins::Generate({204,512.,84.});
    if (!W.Valid() || W.Producer!=0x54530107u || W.Digest!=0x845b1ddbu) return 1;
#endif
    const auto Z=[&](int K){return double(W.HeightCm(K));};
    Coast::Rill Course;
    Course.Build(W.Field,W.Course,Z,true,true,Coast::HasJoinedBed(7));
    if (Course.Pitch!=.25 || Course.Divisions!=16 || Course.Count<94) return 2;
#ifdef _WIN32
    if (_setmode(_fileno(stdout),_O_BINARY)==-1) return 3;
#endif
    std::fprintf(stderr,"course %d pitch %.6f\n",Course.Count,Course.Pitch);
    for (int J=-76*4;J<=-24*4;++J)
    for (int I=-32*4;I<=84*4;++I)
    {
        const auto F=Coast::RillFace(double(I)/Course.Divisions,double(J)/Course.Divisions);
        const int K=(F.Y+128)*257+128+F.X;
        const double H=F.At(Z(K),Z(K+F.Step),Z(K+257*F.Step));
        const auto V=Course.Vertex(W.Field,I*Course.Pitch,J*Course.Pitch,H*.01);
        const float Node[]={float(.01*float(V.Bed*100.)),float(V.Gravel),float(V.Wet),float(V.Depth)};
        if (std::fwrite(Node,sizeof(Node),1,stdout)!=1) return 4;
    }
    return std::fflush(stdout)!=0;
}
