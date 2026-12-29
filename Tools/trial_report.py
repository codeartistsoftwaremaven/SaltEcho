"""Offline counts, one final consented JSON per play. Never output file names."""
import argparse
import json
import math
from pathlib import Path
from statistics import median

FIELDS = set("version group activeSeconds runs uninterrupted secondsToDescent firstSeenSeconds".split())
QUAY = ('quayHint','quayStair','quayDeck','quayTally','quayBowl')
MARKS = set(("restart preview innerBell chart surfaceCard firstLiftHint chartExit liftReady "
             "descent city gate home promise homeRebuilt mill millRebuilt bothRebuilt "
             "ledger signal ninthShown ending journalAtEnd").split())

def validate(d):
    def seconds(n):
        return type(n) in (float, int) and 0 <= n < 1e8 and math.isfinite(n)
    if not isinstance(d, dict) or set(d) != FIELDS or d['version'] not in ('0.9.2','0.10.0-preview.1','0.11.0-preview.1','0.12.0-preview.1','0.12.1','0.13.0','0.14.0','0.15.0','0.16.0') or d['group'] not in ('A','B'):
        return False
    marks = d['firstSeenSeconds']
    if not isinstance(marks,dict) or not marks.keys() <= (MARKS.union(QUAY) if d["version"] in ('0.15.0','0.16.0') else MARKS) or not seconds(d['activeSeconds']):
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

def quay_rows(records):
    """First passage before a restart or preview, including abandoned runs."""
    for group in 'AB':
        seen=[item['firstSeenSeconds'] for item in records
              if item['group']==group and item['version'] in ('0.15.0','0.16.0')]
        yield [group,len(seen),*(sum(key in note for note in seen) for key in QUAY)]

def first_attempt_rows(records):
    """Use the existing timestamps. A later restart cannot erase an earlier bell."""
    for group in 'AB':
        reached = down = reset_before_lift = stayed = unclear = 0
        for record in records:
            if record['group'] != group:
                continue
            marks = record['firstSeenSeconds']
            bell = marks.get('innerBell')
            if bell is None:
                continue
            stop = min(marks.get('restart', math.inf), marks.get('preview', math.inf))
            if bell > stop:
                continue
            lift = marks.get('descent', math.inf)
            # The client rounds to 0.1 seconds. Never guess the order of tied events.
            if bell == stop or lift < bell or (stop != math.inf and lift == stop):
                unclear += 1
                continue
            reached += 1
            if lift < stop:
                down += 1
            elif stop == marks.get('restart'):
                reset_before_lift += 1
            else:
                stayed += 1
        yield [group, reached, down, reset_before_lift, stayed, unclear]

def rate_text(reached, down):
    if not reached:
        return '—'
    return '{}/{} ({:.1%})'.format(down, reached, down/reached)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--first-attempt',action='store_true',
                        help='另列首次重开或预览之前的内钟与下行人数')
    parser.add_argument('records',nargs='+',type=Path)
    data=[]
    seen=set()
    args=parser.parse_args()
    for i,p in enumerate(args.records,1):
        try:
            stat=p.stat()
            if stat.st_size>8192: raise ValueError()
            key=(stat.st_dev,stat.st_ino)
            d=json.loads(p.read_text(encoding='utf-8'))
            if key in seen or not validate(d): raise ValueError()
        except (OSError,ValueError,RecursionError):
            parser.error('第 %d 份记录重复或格式有误'%i)
        if data and data[0]['version']!=d['version']:
            parser.error('不同画面版本请分开统计')
        seen.add(key)
        data.append(d)
    print('组别\t总份数\t预览或重开\t内钟\t下行\t下行中位秒\t崖台\t工坊\t承诺字幕\t双复原\t菱纹字幕\t片尾')
    for row in rows(data):
        print('\t'.join('—' if n is None else str(n) for n in row))
    if data and data[0]['version'] in ('0.15.0','0.16.0'):
        print('组别\t首轮记录\t见过提示\t上过石梯\t到过高台\t刻度间\t盐碗间')
        for row in quay_rows(data):
            print('\t'.join(map(str,row)))
    if args.first_attempt:
        print('组别\t首轮内钟\t首轮下行\t下行前重开\t其他未下行\t时序待核（单列）\t首轮下行率')
        for row in first_attempt_rows(data):
            print('\t'.join(map(str,row+[rate_text(row[1], row[2])])))
