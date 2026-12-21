"""War Horse by vinish.dev, CC BY 4.0, adapted for UE 5.9."""
import unreal,hashlib
from pathlib import Path
src=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))/'ArtSource/Warhorse.glb'
assert hashlib.sha256(src.read_bytes()).hexdigest()=='9a7081718a683712e8533c70040536f383c774ff8431de13d94dba6a7fddb732'
folder='/Game/BBAEBIUS/Generated/Warhorse'
task=unreal.AssetImportTask()
task.set_editor_property('filename',str(src))
task.set_editor_property('destination_path',folder)
task.set_editor_property('automated',True)
task.set_editor_property('replace_existing',False)
task.set_editor_property('save',True)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
unreal.EditorAssetLibrary.save_directory(folder,only_if_is_dirty=False,recursive=True)
for p in unreal.EditorAssetLibrary.list_assets(folder, recursive=True):
    item=unreal.EditorAssetLibrary.load_asset(p)
    kind=item.get_class().get_name()
    if kind in ('SkeletalMesh','Skeleton','AnimSequence','StaticMesh'):
        unreal.log('WARHORSE '+kind+' '+p)
