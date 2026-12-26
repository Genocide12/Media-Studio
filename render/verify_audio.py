"""Reject clips with missing, silent, clipped-off or truncated sound."""
import array
import json
import math
import subprocess as sp
import sys

file, seconds = sys.argv[1], float(sys.argv[2])
streams = json.loads(sp.check_output(['ffprobe','-v','error','-show_streams','-of','json',file]))['streams']
for kind in ['video', 'audio']:
    tracks = [s for s in streams if s['codec_type']==kind]
    if len(tracks)!=1 or abs(float(tracks[0]['duration'])-seconds)>.05:
        raise SystemExit('Missing or wrong duration: ' + kind)
    if kind=='audio' and not tracks[0]['disposition']['default']:
        raise SystemExit('Audio must play by default')
sr = 16000
raw = sp.check_output(['ffmpeg','-v','error','-xerror','-i',file,'-map','0:a:0','-ac','1','-ar',str(sr),'-f','s16le','-'])
data = array.array('h',raw)
if sys.byteorder!='little':
    data.byteswap()
if len(data) < (seconds-.05)*sr:
    raise SystemExit('Incomplete audio')
for k in range(int(seconds)):
    rms = math.sqrt(sum(x*x for x in data[k*sr:(k+1)*sr])/sr)
    db = 20 * math.log10(max(.000001, rms/32768))
    print('%02ds: %.1f dBFS' % (k,db))
    if db < -52:
        raise SystemExit('Silent interval')
