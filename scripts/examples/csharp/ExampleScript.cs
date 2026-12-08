using Luvsick;

public sealed class MoveFirstEntity : IScript
{
    public void Run(EngineApi engine)
    {
        if (engine.EntityCount == 0)
        {
            engine.Log("The scene has no entities");
            return;
        }

        ScriptEntity entity = engine.GetEntity(0);
        engine.SetEntityTransform(
            entity.Index,
            entity.Position with { X = entity.Position.X + 1.0f },
            entity.Rotation,
            entity.Scale);
        engine.Log($"Moved {entity.Name} one unit on the X axis");
    }
}
