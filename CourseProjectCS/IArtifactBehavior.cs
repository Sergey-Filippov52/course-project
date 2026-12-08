namespace Chess
{
    public interface IArtifactBehavior
    {
        string Use();
    }

    public class ShieldArtifact : IArtifactBehavior
    {
        public string Use() => "Активирован артефакт Щит. Фигура защищена от следующей атаки!";
    }

    public class TeleportArtifact : IArtifactBehavior
    {
        public string Use() => "Активирован артефакт Телепорт. Фигура перемещена на свободную клетку!";
    }
}