import unittest
from pathlib import Path
W=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class Source(unittest.TestCase):
 def test_private_modes_mutually_excluded(self):
  r=(W/'StudioRoute.h').read_text(encoding='utf8');l=(W/'StudioLightingStudy.cpp').read_text(encoding='utf8')
  ec=r.split('inline bool HanamiMeadowEcotoneScope(){',1)[1].split('inline bool HanamiThe8CResearchScope',1)[0]
  ae=l.split('bool AerosolStudyScope(',1)[1].split('void ReadAerosolSource',1)[0]
  self.assertIn('!FParse::Value(Args,TEXT("StudioAtmosphereAerosol=")',ec)
  self.assertIn('FParse::Value(Args,TEXT("StudioHanamiMeadowEcotone=")',ae)
  ray=r.split('inline bool RiverRockDryCommandScope(){',1)[1].split('inline bool ProjectEnabled',1)[0]
  self.assertIn('Reject all other Studio experiment switches',ray)
  local=r.split('inline bool LocalPreviewCommandScope()',1)[1]
  self.assertIn('HanamiAttendedPreviewRequested()||RiverRockDryRequested()||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiMeadowEcotone"))',local)
  self.assertIn('Enabled=false',(W/'StudioRiverRockApproval.h').read_text(encoding='utf8'))
if __name__=='__main__':unittest.main()
