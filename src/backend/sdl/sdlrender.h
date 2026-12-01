/*
 * sdlrender.h
 *
 * State shared by the files of the SDL backend
 */

#pragma once

#include <SDL2/SDL_render.h>

namespace matgui {

namespace sdlbackend {

// The renderer of the window that is drawn (see Window::clear())
SDL_Renderer *currentRenderer();
void currentRenderer(SDL_Renderer *renderer);

// The SDL_Texture of a texture id (see renderbackend.h) for a renderer.
// SDL textures belong to one renderer, so the texture table keeps the pixels
// and creates the SDL texture for each renderer the first time it is drawn.
// Returns null for unknown ids.
SDL_Texture *sdlTexture(unsigned texture, SDL_Renderer *renderer);

// Destroy the SDL textures that were created for a renderer, before the
// renderer is destroyed
void forgetRenderer(SDL_Renderer *renderer);

} // namespace sdlbackend

} // namespace matgui
