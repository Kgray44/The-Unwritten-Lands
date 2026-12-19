#pragma once

namespace GrappleGround
{
// T01 is a light, fixed catch only. Never infer a safe lifting load from
// terrain colour or this profile. Heights are relative to the impact in cm.
struct Profile
{
    double Bedrock, NormalZ, Approach, Fore, Heel, Back, Left, Right;
    bool Seats() const
    {
        // A descending face toward the shot, a break in slope and a dry
        // shelf behind the hook. Reject continuous ramps and narrow spikes.
        return Bedrock>=.25 && Bedrock<=1. && NormalZ>=.40 && NormalZ<=.88 &&
            Approach>=.16 && Approach<=1.001 && Fore>=-180. && Fore<=-46. &&
            Heel>=-6. && Heel<=23. && Back>=-8. && Back<=40. &&
            Back-Heel>=-21. && Back-Heel<=26. && -Fore-Back>=10. &&
            Left-Heel>=-14. && Left-Heel<=14. && Right-Heel>=-14. && Right-Heel<=14.;
    }
};
}
