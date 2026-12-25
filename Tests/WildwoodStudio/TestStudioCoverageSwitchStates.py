"""Guard all assembled numeric switch labels; nested independent switches
may reuse state values, but one actual C++ switch cannot."""
from pathlib import Path
import re,unittest
ROOT=Path(__file__).resolve().parents[2]
SOURCE=ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp'

def mask_literals(text):
    # Preserve length/line numbers. This file uses ordinary C++ quoted strings
    # (including UE TEXT wrappers), comments and character literals.
    pattern=r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\''
    return re.sub(pattern,lambda m:''.join('\n' if ch=='\n' else ' ' for ch in m.group()),text)

def matching(text,start,opening,closing):
    depth=0
    for i in range(start,len(text)):
        if text[i]==opening:depth+=1
        elif text[i]==closing:
            depth-=1
            if depth==0:return i
    raise ValueError('Unbalanced switch scope')

def duplicates(source):
    text=mask_literals(source);scopes=[]
    for m in re.finditer(r'\bswitch\s*\(',text):
        end=matching(text,m.end()-1,'(',')');body=re.match(r'\s*\{',text[end+1:]);
        if not body:raise ValueError('Unbraced switch requires explicit parser review')
        start=end+body.end();stop=matching(text,start,'{','}');scopes.append((start,stop,{}))
    conflicts=[]
    for m in re.finditer(r'\bcase\s+([+-]?\d+)\s*:',text):
        active=[x for x in scopes if x[0]<m.start()<x[1]]
        if not active:raise ValueError('Numeric case without parsed switch')
        _,_,seen=max(active,key=lambda x:x[0]);value=int(m[1]);line=text.count('\n',0,m.start())+1
        if value in seen:conflicts.append((value,seen[value],line))
        else:seen[value]=line
    return conflicts

class CoverageSwitchState(unittest.TestCase):
    def test_no_duplicate_in_assembled_actual_source(self):
        code=SOURCE.read_text(encoding='utf8');self.assertEqual(duplicates(code),[])
        self.assertEqual(len(re.findall(r'\bcase\s+110\s*:',code)),1)
        for state in (210,211,212):self.assertEqual(len(re.findall(r'\bcase\s+'+str(state)+r'\s*:',code)),1)
        self.assertIn('DirectKeyStudy&&Region==0){ReviewIndex=210;',code)
        self.assertIn('ReviewIndex=211;ReviewAt=Now+.8;',code)
        self.assertIn('Shot(TEXT("Shaft"));ReviewIndex=212;',code)
    def test_nested_independent_switches_and_duplicate_detection(self):
        self.assertEqual(duplicates('switch(x){case 110: switch(y){case 110:break;} break;case 112:break;}'),[])
        self.assertEqual(duplicates('switch(x){case 110:break;\ncase 110:break;}'),[(110,1,2)])
        self.assertEqual(duplicates('switch(x){case 110: const char* s="case 110:"; /* case 110: */ break;}'),[])
if __name__=='__main__':unittest.main()
