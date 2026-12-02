using System;

namespace Chess
{
    public class Player
    {
        private IArtifactBehavior _currentArtifact;

        public Player(IArtifactBehavior artifact)
        {
            _currentArtifact = artifact;
        }

        public void SetArtifact(IArtifactBehavior artifact)
        {
            _currentArtifact = artifact;
        }

        public void UseArtifact()
        {
            Console.WriteLine($"Игрок использует артефакт: {_currentArtifact.Use()}");
        }
    }
}