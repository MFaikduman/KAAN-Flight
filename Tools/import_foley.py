import unreal as u
from pathlib import Path
base=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Intermediate'/'Foley'
names=sorted(p.stem for p in base.glob('*.wav'))
assert len(names)==23
tasks=[]
for name in names:
 t=u.AssetImportTask()
 for k,v in dict(filename=str(base/(name+'.wav')),destination_path='/Game/Flight',automated=True,save=True,replace_existing=True).items():t.set_editor_property(k,v)
 tasks.append(t)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for name in names:
 s=u.EditorAssetLibrary.load_asset('/Game/Flight/'+name)
 assert s and s.get_editor_property('duration')>.5
 s.set_editor_property('looping',name in ('AirBuffet','JetField','core','intake','wind','cabin','road','rain','air','Turbine','Slipstream'))
 if hasattr(u.SoundWaveLoadingBehavior,'RETAIN_ON_LOAD'):
  s.set_editor_property('loading_behavior',u.SoundWaveLoadingBehavior.RETAIN_ON_LOAD)
 u.EditorAssetLibrary.save_loaded_asset(s,False)
 u.log('RELEASE_SOUND '+name+' '+str(s.get_editor_property('duration')))
u.log('RELEASE_READY')
