#pragma once

namespace Mod::Mario {
    // Renders the "Music Board" button. Call from inside a tab item.
    void renderMusicBoardButton();
    // Renders the music board window. Call once per frame (no-op when closed).
    void renderMusicBoard();
}
