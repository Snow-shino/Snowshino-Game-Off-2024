# Imports the main menu's hover splatter (2026-12-05). Safe to re-run: reimports over the existing texture.
#   UnrealEditor.exe GameOff24.uproject -userdir=<own dir> -ExecCmds="py <repo>/Tools/Setup/noir_menu_setup.py"
# or into an open editor: python Tools/Invoke-UnrealPython.py Tools/Setup/noir_menu_setup.py
#
# AssetArtwork/UI/MenuHoverSplatter.png  ->  /Game/assets/gui/T_UI_MenuHoverSplatter (UI texture, no mips)
# Project Settings > Game > Noir Runner > Menu Hover Splatter points at it (Config/DefaultGame.ini).
# To redraw: edit/replace the PNG (transparent, splatter from the left edge, ~6.4:1) and run this again.
# Writes Saved/ClaudeScripts/menu_setup_out.txt, then quits if started with -ExecCmds and NOIR_QUIT=1.
import os
import traceback
import unreal

OUT = os.path.join(unreal.Paths.project_saved_dir(), "ClaudeScripts")
os.makedirs(OUT, exist_ok=True)
LOG = []


def p(*a):
    s = " ".join(str(x) for x in a)
    LOG.append(s)
    unreal.log("NOIR_MENU_SETUP: " + s)
    with open(os.path.join(OUT, "menu_setup_out.txt"), "w") as f:
        f.write("\n".join(LOG))


try:
    src = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "AssetArtwork", "UI", "MenuHoverSplatter.png")
    p("source", src, os.path.exists(src))
    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = "/Game/assets/gui"
    task.destination_name = "T_UI_MenuHoverSplatter"
    task.replace_existing = True
    task.automated = True
    task.save = False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    path = "/Game/assets/gui/T_UI_MenuHoverSplatter"
    tex = unreal.EditorAssetLibrary.load_asset(path)
    if not tex:
        raise RuntimeError("import failed: " + path)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)  # UserInterface2D
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("srgb", True)
    tex.set_editor_property("never_stream", True)
    ok = unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
    p("saved", path, ok, "size", tex.blueprint_get_size_x(), tex.blueprint_get_size_y())
    p("DONE")
except Exception:
    p("EXCEPTION", traceback.format_exc())

if os.environ.get("NOIR_QUIT") == "1":
    unreal.SystemLibrary.quit_editor()
