#pragma once

#include "Forge.h"
#include "Millwright.h"

namespace Ingenuity::Forge
{
// Append one static trestle to the host section. Local cm, sole top Z=0.
// Corner cuts run from the near pair (-X) to the far pair, -Y first.
inline void FieldFeet(Millwright::FJoinery& Out,Kind K,const double* Drops)
{
    using namespace Millwright;
    const bool Rotary=K==Kind::Crank || K==Kind::Generator;
    if (!Drops || (!Rotary && K!=Kind::Switch && K!=Kind::Lamp)) return;
    double Sill=Rotary ? 4.6 : 3.4;
    for (int I=0;I<4;++I)
    {
        if (!std::isfinite(Drops[I]) || Drops[I]<0.) return;
        Sill=std::min(Sill,.74*Drops[I]);
    }
    const double HalfX=Rotary ? (K==Kind::Crank ? 47. : 45.) : 18.;
    const double HalfY=Rotary ? 25. : 17.;
    const double Shoe=Rotary ? 8. : 6.;
    const double TrackY=HalfY-Shoe*.5;
    const double FootX=HalfX-Shoe*.5;
    const double Front=Rotary ? -35. : -13.;
    const double Back=Rotary ? 35. : 11.5;
    const double Rise=Rotary ? 6.4 : 4.6;
    const double Post=Rotary ? 9. : 6.4;
    const FVector X=FVector::ForwardVector,Y=FVector::RightVector,Z=FVector::UpVector;
    const FLinearColor Band=K==Kind::Generator ? Millwright::Copper : K==Kind::Lamp ? Bronze : Enamel;

    // Long oak runners sit over individually shod feet. Keep the metal
    // soles on the sampled ground even when the four cuts differ.
    for (int I=0;I<4;++I)
    {
        const double U=I<2 ? -FootX : FootX;
        const double V=I%2 ? TrackY : -TrackY;
        const FVector Base(U,V,-Drops[I]);
        const double Cut=Drops[I]-Sill;
        if (Cut<=.001) continue;
        const double Iron=std::min(1.65,Cut*.55);
        Out.Rail(Base,Base+Z*Iron,Shoe,Shoe,Gunmetal);
        Out.Rail(Base+Z*(Iron*.9),{U,V,-Sill+.08},Shoe-.8,Shoe-.8,Grain(Heart,I));
    }
    for (double Side:{-1.,1.})
    {
        const double V=TrackY*Side;
        const double Depth=std::max(.35,Sill);
        Out.Rail({-HalfX,V,-Depth*.5},{HalfX,V,-Depth*.5},Shoe-.4,Depth,Oak,Y);
    }
    // Cross rails with two exposed through bolts apiece.
    for (double U:{Front,Back})
    {
        Out.Rail({U,-HalfY,Rise*.5},{U,HalfY,Rise*.5},Post+1.,Rise,Heart);
        for (double Side:{-1.,1.})
        {
            const FVector Bolt(U,TrackY*Side,Rise);
            Out.Rail(Bolt-Z*.12,Bolt+Z*.55,3.6,3.6,Gunmetal);
            Out.Rail(Bolt+Z*.47,Bolt+Z*1.38,1.95,1.95,Bronze);
        }
    }

    // Two front stays meet the mast below the swept discs. The transverse
    // knees pick up lateral load at the rear rail, leaving both sides open.
    const double Crown=Rotary ? 88. : 111.;
    const double Brace=Rotary ? 5.4 : 3.6;
    Out.Rail({Back,0.,Rise-.3},{Back,0.,Crown},Post,Post+2.,Oak);
    for (double Side:{-1.,1.})
    {
        Out.Rail({Front,Side*(TrackY-4.),Rise-.3},{Back,Side*Post*.43,Rotary ? 63. : 44.},
            Brace,Brace,Grain(Oak,Side*2.),Y);
        Out.Rail({Back,Side*(TrackY-3.),Rise-.3},{Back,Side*Post*.47,Rotary ? 31. : 24.},
            Post*.62,Brace,Heart);
    }
    // Forged collars bridge the brace tenons. The copper and enamel
    // finishes repeat the materials on their corresponding instruments.
    for (double H:{Rise+1.2,Rotary ? 64. : 45.,Crown-3.})
    {
        Out.Rail({Back,0.,H-1.15},{Back,0.,H+1.15},Post+1.1,Post+3.1,Gunmetal);
        const FVector Head(Back-.5*Post-.5,0.,H);
        Out.Rail(Head,Head-X*.82,1.8,1.8,Bronze,Y);
    }
    if (!Rotary)
    {
        // The back of the instrument flange is X=7. Two narrow fixing
        // straps meet it behind the case without obscuring either post.
        for (double H:{96.,108.})
        {
            Out.Rail({7.8,-8.,H},{7.8,8.,H},1.8,3.4,Enamel);
            for (double Side:{-1.,1.})
                Out.Rail({8.5,Side*6.1,H},{9.7,Side*6.1,H},1.65,1.65,Bronze,Y);
        }
        Out.Rail({Back,0.,Crown-.2},{Back,0.,Crown+1.},Post+1.7,Post+3.7,Band);
        return;
    }

    // Bearing at (35,0,102). The broad rear flange reaches down to
    // Z=92 while the forward bush reaches Z=95.05. Seat both steps.
    Out.Rail({35.5,-10.,90.},{35.5,10.,90.},10.,4.3,Gunmetal);
    Out.Rail({31.1,0.,93.50},{37.8,0.,93.50},7.8,3.3,Band,Y);
    for (double Side:{-1.,1.})
    {
        Out.Rail({35.,Side*7.6,91.8},{35.,Side*7.6,93.1},2.3,2.3,Bronze);
        if (K!=Kind::Generator) continue;
        // The insulated binding posts are stationary. Slim iron legs
        // land under their collars ahead of the rotor, clear of the hub.
        Out.Rail({Front,Side*10.,Rise-.2},{Front,Side*8.,100.25},2.35,2.65,Enamel);
        Out.Rail({Front-1.4,Side*8.,100.},{Front+1.6,Side*8.,100.},3.5,1.75,Gunmetal,Y);
    }
}
}
