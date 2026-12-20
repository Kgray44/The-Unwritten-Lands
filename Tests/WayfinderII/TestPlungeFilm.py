from unittest import TestCase
from PlungeFilm import COUNT, events, frames
from SurveyWalk import route


class Film(TestCase):
    def test_hold(self):
        trial=events()
        times=[n for n,key in trial if key=='Shot']
        self.assertEqual(times,list(range(6435,6507)))
        ordinary=','.join(f"{n-(COUNT if n>times[-1] else 0)}:{key}" for n,key in trial if key!='Shot')
        self.assertEqual(ordinary,route([232,204,17437],True,True,True,True,True,True))

    def test_order(self):
        lines=[]
        image=97
        for frame,cmd in events():
            lines.append(f'CSVEvent "CsvExecCommand : {cmd}" [Frame {frame}]')
            if cmd=='Shot':
                lines.append(f'Tracing Screenshot "ScreenShot{image:05}" taken with size: 1280 x 720')
                image+=1
        for i in [4,13,26,31,38,47,60,65,72,81,94,171]:
            lines.append(f'PROVINCE_PHOTO saved=1 file=ScreenShot{i:05}.png')
        sample='\n'.join(lines)
        files=frames(sample)
        self.assertEqual(len(files),72)
        self.assertEqual(files[-1],'ScreenShot00168.png')
        for old,changed in [('ScreenShot00132','ScreenShot00131'),('1280 x 720','1920 x 1080'),
                            ('Shot" [Frame 6437]','Shot" [Frame 6440]'),('ScreenShot00094','ScreenShot00097'),
                            ('Genesis.BookRoute HoldLeft','Genesis.BookRoute HoldRight'),
                            ('Tracing Screenshot "ScreenShot00097"','missing')]:
            with self.assertRaises((AssertionError,ValueError)):
                frames(sample.replace(old,changed,1))
