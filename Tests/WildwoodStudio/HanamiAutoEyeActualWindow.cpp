#include "../../Source/UnwrittenLands/WildwoodStudio/StudioHanamiAutoEyeWindow.h"
#include <cassert>
#include <cstdio>
#include <fstream>
namespace E=WildwoodStudio::AutoEye;
int main(int argc,char** argv){
 assert(argc==3);
 auto Go=[](const char* P,bool Expected){
  std::ifstream in(P);assert(in.good());E::Window Window;E::Observation Sample;unsigned Count=0,Settled=0,Full=0;double Best=1000.;
  while(in>>Sample.Eye>>Sample.Scene>>Sample.Time>>Sample.Exposure>>Sample.Luminance>>Sample.RawMid){
   assert(Window.Add(Sample));++Count;E::Result R;
   if(Window.Measure(.78,1.,R)){++Full;Best=std::min(Best,std::max({R.ExposureSpread/E::ExposureRatio,R.LuminanceSpread/E::LuminanceRatio,R.RawSpread/E::LuminanceRatio}));}
   if(Window.Settled(.78,1.,R))++Settled;
  }
  assert(in.eof()&&Count>=12&&Full>0&&bool(Settled)==Expected);
  std::printf("HANAMI_AUTO_EYE_ACTUAL_LOG_REPLAY samples=%u complete_windows=%u settled_windows=%u best_normalized_gate=%.9f actual_native=0\n",Count,Full,Settled,Best);
 };
 Go(argv[1],true);Go(argv[2],false);
}
