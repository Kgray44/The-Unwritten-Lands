#pragma once
namespace WayfinderII
{
// The newest note and newest print are neighbours on either side of the visit.
struct SurveyPage
{
    int Index=-1;
    int Note(int Notes) const { return Index>0 && Index<=Notes ? Notes-Index : -1; }
    int Photo(int Notes,int Photos) const
    {
        return Index>Notes && Index<=Notes+Photos ? Index-Notes-1 : -1;
    }
    int Turn(int Step,int Notes,int Photos)
    {
        const int Count=1+Notes+Photos;
        return Index=Index<0 ? 0 : (Index+Count+Step)%Count;
    }
    template<class Key>
    bool Matches(int Requested,int Revision,int CurrentRevision,const Key& Place,const Key& Selected,
        const Key& Print,const Key& Expected,bool Active,bool Cancelled) const
    {
        return Active && !Cancelled && Index>=0 && Index==Requested && Revision==CurrentRevision &&
            Place==Selected && Print==Expected;
    }
};
}
