"""Encode a deterministic genuine OpenGL demo; stream raw frames, never store gigabytes."""
from pathlib import Path
import subprocess,shutil,argparse,json
root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser()
parser.add_argument('--exe',type=Path,default=root/'build/bin/week14_srs.exe')
parser.add_argument('--output',type=Path,default=Path(__file__).parent/'demo.mp4')
args=parser.parse_args()
ffmpeg=shutil.which('ffmpeg');ffprobe=shutil.which('ffprobe')
if not ffmpeg or not ffprobe: raise SystemExit('ffmpeg and ffprobe must be on PATH')
args.output.parent.mkdir(parents=True,exist_ok=True)
logs=Path(__file__).parent/'verification';logs.mkdir(exist_ok=True)
with (logs/'video-render.log').open('wb') as renderlog,(logs/'video-encode.log').open('wb') as encodelog:
    encoder=subprocess.Popen([ffmpeg,'-y','-f','rawvideo','-pixel_format','rgb24','-video_size','1280x800',
        '-framerate','24','-i','pipe:0','-an','-c:v','libx264','-preset','fast','-crf','19',
        '-pix_fmt','yuv420p','-movflags','+faststart',str(args.output)],stdin=subprocess.PIPE,stderr=encodelog)
    renderer=subprocess.Popen([str(args.exe.resolve()),'--video-raw'],stdout=encoder.stdin,stderr=renderlog)
    encoder.stdin.close()
    render_result=renderer.wait();encode_result=encoder.wait()
if render_result or encode_result: raise SystemExit(f'render={render_result}, encode={encode_result}; inspect verification logs')
metadata=json.loads(subprocess.check_output([ffprobe,'-v','error','-show_entries',
    'format=duration,size:stream=codec_name,width,height,r_frame_rate,nb_frames','-of','json',str(args.output)]))
(logs/'video-metadata.json').write_text(json.dumps(metadata,indent=2),encoding='utf-8')
stream=metadata['streams'][0]
assert stream['width']==1280 and stream['height']==800 and stream['nb_frames']=='864'
assert abs(float(metadata['format']['duration'])-36)<.05
print(f'PASS: {args.output}, 36 seconds, 864 genuine OpenGL frames, 1280x800, H.264')
