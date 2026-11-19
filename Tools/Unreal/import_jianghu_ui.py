"""Import the OFL Song font and the authored paper/lacquer HUD textures."""
from pathlib import Path
import unreal

root=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
source=root/'ArtSource/UI'
dest='/Game/Wuxia/UI'
assets=unreal.EditorAssetLibrary
tools=unreal.AssetToolsHelpers.get_asset_tools()
assets.make_directory(dest)

def import_file(filename, factory=None):
    task=unreal.AssetImportTask()
    task.filename=str(source/filename)
    task.destination_path=dest
    task.automated=True
    task.replace_existing=True
    task.replace_existing_settings=True
    task.save=True
    if factory:
        task.factory=factory
    tools.import_asset_tasks([task])
    assert task.imported_object_paths,filename
    return [assets.load_asset(path) for path in task.imported_object_paths]

font_path=dest+'/F_JianghuSong'
font=assets.load_asset(font_path) if assets.does_asset_exist(font_path) else None
if not isinstance(font,unreal.Font):
    factory=unreal.FontFileImportFactory()
    factory.set_editor_property('batch_create_font_asset',unreal.BatchCreateFontAsset.CREATE_IF_NO_FONT_EXISTS)
    imported=import_file('F_JianghuSong.otf',factory)
    candidates=[a for a in imported if isinstance(a,unreal.Font)]
    if not candidates:
        candidates=[assets.load_asset(path) for path in assets.list_assets(dest) if '_Font' in path]
    font=next(a for a in candidates if isinstance(a,unreal.Font))
    if font.get_name()!='F_JianghuSong':
        # The importer keeps the face under the source stem, so use the stable font suffix.
        assert font.get_name()=='F_JianghuSong_Font',font.get_name()
assert font.get_editor_property('font_cache_type')==unreal.FontCacheType.RUNTIME
font.set_editor_property('legacy_font_size',18)
assert assets.save_loaded_asset(font,only_if_is_dirty=False)

for name in ('T_JianghuPaper','T_JianghuLacquer'):
    texture=import_file(name+'.png')[0]
    texture.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    assert assets.save_loaded_asset(texture,only_if_is_dirty=False)
unreal.log('JIANGHU_UI_ASSETS_OK '+font.get_path_name())
unreal.SystemLibrary.quit_editor()
