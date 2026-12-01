/*
 * drawcontext.h
 *
 * The OpenGL draw module's objects for each OpenGL context (window)
 */

#pragma once

namespace matgui {

// Delete the draw module's objects that belong to the current context (its
// vertex arrays), before the context is deleted. lastContext: no other
// context is left, so also delete the programs and buffers that the
// contexts share.
void releaseDrawContext(bool lastContext);

} // namespace matgui
