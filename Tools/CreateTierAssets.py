"""Creates or updates /Game/City/Tiers/DA_Tier1 to DA_Tier4.

Run with the editor closed:
  UnrealEditor-Cmd.exe CityGame.uproject -run=pythonscript -script="<path to this file>" -EnablePlugins=PythonScriptPlugin

Values are the estimates from the design spec. Replace them with measured ones and note both in DECISIONS.md.
"""
import unreal

FOLDER = "/Game/City/Tiers"

# name: (map km, vehicles, pedestrians, citizens, night lights, fps)
VALUES = {
    "DA_Tier1": ("Laptop", 2, 600, 200, 20000, 20, 30),
    "DA_Tier2": ("Medium", 4, 2500, 1500, 60000, 150, 60),
    "DA_Tier3": ("High", 6, 8000, 6000, 150000, 500, 60),
    "DA_Tier4": ("Ultra", 8, 20000, 15000, 300000, 500, 60),
}

# Every tier sets every variable, so a switch never depends on the previous tier.
# GI and reflections: 0 none, 1 Lumen. Anti-aliasing: 2 TAA, 4 TSR.
CVARS = {
    "r.DynamicGlobalIlluminationMethod": (0, 1, 1, 1),
    "r.ReflectionMethod":                (0, 1, 1, 1),
    "r.Shadow.Virtual.Enable":           (0, 1, 1, 1),
    "r.Shadow.CSM.MaxCascades":          (3, 4, 4, 4),
    "r.Shadow.MaxCSMResolution":         (1024, 2048, 2048, 4096),
    "r.Nanite":                          (0, 1, 1, 1),
    "r.MegaLights.Allowed":              (0, 0, 1, 1),
    "r.Lumen.HardwareRayTracing":        (0, 0, 0, 1),
    "r.AntiAliasingMethod":              (2, 4, 4, 4),
    "r.ScreenPercentage":                (65, 75, 100, 100),
    "r.Streaming.PoolSize":              (1000, 2000, 4000, 8000),
}


def main():
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    for index, (name, v) in enumerate(VALUES.items()):
        path = f"{FOLDER}/{name}"
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            asset = unreal.EditorAssetLibrary.load_asset(path)
        else:
            factory = unreal.DataAssetFactory()
            factory.set_editor_property("data_asset_class", unreal.CityTierAsset)
            asset = tools.create_asset(name, FOLDER, unreal.CityTierAsset, factory)
        if not asset:
            raise RuntimeError(f"Could not create or load {path}")
        for prop, value in {
            "display_name": unreal.Text(v[0]),
            "map_size_km": float(v[1]),
            "max_visible_vehicles": v[2],
            "max_visible_pedestrians": v[3],
            "max_simulated_citizens": v[4],
            "max_night_lights": v[5],
            "target_fps": v[6],
            "device_profile": f"City_Tier{index + 1}",
            "console_variables": {key: str(per_tier[index]) for key, per_tier in CVARS.items()},
        }.items():
            asset.set_editor_property(prop, value)
        if not unreal.EditorAssetLibrary.save_loaded_asset(asset, False):
            raise RuntimeError(f"Could not save {path}")
        unreal.log(f"CITYTIER saved {path}")


main()
