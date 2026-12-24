"""UE5.9 RequiredArgs has overloads from zero through five required arguments.

Count top-level C++ arguments, including nested lambda/aggregate delimiters,
rather than line grep. Existing custom Compass native widget construction
must never exceed the engine's five-argument bound. Source-only guard.
"""
import re
import unittest
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]/"Source"/"UnwrittenLands"
FILES=sorted(set(
    list((ROOT/"UI").glob("Compass*.cpp"))+list((ROOT/"UI").glob("Compass*.h"))+
    list((ROOT/"UI").glob("WayfinderCompass*.cpp"))+
    [ROOT/"UI"/name for name in ("WayfinderCreation.cpp","WayfinderStyle.cpp","WayfinderManuscriptFont.h")]+
    list((ROOT/"CompassNative").glob("*.cpp"))+list((ROOT/"CompassNative").glob("*.h"))))
TOKEN=re.compile(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'')
MACRO=re.compile(r'\b(SNew|SAssignNew|SArgumentNew)\s*\(')


def strip_tokens(text):
    # Preserve newlines and character offsets for precise failure locations.
    return TOKEN.sub(lambda m:re.sub(r"[^\n]"," ",m[0]),text)


def constructions(text):
    clean=strip_tokens(text)
    for call in MACRO.finditer(clean):
        stack=["("];parts=[];begin=call.end()
        for index in range(begin,len(clean)):
            c=clean[index]
            if c in "([{":stack.append(c)
            elif c in ")]}":
                if not stack or stack[-1]!="([{"[")]}".index(c)]:raise AssertionError("Unbalanced constructed expression")
                stack.pop()
                if not stack:
                    parts.append(text[begin:index].strip());break
            elif c=="," and len(stack)==1:
                parts.append(text[begin:index].strip());begin=index+1
        else:raise AssertionError("Unclosed Slate construct")
        # SArgumentNew adds FArguments before WidgetType; SAssignNew similarly
        # adds the exposed destination. Count only caller's required arguments.
        skip=1 if call[1]=="SNew" else 2
        yield text.count("\n",0,call.start())+1,parts[skip-1],len(parts)-skip


class RequiredArgs(unittest.TestCase):
    def test_regression_arity(self):
        good="SNew(SWidget,(FAppearance{1,2,3,4,5,6,7})); SAssignNew(Result,SWidget,A,B,C,D,E)"
        self.assertEqual([r[2] for r in constructions(good)],[1,5])
        bad="SNew(SWidget,A,B,C,D,E,F,G)"
        self.assertEqual([r[2] for r in constructions(bad)],[7])
        nested='SNew(SWidget,TFunction<int()>([x,y]{return f(x,y);}),2,3); // SNew(Bad,A,B,C,D,E,F)'
        self.assertEqual([r[2] for r in constructions(nested)],[3])

    def test_entire_compass_surface(self):
        all_calls=[];excess=[]
        for path in FILES:
            for line,widget,count in constructions(path.read_text(encoding="utf-8")):
                all_calls.append((path.name,line,widget,count))
                if count>5:excess.append((path.name,line,widget,count))
        self.assertGreater(len(all_calls),100)
        self.assertFalse(excess,f"UE5.9 RequiredArgs exceeds five: {excess}")
        self.assertEqual([(w,n) for _,_,w,n in all_calls if w in ("SCompassPaper","SCompassActionInk")],
                         [("SCompassActionInk",1),("SCompassPaper",1)])
        print(f"Audited {len(all_calls)} Slate constructions across {len(FILES)} Compass source files; max required args={max(x[3] for x in all_calls)}")


if __name__=="__main__":unittest.main()
