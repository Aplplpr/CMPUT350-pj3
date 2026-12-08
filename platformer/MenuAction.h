#pragma once

namespace ECSEngine {

// Defines action requests shared between gameplay and menu scenes.
// Menu systems set the action, and PauseSystem processes and resets it
// when the gameplay scene becomes active again.
enum class MenuAction {
    None,       // No pending action.
    Resume,     // Resume the current gameplay scene.
    Restart,    // Recreate the current level.
    MainMenu,   // Return to the existing main menu scene.
    PlayAgain   // Start a new game from the first level.
};

}  // namespace ECSEngine