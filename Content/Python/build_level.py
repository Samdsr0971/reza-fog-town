# Optional editor helper for Fog Town.
#
# You do NOT need this script to play: the city is built procedurally in
# C++ (AFogTownLevelBuilder) every time the game starts.
#
# If you want a persistent map to decorate in the editor instead:
#   1. Create a new empty level (File > New Level > Empty Level).
#   2. Open Window > Developer Tools > Output Log, switch it to Python.
#   3. Run:  exec(open(r"<project>/Content/Python/build_level.py").read())
#   4. Save the level as Content/Maps/FogTown and set it as the default map
#      in Project Settings > Maps & Modes.
# The script only places a player start and a fog actor as a starting point;
# the C++ builder still spawns the city at Play time.

import unreal

editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world = editor.get_editor_world()

start = unreal.EditorLevelLibrary.spawn_actor_from_class(
    unreal.PlayerStart, unreal.Vector(-25600, 0, 220), unreal.Rotator(0, 0, 0))
start.set_actor_label("FogTown_PlayerStart")

fog = unreal.EditorLevelLibrary.spawn_actor_from_class(
    unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
fog.set_actor_label("FogTown_Fog")
component = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
component.set_editor_property("fog_density", 0.045)
component.set_editor_property("fog_height_falloff", 0.12)

unreal.log("Fog Town: player start + fog placed. Press Play - C++ builds the street.")
