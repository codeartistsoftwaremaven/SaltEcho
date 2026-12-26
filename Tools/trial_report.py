"""Offline counts, one final consented JSON per play. Never output file names."""
import argparse
import json
import math
from pathlib import Path
from statistics import median

FIELDS = set("version group activeSeconds runs uninterrupted secondsToDescent firstSeenSeconds".split())
MARKS = set(("restart preview innerBell chart surfaceCard firstLiftHint chartExit liftReady "
             "descent city gate home promise homeRebuilt mill millRebuilt bothRebuilt "
             "ledger signal ninthShown ending journalAtEnd").split())

def validate(d):
    def seconds(n):
        return type(n) in (float, int) and 0 <= n < 1e8 and math.isfinite(n)
    if not isinstance(d, dict) or set(d) != FIELDS or d['version'] != '0.9.2' or d['group'] not in ('A','B'):
        return False
    marks = d['firstSeenSeconds']
    if not isinstance(marks,dict) or not marks.keys() <= MARKS or not seconds(d['activeSeconds']):
        return False
    if not all(seconds(t) and t <= d['activeSeconds'] for t in marks.values()):
        return False
    if type(d['runs']) is not int or d['runs'] < 1 or (d['runs'] > 1) != ('restart' in marks):
        return False
    usable = d['runs']==1 and 'preview' not in marks
    if d['uninterrupted'] is not usable:
        return False
    wait = d['secondsToDescent']
    if usable and 'innerBell' in marks and 'descent' in marks:
        return seconds(wait) and abs(marks['descent'] - marks['innerBell'] - wait) < .01
    return wait is None

def rows(records):
    for group in 'AB':
        total = [d for d in records if d['group']==group]
        clean = [d for d in total if d['uninterrupted']]
        bell = [d for d in clean if 'innerBell' in d['firstSeenSeconds']]
        down = [d for d in bell if d['secondsToDescent'] is not None]
        delay = round(median(d['secondsToDescent'] for d in down),1) if down else None
        def count(key):
            return sum(key in d['firstSeenSeconds'] for d in down)
        yield [group,len(total),len(total)-len(clean),len(bell),len(down),delay,
               *map(count,('city','mill','promise','bothRebuilt','ninthShown','ending'))]

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('records',nargs='+',type=Path)
    data=[]
    seen=set()
    for i,p in enumerate(parser.parse_args().records,1):
        try:
            stat=p.stat()
            if stat.st_size>8192: raise ValueError()
            key=(stat.st_dev,stat.st_ino)
            d=json.loads(p.read_text(encoding='utf-8'))
            if key in seen or not validate(d): raise ValueError()
        except (OSError,ValueError,RecursionError):
            parser.error('第 %d 份记录重复或格式有误'%i)
        seen.add(key)
        data.append(d)
    print('组别\t总份数\t预览或重开\t内钟\t下行\t下行中位秒\t崖台\t工坊\t承诺字幕\t双复原\t菱纹字幕\t片尾')
    for row in rows(data):
        print('\t'.join('—' if n is None else str(n) for n in row))
