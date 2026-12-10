// Built with ARC (ios/IosApp.cmake).
#include "IosDisplay.h"

#import <QuartzCore/CAMetalLayer.h>
#import <UIKit/UIKit.h>
#include <SDL3/SDL.h>

#include <cstdio>

namespace openbf2142 {

namespace {

// SDL's Metal view (SDL_Metal_CreateView, under the window's view controller).
UIView* metalView(UIView* view)
{
	if ([view.layer isKindOfClass:[CAMetalLayer class]]) {
		return view;
	}
	for (UIView* child in view.subviews) {
		if (UIView* found = metalView(child)) {
			return found;
		}
	}
	return nil;
}

} // namespace

bool setFullResolution(SDL_Window* window, bool full)
{
	@autoreleasepool {
		UIWindow* uiwindow = (__bridge UIWindow*)SDL_GetPointerProperty(SDL_GetWindowProperties(window),
			SDL_PROP_WINDOW_UIKIT_WINDOW_POINTER, nullptr);
		UIView* view = uiwindow ? metalView(uiwindow) : nil;
		if (!view) {
			std::printf("display: no Metal view; the resolution stays\n");
			return false;
		}
		// SDL's Metal view sizes its drawables by its layer's scale (its
		// updateDrawableSize, run as it lays out): 1 for points, the
		// screen's native scale for its pixels, as SDL_WINDOW_HIGH_PIXEL_DENSITY does.
		const CGFloat scale = full ? uiwindow.screen.nativeScale : 1.0;
		if (view.layer.contentsScale != scale) {
			view.layer.contentsScale = scale;
			[view setNeedsLayout];
			[view layoutIfNeeded];
			const CGSize size = static_cast<CAMetalLayer*>(view.layer).drawableSize;
			std::printf("display: drawing at %.0f x %.0f (%s)\n", size.width, size.height,
				full ? "the screen's full resolution" : "the screen's size in points");
		}
		return true;
	}
}

} // namespace openbf2142
