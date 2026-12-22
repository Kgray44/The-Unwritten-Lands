import hashlib,os,subprocess,sys,tempfile,unittest
from pathlib import Path
import SnapshotIncremental as S
class SnapshotTests(unittest.TestCase):
    def test_content_and_attributes(self):
        with tempfile.TemporaryDirectory() as t:
            root=Path(t).resolve();(root/'Source').mkdir();(root/'Content/UnwrittenLands').mkdir(parents=True)
            a=root/'Source/a.cpp';a.write_bytes(b'int a;\n');b=root/'Source/b.cpp';b.write_bytes(b'changed');c=root/'Content/UnwrittenLands/a.uasset';c.write_bytes(b'asset')
            def blob(x):return hashlib.sha1(f'blob {len(x)}\0'.encode()+x).hexdigest()
            i=[S.Entry(b'Source/a.cpp',blob(a.read_bytes()),b'100644'),S.Entry(b'Source/b.cpp',blob(b'original'),b'100644'),S.Entry(b'Content/UnwrittenLands/a.uasset','0'*40,b'100644'),S.Entry(b'../outside',blob(b''),b'100644')]
            tags={e.name:{k:b'unspecified' for k in S.ATTRS} for e in i};tags[i[2].name][b'filter']=b'lfs';tags[i[2].name][b'text']=b'unset'
            lfs={i[2].name:hashlib.sha256(c.read_bytes()).hexdigest()};before=a.stat().st_mtime_ns
            changed,keep,n=S.select(root,i,tags,lfs,'sha1',True)
            self.assertEqual(changed,[i[1].name,i[3].name]);self.assertEqual([e.name for e,_,_ in keep],[i[0].name,i[2].name]);self.assertEqual(n,a.stat().st_size+c.stat().st_size);self.assertEqual(before,a.stat().st_mtime_ns)
            tags[i[0].name][b'eol']=b'crlf';self.assertIn(i[0].name,S.select(root,i,tags,lfs,'sha1',True)[0]);self.assertIn(i[0].name,S.select(root,i,tags,lfs,'sha1',False)[0]);c.write_bytes(b'bad');self.assertIn(i[2].name,S.select(root,i,tags,lfs,'sha1',True)[0])
    def test_real_git_checkout_preserves_untouched_timestamp(self):
        with tempfile.TemporaryDirectory() as t:
            root=Path(t).resolve();repo=root/'repo';snapshot=root/'snapshot';repo.mkdir();snapshot.mkdir();(repo/'Source').mkdir();(snapshot/'Source').mkdir()
            (repo/'Source/a.cpp').write_bytes(b'const int a=1;\n');(repo/'Source/b.cpp').write_bytes(b'const int b=2;\n');(snapshot/'Source/a.cpp').write_bytes((repo/'Source/a.cpp').read_bytes());(snapshot/'Source/b.cpp').write_bytes(b'stale')
            old=os.getcwd()
            try:
                os.chdir(repo);subprocess.run(['git','init','-q'],check=True);subprocess.run(['git','config','core.autocrlf','false'],check=True);subprocess.run(['git','add','.'],check=True)
                mtime=(snapshot/'Source/a.cpp').stat().st_mtime_ns
                keep,changed,_=S.checkout(snapshot,dict(os.environ),{});self.assertEqual((keep,changed),(1,1));self.assertEqual((snapshot/'Source/a.cpp').stat().st_mtime_ns,mtime);self.assertEqual((snapshot/'Source/b.cpp').read_bytes(),(repo/'Source/b.cpp').read_bytes())
            finally:os.chdir(old)
if __name__=='__main__':unittest.main()
