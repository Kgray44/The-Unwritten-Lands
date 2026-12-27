// Synthetic capture IDs. Real filesystem, BLAKE3 and Wayfinder's PNG guard.
#include "MediaFixture.h"

int main(int Argc,char** Argv)
{
    assert(Argc==2);
    const std::string Phase=Argv[1];
    const H::Reader Who{{std::string(64,'a'),std::string(32,'b'),std::string(32,'c'),123,1},true};
    const std::string A(32,'1'), B(32,'2'), First="ScreenShot00001.png", Last="ScreenShot00002.png";
    const std::string File="fixture.book", Question="Where does the water go?";
    std::string Body=Bytes(File);
    if (Phase=="save") assert(!std::filesystem::exists(File));
    else
    {
        assert(Body.size()>BLAKE3_OUT_LEN);
        const auto Payload=Body.substr(0,Body.size()-BLAKE3_OUT_LEN);
        assert(Digest(Payload)==Body.substr(Payload.size()));
        Body=Payload;
    }
    auto Book=H::Book::Open(Who,Body);
    assert(Book);
    const auto Newest=Bytes(Last);
    assert(!Newest.empty());
    if (Phase=="save")
    {
        const auto Original=Bytes(First);
        assert(!Original.empty() && Original!=Newest);
        const H::VerifiedPrint Shot{Who.Owner,{A,Hex(Original),First}};
        assert(Book->Commit(Who,0,[&](H::Book& Next){return Next.Ask(Shot,Question);},
            [&](H::Word,const std::string& Data){
                std::ofstream Output(File,std::ios::binary);
                Output<<Data<<Digest(Data);
                Output.close();
                return Output.good();
            }));
    }
    assert(Book->Find(A) && Book->Find(A)->Lines.front()==Question);
    assert(!Book->Matches(Who,A,{Who.Owner,{B,Hex(Newest),Last}}));
    const auto Raw=Bytes(Book->Find(A)->Original.Leaf);
    const bool Valid=WayfinderII::PrintSize::Inspect(reinterpret_cast<const std::uint8_t*>(Raw.data()),
        static_cast<std::int64_t>(Raw.size())).X!=0;
    const bool Available=Valid && Book->Matches(Who,A,{Who.Owner,{A,Hex(Raw),First}});
    assert(Available==(Phase=="save" || Phase=="restore"));
    std::cout<<Phase<<" PASS original="<<Available<<" question=1 latestFallback=0\n";
}
