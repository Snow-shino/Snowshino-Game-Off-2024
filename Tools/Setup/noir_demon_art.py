"""Import the PhotoCraft atlas and bind four enemy types. Run in UE editor with -nosound
-ExecCmds="py <repo>/Tools/Setup/noir_demon_art.py" and an isolated -userdir.
"""
import os
import sys
import traceback
import unreal

root = "/Game/BPS/Enemies"
folder = root + "/Demons"
assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
# Cel-local muzzle centers measured on the Fire frames, in atlas pixels.
types = [("Gunman", 296, 159, 123), ("Strafer", 296, 179, 131),
         ("Typewriter", 291, 157, 131), ("Sniper", 302, 158, 106)]


def create(name, cls, factory):
    obj = assets.load_asset(folder + "/" + name) if assets.does_asset_exist(folder + "/" + name) else None
    if not obj:
        obj = tools.create_asset(name, folder, cls, factory())
    if not isinstance(obj, cls):
        raise RuntimeError("Unexpected asset " + name)
    return obj


def save(obj):
    if not assets.save_loaded_asset(obj):
        raise RuntimeError("Could not save " + obj.get_path_name())


def bind_muzzle(data, baseline, barrel_x, barrel_y):
    data.modify()
    data.set_editor_property("muzzle_side", (barrel_x - 156) / 1.45)
    data.set_editor_property("muzzle_height", (round(baseline - 95 * 1.45) - barrel_y) / 1.45)
    save(data)
    unreal.log("NOIR_DEMON: saved " + data.get_name())


def main():
    if "muzzles" in sys.argv:
        for name, *measurements in types:
            bind_muzzle(assets.load_asset(root + "/DA_Enemy_" + name), *measurements)
        return
    task = unreal.AssetImportTask()
    task.filename = os.path.abspath(os.path.join(unreal.Paths.project_dir(), "AssetArtwork/Enemies/Demons.png"))
    task.destination_path = folder
    task.destination_name = "T_Demons"
    task.automated = True
    task.replace_existing = True
    task.save = False
    tools.import_asset_tasks([task])
    atlas = assets.load_asset(folder + "/T_Demons")
    if not atlas or atlas.blueprint_get_size_x() != 1254 or atlas.blueprint_get_size_y() != 1254:
        raise RuntimeError("Expected the 1254px demon atlas")
    atlas.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    atlas.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    save(atlas)
    for row, (name, baseline, barrel_x, barrel_y) in enumerate(types):
        frames = []
        for col, pose in enumerate(("Idle", "Aim", "Fire", "Kick")):
            sprite = create("S_" + name + "_" + pose, unreal.PaperSprite, unreal.PaperSpriteFactory)
            if not unreal.NoirTestLibrary.build_demon_sprite(sprite, atlas, row, col, baseline):
                raise RuntimeError("Sprite build failed: " + name)
            save(sprite)
            frames.append(sprite)
        data = assets.load_asset(root + "/DA_Enemy_" + name)
        data.modify()
        for pose, indices, holds in (("Idle", [0], [1]), ("Aim", [1], [1]),
                                      ("Shoot", [2, 3, 1], [2, 3, 2])):
            book = create("FB_" + name + "_" + pose, unreal.PaperFlipbook, unreal.PaperFlipbookFactory)
            if not unreal.NoirTestLibrary.build_demon_book(book, [frames[i] for i in indices], holds):
                raise RuntimeError("Flipbook build failed: " + name)
            save(book)
            data.set_editor_property(pose.lower() + "_flipbook", book)
        data.set_editor_property("face_player", True)
        bind_muzzle(data, baseline, barrel_x, barrel_y)


try:
    main()
    unreal.log("NOIR_DEMON: DONE")
except Exception:
    unreal.log_error("NOIR_DEMON: " + traceback.format_exc())
finally:
    unreal.SystemLibrary.quit_editor()
