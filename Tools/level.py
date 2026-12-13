"""Create a fresh editor map once. Refuse to replace an artist's saved level."""
import unreal as ue

path = '/Game/Maps/NightLoop'
if ue.EditorAssetLibrary.does_asset_exist(path):
    raise RuntimeError('NightLoop already exists')
levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
assert levels.new_level(path, False)
start = actors.spawn_actor_from_class(ue.PlayerStart, ue.Vector(-550, 0, 150))
start.set_actor_label('Grid start')
course = actors.spawn_actor_from_class(ue.ExpresswayPreview, ue.Vector())
course.set_actor_label('Overpass 03 - track preview')
course.set_editor_property('is_editor_only_actor', True)
assert levels.save_current_level()
ue.log('SAVED NightLoop')
