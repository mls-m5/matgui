/*
 * texturelibrary.h
 *
 * The textures that are loaded once and shared (Texture::load with
 * addToLibrary)
 */

#pragma once

namespace matgui {

// Release the library's textures. Called before the windows (and the render
// backend) are destroyed, so that the textures are not deleted after that.
void clearTextureLibrary();

} // namespace matgui
