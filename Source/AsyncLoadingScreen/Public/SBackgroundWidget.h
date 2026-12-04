/************************************************************************************
 *																					*
 * Copyright (C) 2020 Truong Bui.													*
 * Website:	https://github.com/truong-bui/AsyncLoadingScreen						*
 * Licensed under the MIT License. See 'LICENSE' file for full license information. *
 *																					*
 ************************************************************************************/

#pragma once

#include "Widgets/SCompoundWidget.h"

struct FBackgroundSettings;
class FDeferredCleanupSlateBrush;
class UTexture2D;

/**
 * Background widget
 */
class SBackgroundWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBackgroundWidget) {}

	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const FBackgroundSettings& Settings);

	int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
protected:
	// When the image last changed, in platform seconds. Real time, not the paints' delta times: a held loading screen is a
	// viewport widget, which Slate's invalidation may not repaint every frame.
	mutable double LastChangeTime = 0.0;

	// The image on screen, so the next one is another
	mutable int32 ImageIndex = INDEX_NONE;

	// Interval time (in seconds) to update the background, a value less than or equal to 0 will not update the background.
	float Interval = 0.0f;

	// Image slate brush list
	TArray<TSharedPtr<FDeferredCleanupSlateBrush>> ImageBrushList;

	// The brushes' images, to report the one on screen (AsyncLoadingScreen::MakeLoadingScreenWidget continues with it)
	TArray<TWeakObjectPtr<const UTexture2D>> ImageList;

private:
	// Placeholder widget
	TSharedRef<SWidget> BackgroundWidget = SNullWidget::NullWidget;
};
