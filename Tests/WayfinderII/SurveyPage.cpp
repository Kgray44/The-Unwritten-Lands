#include "SurveyPage.h"
#include <cassert>
#include <array>
int main()
{
    using namespace WayfinderII;
    for (int Notes=0;Notes<=30;++Notes)
    for (int Photos=0;Photos<=30;++Photos)
    for (int Step : {-1,1})
    {
        std::array<bool,61> Read{};
        SurveyPage P;
        assert(P.Turn(0,Notes,Photos)==0);
        assert(P.Note(Notes)==-1 && P.Photo(Notes,Photos)==-1);
        for (int I=1;I<=Notes+Photos;++I)
        {
            const int Page=P.Turn(Step,Notes,Photos);
            assert(Page>0 && Page<=Notes+Photos && !Read[Page]);
            Read[Page]=true;
            int N=P.Note(Notes),F=P.Photo(Notes,Photos);
            assert((N>=0)!=(F>=0) && N<Notes && F<Photos);
            if (N>=0) assert(N==Notes-Page);
            if (F>=0) assert(F==Page-Notes-1);
        }
        assert(P.Turn(Step,Notes,Photos)==0);
    }
    SurveyPage Page{3};
    for (int Mask=0;Mask<64;++Mask)
        assert(Page.Matches(3+(Mask&1),72,72+(Mask&2),42,42+(Mask&4),
            12,12+(Mask&8),!(Mask&16),(Mask&32)!=0)==(Mask==0));
    Page.Index=-1;
    assert(!Page.Matches(-1,72,72,42,42,12,12,true,false));
}
