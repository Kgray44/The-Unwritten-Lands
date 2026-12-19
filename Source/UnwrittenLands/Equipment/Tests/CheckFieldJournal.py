"""Check a private FieldJournalProbe record against its first shot and later editor restart."""
import argparse
import math
from pathlib import Path
import re
import struct

from AuditFieldWalk import evidence, png_size

# Scalars only, per FieldDetails.cpp. Digest checks run natively at both ends.
record = struct.Struct("<II32s32s4Iq16sB6d5difii diB")
weather = struct.Struct("<dfdd")
sighting = struct.Struct("<IIIB")
manual = struct.Struct("<HH")
format_info = struct.Struct("<BiiB")


def decode(data, ident):
    assert record.size+32<=len(data)<=512
    tag,version,name,image,*numbers = record.unpack_from(data)
    assert tag==0x46434D31 and version in (1,2,3) and any(name) and any(image)
    assert "".join(f"{v:08X}" for v in numbers[:4])==ident.upper()
    ticks,world,detail = numbers[4:7]
    assert 0<ticks<=3155378975999999999 and detail in (0,1,2)
    assert all(map(math.isfinite,numbers[7:]))
    width,mm,iris,focus,bias,kelvin,angle,x,y,seconds,count,climate = numbers[13:]
    assert width==36. and 24<=mm<=200 and 1.8<=iris<=16 and 30<=focus<=1000000
    assert -5<=bias<=5 and (kelvin==0 or 2000<=kelvin<=12000)
    assert 0<x<=8192 and 0<y<=8192 and x*y<=9*1024**2
    assert (seconds==count==0) or (0<seconds<=30 and 2<=count<=241)
    end=record.size+weather.size*climate
    assert climate in (0,1)
    with_dials=version==2
    source=x
    if version==3:
        assert len(data)>=end+format_info.size+32 and seconds==count==0
        shape,source,height,with_dials=format_info.unpack_from(data,end)
        end+=format_info.size
        assert 1<=shape<=4 and with_dials in (0,1)
        assert 0<source<=8192 and 0<height<=8192 and source*height<=9*1024**2
        a,b=((3,2),(4,3),(1,1),(16,9))[shape-1]
        assert x*b==a*y and x<=source and y<=height and (x+a>source or y+b>height)
    assert abs(angle-math.degrees(2*math.atan(18*x/(source*mm))))<.001
    tail=end+(manual.size if with_dials else 0)
    if len(data)!=tail+32:
        assert len(data)==tail+sighting.size+32 and any(world) and seconds==count==0
        marker,habitat,member,kind=sighting.unpack_from(data,tail)
        assert marker==0x31534346 and habitat>0 and kind<10  # Wilds catalogue in this revision
    if with_dials:
        rate,iso=manual.unpack_from(data,end)
        assert rate in (1,2,4,8,15,30,60,125,250,500,1000,2000,4000,8000)
        assert iso in (50,100,200,400,800,1600,3200,6400,12800)
        assert seconds==count==0
    if climate:
        fields = weather.unpack_from(data,record.size)
        assert all(map(math.isfinite,fields)) and fields[0]>=0 and 0<=fields[1]<=1
    return (x,y),(mm,angle,focus,iris,bias,kelvin)


def verify(text,saved,restarted):
    assert "FIELD_WALK PASS" in text and text.count("FIELD_JOURNAL fixture=")==1
    folder = saved/"Screenshots"/"WindowsEditor"
    prints = evidence(text,folder)
    verify_record(text,saved,restarted,[photo[0] for photo in prints])


def verify_record(text,saved,restarted,files):
    assert "FIELD_WALK PASS" in text and text.count("FIELD_JOURNAL fixture=")==1
    ident,name,size = re.findall(r"FIELD_JOURNAL fixture=([0-9A-Fa-f]{32}) file=(ScreenShot\d{5}\.png) bytes=(\d+)",text)[0]
    assert files[0].name==name
    root = saved/"Automation"/"FieldCamera"
    path = root/(ident+".bin")
    assert not path.is_symlink() and path.resolve().parent==root.resolve()
    assert path.stat().st_size==int(size)<=512
    pixels,lens = decode(path.read_bytes(),ident)
    assert png_size(files[0])==pixels
    logged = re.search(r"FIELD_LENS mm=([\d.]+) horizontal=([\d.]+) focusCm=([\d.]+) f=([\d.]+) bias=([-\d.]+) kelvin=(\d+)",text)
    assert logged and all(abs(a-float(b))<.051 for a,b in zip(lens,logged.groups()))
    rows = re.findall(r"FIELD_DETAILS valid=(\d) bytes=(\d+) recent=(\d+)",text)
    assert len(rows)==len(files) and all(ok=="1" and int(total)<=512 and int(n)==min(16,i+1)
                                          for i,(ok,total,n) in enumerate(rows))
    print("PASS first photo, optical values, resolution and",len(rows),"native detail checks")
    if restarted is not None:
        assert "-FieldReopen="+ident in restarted and "-FieldLeaf="+name in restarted
        assert not re.search("FIELD_WALK (FAIL|DEFER)|Fatal error|Ensure condition failed|LogPython: Error:",restarted)
        assert "FIELD_WALK PASS" in restarted and "FIELD_JOURNAL fixture=" not in restarted
        bytes_out, = re.findall(r"FIELD_JOURNAL reopened=1 matched=1 staleRejected=1 exportPixelsVerified=1 bytes=(\d+)",restarted)
        assert 0<int(bytes_out)<=32*1024**2
        print("PASS separate editor read and image-only PNG round trip in memory",bytes_out)
    else:
        print("Reopen in another leased editor run with -FieldReopen="+ident,"-FieldLeaf="+name)


if __name__=="__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("log",type=Path)
    p.add_argument("saved",type=Path)
    p.add_argument("--restart",type=Path)
    args = p.parse_args()
    def read(file):
        return file.read_text(encoding="utf-8-sig",errors="replace")
    verify(read(args.log),args.saved,read(args.restart) if args.restart else None)
