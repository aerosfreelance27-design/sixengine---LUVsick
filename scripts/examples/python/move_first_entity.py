import engine

if engine.entity_count() > 0:
    name, position, rotation, scale = engine.get_entity(0)
    engine.set_entity_transform(
        0,
        (position[0] + 1.0, position[1], position[2]),
        rotation,
        scale,
    )
    engine.log(f"Moved {name} one unit on the X axis")
else:
    engine.log("The scene has no entities")
