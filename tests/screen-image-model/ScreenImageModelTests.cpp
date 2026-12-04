#include "ScreenImageModel.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
void Expect(bool value, const char* message) { if (!value) { std::cerr << message << "\n"; exit(1); } }
bool Near(float a, float b) { return std::fabs(a - b) < 0.0001f; }

int main()
{
	// ShowScreenImage(..., afDuration 2, afFadeIn 1, afFadeOut 4)
	cScreenImageModel image;
	image.Start(2, 1, 4);
	Expect(image.IsActive(), "a shown image is active");
	image.Update(0.5f);
	Expect(Near(image.GetAlpha(), 0.5f), "the image is half faded in halfway through its fade-in");
	image.Update(1.0f);
	Expect(Near(image.GetAlpha(), 1), "the image is opaque for its duration");
	image.Update(2.5f);
	Expect(Near(image.GetAlpha(), 0.75f), "the image fades out after its duration");
	image.Update(3.0f);
	Expect(Near(image.GetAlpha(), 0) && image.IsActive(), "the image is still active at the end of its fade-out");
	image.Update(0.01f);
	Expect(!image.IsActive() && image.GetAlpha() == 0, "the image ends after its fade-out");

	// 1.5 starts an image with a fade-in at full alpha until its first update, and one without at zero.
	cScreenImageModel fading;
	fading.Start(2, 1, 1);
	Expect(fading.GetAlpha() == 1, "an image with a fade-in starts at full alpha before its first update");
	cScreenImageModel instant;
	instant.Start(2, 0, 1);
	Expect(instant.GetAlpha() == 0, "an image without a fade-in starts at zero alpha before its first update");
	instant.Update(0.1f);
	Expect(instant.GetAlpha() == 1, "an image without a fade-in is opaque from its first update");

	// HideScreenImageWithFade replaces the timeline with fade-in 0, duration 1 and the given fade-out, but
	// keeps the time already shown, so an image's age decides what the hide does.
	cScreenImageModel hidden;
	hidden.HideWithFade(1);
	Expect(!hidden.IsActive() && hidden.GetAlpha() == 0, "hiding with no image shown does nothing");
	cScreenImageModel unseen;
	unseen.Start(2, 0, 1);
	unseen.HideWithFade(5);
	unseen.Update(2.5f);
	Expect(Near(unseen.GetAlpha(), 0.5f), "hiding an image at zero alpha leaves its timeline unchanged");

	cScreenImageModel young;
	young.Start(10, 2, 1);
	young.Update(0.5f);
	young.HideWithFade(2);
	young.Update(0.1f);
	Expect(young.GetAlpha() == 1, "an image hidden before it is 1 s old snaps to full alpha");
	young.Update(0.9f);
	Expect(Near(young.GetAlpha(), 0.75f), "after 1 s it fades out over the hide's fade-out");
	young.Update(1.6f);
	Expect(!young.IsActive(), "it ends after the hide's fade-out");

	cScreenImageModel old;
	old.Start(10, 1, 1);
	old.Update(5);
	old.HideWithFade(2);
	Expect(old.IsActive() && old.GetAlpha() == 1, "the hide itself changes nothing on screen");
	old.Update(0.01f);
	Expect(!old.IsActive() && old.GetAlpha() == 0, "an image shown longer than 1 s plus the fade-out vanishes at once");

	// Placement on a 1280x720 screen. "Echoes of Grief" shows a 1408x768 image with (-704, -384, -1, false).
	cScreenImagePlacement echoes = cScreenImageModel::Place(-704, -384, -1, false, 1280, 720, 1408, 768);
	Expect(echoes.mfX == -64 && echoes.mfY == -24, "pixel coordinates place the top-left corner from the screen centre");
	Expect(echoes.mfWidth == 1408 && echoes.mfHeight == 768, "a negative scale draws the image at its own size");
	cScreenImagePlacement relative = cScreenImageModel::Place(0.25f, -0.5f, 64, true, 1280, 720, 1408, 768);
	Expect(relative.mfX == 960 && relative.mfY == 0, "relative coordinates are fractions of the screen size from its centre");
	Expect(relative.mfWidth == 64 && relative.mfHeight == 64, "any other scale is the width and height in pixels");

	std::cout << "Screen image model tests passed.\n";
	return 0;
}
