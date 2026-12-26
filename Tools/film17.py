"""Silent 24 Hz Unreal capture with Blender 5.0."""
import bpy, sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
scene=bpy.context.scene
seq=scene.sequence_editor_create()
def clip(folder,first,end,start):
 images=sorted((root/'Saved'/folder).glob('frame_*.png'))
 assert len(images)==288 and all(p.stem==f"frame_{i:04d}" and p.stat().st_size>10000 for i,p in enumerate(images))
 cut=images[first:end]
 strip=seq.strips.new_image(folder+str(first),str(cut[0]),channel=1,frame_start=start)
 for path in cut[1:]:strip.elements.append(path.name)
 strip.frame_final_duration=len(cut)
 return start+len(cut)
cursor=clip('ValleyCapture',0,288,1)
first,second=70,159
scene.frame_start=1
scene.frame_end=cursor-1
scene.view_settings.view_transform='Standard'
r=scene.render
r.resolution_x=1920
r.resolution_y=1080
r.resolution_percentage=100
r.fps=24
r.use_sequencer=True
if hasattr(r.image_settings,'media_type'):r.image_settings.media_type='VIDEO'
else:r.image_settings.file_format='FFMPEG'
r.ffmpeg.format='MPEG4'
r.ffmpeg.codec='H264'
r.ffmpeg.constant_rate_factor='HIGH'
r.ffmpeg.ffmpeg_preset='GOOD'
r.ffmpeg.audio_codec='NONE'
r.filepath=sys.argv[-1]
bpy.ops.render.render(animation=True)
clip=bpy.data.movieclips.load(r.filepath)
print('VIDEO17_OK',clip.frame_duration,clip.size[:],clip.fps)
assert clip.frame_duration==288 and tuple(clip.size)==(1920,1080) and round(clip.fps)==24
