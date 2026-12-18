"""Read the actual UE stand fixture log, unedited captures and optional stereo proof."""
import argparse
import array
import re
import struct
import sys
from pathlib import Path

def require(ok, what):
    if not ok:
        raise ValueError(what)

def inspect(log, shots, pcm=None, expected_voices=None):
    data = log.read_text('utf-8', errors='replace')
    banks = re.findall(r'ARENA_CUES instruments=(\d+) voices=(\d+) rate=(\d+)', data)
    require(len(banks) == 1 and banks[0][0] == '23' and banks[0][2] == '48000', 'instrument bank')
    if expected_voices is not None:
        require(int(banks[0][1]) == expected_voices, 'voice count')
    if 'ARENA_STANDS ' in data:
        require('ARENA_STANDS loaded=1 size=' in data, 'stand recording bank failed to bind')
        points = re.findall(r'ARENA_STANDS frame=(\d+) (.+)', data)
        require([n for n,_ in points] == ['736','1680','2448'], 'missing or duplicate stand samples')
        before, centre, win = [dict((k,int(v)) for k,v in re.findall(r'(\w+)=(\d+)', row))
                               for _,row in points]
        require(before['boo']>0 and before['protest']>0 and before['win']==0, 'rim jeers')
        require(centre['boo']>before['boo'] and centre['win']==0, 'centre jeers')
        require(all(win[k]>0 for k in ('rise','win','whoop','clap','murmur')), 'victory layering')
        require(0 < win['active'] <= 10,'excess or silent stand voices')
        print('Recorded stand playback, rim and centre jeers, applause and victory validated')
    end = re.findall(r'ARENA_STAND_END ([^\r\n]+)', data)
    require(len(end) == 1 and 'STAND_FAIL' not in data, 'stand run failed or incomplete')
    fields = {k:int(v) for k,v in re.findall(r'([a-z]+)=(\d+)', end[0])}
    expected = dict(failures=0, png=525 if pcm else 32, samples=840000 if pcm else 0,
                    jeer=2, king=2, throw=1, landing=1, wall=1, roll=1, rest=1,
                    hits=4, parry=1, counter=1, streak=1, win=1)
    for key,value in expected.items():
        require(fields.get(key) == value, f'{key} expected {value}, got {fields.get(key)}')
    events = re.findall(r'STAND_EVENT frame=(\d+) serial=(\d+) bout=(\d+) kind=(\d+) at=([\d.]+)', data)
    require(len(events) == 9, 'missing or duplicate events')
    serials = [int(e[1]) for e in events]
    require(sorted(set(serials)) == serials, 'non-increasing event serial')
    require([int(e[3]) for e in events[:6]] == [1,2,3,4,1,4], 'wrong pressure sequence')
    require(events[1][2] == events[2][2] and events[1][2] != events[5][2], 'stone crossed a scene cut')
    for event,when in zip(events[:6], (7,10.5,11.7,14,7,14)):
        require(abs(float(event[4])-when) <= (0.28 if when == 11.7 else 0.05), 'event timing')
    frames = sorted(shots.rglob('*.png'))
    require(len(frames) == fields['png'], f'total captures {len(frames)}')
    for path in frames:
        with path.open('rb') as stream:
            header = stream.read(24)
        require(header[:8] == b'\x89PNG\r\n\x1a\n' and len(header)==24, path.name)
        w,h = struct.unpack('>II',header[16:])
        require(w>=1280 and h>=720, 'undersized image')
    if pcm:
        require([int(x.stem) for x in frames] == list(range(525)), 'film frame gap')
        wave = array.array('h')
        wave.frombytes(pcm.read_bytes())
        if sys.byteorder=='big':
            wave.byteswap()
        require(len(wave) == 2*fields['samples'], 'audio drift')
        peak = max(map(abs,wave))
        require(800 < peak < 32767, 'silence or clipping')
        require(any(a!=b for a,b in zip(wave[::2],wave[1::2])), 'stereo lost')
        print(f'48 kHz stereo {len(wave)//2} frames, peak {peak}')
    print(f"UE stand {fields['png']} captures, 9 events, 23 instruments, {banks[0][1]} voice rows")

if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('log', type=Path)
    parser.add_argument('shots', type=Path)
    parser.add_argument('--pcm', type=Path)
    parser.add_argument('--voices', type=int)
    args = parser.parse_args()
    inspect(args.log, args.shots, args.pcm, args.voices)
