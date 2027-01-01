"""Creates the empty map /Game/City/Maps/L_City. The game mode fills it. Run like CreateTierAssets.py."""
import unreal

PATH = "/Game/City/Maps/L_City"

if unreal.EditorAssetLibrary.does_asset_exist(PATH):
    unreal.log(f"CITYMAP {PATH} already exists")
else:
    world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    if not world or not unreal.EditorLoadingAndSavingUtils.save_map(world, PATH):
        raise RuntimeError(f"Could not create {PATH}")
    unreal.log(f"CITYMAP saved {PATH}")
