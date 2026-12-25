import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class WaterScope(unittest.TestCase):
    def test_nested_prefix_and_strict_owner(self):
        code=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
        self.assertIn('WayfinderTest-Studio-Coverage-WaterAB-SurfaceReadback-',code)
        self.assertIn('LocalSpectrum!=LocalAirWitness',code)
        self.assertIn('!FixedWaterWeather||!ExactWaterWeather||OtherWaterTrial',code)
        self.assertIn('else if(FixedWaterWeather||LocalSpectrum||LocalAirWitness||OtherWaterTrial)AllowedTarget=false',code)
        self.assertIn('!HasTransport||!HasFixedEV',code)
        self.assertIn('WildwoodStudio::LocalPreviewRequested()',code)
        self.assertIn('MaterialBuffer==TEXT("Specular")',code)
        self.assertIn('VP->GetCurrentBufferVisualizationMode()!=FName(*ActualBuffer)',code)
if __name__=="__main__":unittest.main()
