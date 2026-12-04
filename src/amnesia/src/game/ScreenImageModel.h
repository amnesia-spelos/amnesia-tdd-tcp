#ifndef SCREEN_IMAGE_MODEL_H
#define SCREEN_IMAGE_MODEL_H

// Where a screen image is drawn, in screen pixels: its top-left corner and its size.
struct cScreenImagePlacement
{
	float mfX;
	float mfY;
	float mfWidth;
	float mfHeight;
};

// The timeline of the image ShowScreenImage puts on screen, as Amnesia 1.5's cLuxEffect_ScreenImage
// runs it: a fade-in, a duration at full alpha and a fade-out, all in seconds.
class cScreenImageModel
{
public:
	cScreenImageModel() : mbActive(false), mfFadeIn(1), mfDuration(1), mfFadeOut(1), mfTime(1), mfAlpha(0) {}

	void Start(float afDuration, float afFadeIn, float afFadeOut)
	{
		mfFadeIn = afFadeIn;
		mfDuration = afDuration;
		mfFadeOut = afFadeOut;
		mfTime = 0;
		// 1.5's own choice: until the first update, an image with a fade-in is drawn at full alpha.
		mfAlpha = afFadeIn > 0 ? 1.0f : 0.0f;
		mbActive = true;
	}

	// 1.5 keeps the time already shown here, so an image older than 1 s plus afFadeOut vanishes at the next
	// update, and a younger one is at full alpha until it is 1 s old. An image at zero alpha is left alone.
	void HideWithFade(float afFadeOut)
	{
		if(mfAlpha <= 0) return;

		mfFadeIn = 0;
		mfDuration = 1;
		mfFadeOut = afFadeOut;
	}

	void Update(float afTimeStep)
	{
		mfTime += afTimeStep;
		if(mfTime > mfFadeIn + mfDuration + mfFadeOut)
		{
			mbActive = false;
			mfAlpha = 0;
		}
		else if(mfFadeOut > 0 && mfTime > mfFadeIn + mfDuration)
		{
			mfAlpha = 1 - (mfTime - (mfFadeIn + mfDuration)) / mfFadeOut;
		}
		else if(mfTime > mfFadeIn)
		{
			mfAlpha = 1;
		}
		else if(mfFadeIn > 0)
		{
			mfAlpha = mfTime / mfFadeIn;
		}
	}

	// Places an image as 1.5 does. The coordinates are the top-left corner measured from the screen centre,
	// in pixels, or as fractions of the screen size when abUseRelativeCoordinates is set. afScale is not a
	// multiplier: a negative value draws the image at its own size, any other is its width and height in pixels.
	static cScreenImagePlacement Place(	float afX, float afY, float afScale, bool abUseRelativeCoordinates,
										float afScreenWidth, float afScreenHeight,
										float afImageWidth, float afImageHeight)
	{
		if(abUseRelativeCoordinates)
		{
			afX *= afScreenWidth;
			afY *= afScreenHeight;
		}

		cScreenImagePlacement placement;
		placement.mfX = afScreenWidth * 0.5f + afX;
		placement.mfY = afScreenHeight * 0.5f + afY;
		placement.mfWidth = afScale < 0 ? afImageWidth : afScale;
		placement.mfHeight = afScale < 0 ? afImageHeight : afScale;
		return placement;
	}

	bool IsActive() const { return mbActive; }
	float GetAlpha() const { return mfAlpha; }

private:
	bool mbActive;
	float mfFadeIn;
	float mfDuration;
	float mfFadeOut;
	float mfTime;
	float mfAlpha;
};

#endif // SCREEN_IMAGE_MODEL_H
