/************************************************************************************
 *																					*
 * Copyright (C) 2020 Truong Bui.													*
 * Website:	https://github.com/truong-bui/AsyncLoadingScreen						*
 * Licensed under the MIT License. See 'LICENSE' file for full license information. *
 *																					*
 ************************************************************************************/

#include "SBackgroundWidget.h"
#include "LoadingScreenSettings.h"
#include "Slate/DeferredCleanupSlateBrush.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Engine/Texture2D.h"
#include "AsyncLoadingScreenLibrary.h"
#include "AsyncLoadingScreen.h"

void SBackgroundWidget::Construct(const FArguments& InArgs, const FBackgroundSettings& Settings)
{
	Interval = Settings.UpdateInterval;

	ImageBrushList.Empty();
	ImageList.Empty();
	for (auto& Image : Settings.Images)
	{
		if (Image != nullptr)
		{
			ImageBrushList.Add(FDeferredCleanupSlateBrush::CreateBrush(Image));
			ImageList.Add(Image.Get());
		}
	}

	// Pick the image to display, if any is defined
	ImageIndex = INDEX_NONE;
	LastChangeTime = FPlatformTime::Seconds();
	if (ImageBrushList.Num() > 0)
	{
		ImageIndex = FMath::RandRange(0, ImageBrushList.Num() - 1);

		// A screen that takes over from the last one starts on the image it showed
		if (const UTexture2D* Continued = AsyncLoadingScreen::GetContinuedBackground())
		{
			const int32 Found = ImageList.IndexOfByKey(Continued);
			ImageIndex = Found != INDEX_NONE ? Found : ImageIndex;
		}

		if (Settings.bSetDisplayBackgroundManually == true)
		{
			if (ImageBrushList.IsValidIndex(UAsyncLoadingScreenLibrary::GetDisplayBackgroundIndex()))
			{
				ImageIndex = UAsyncLoadingScreenLibrary::GetDisplayBackgroundIndex();
				// A manually chosen background stays on screen; disable the random interval refresh
				Interval = 0.0f;
			}
		}
	}

	if (ImageIndex != INDEX_NONE)
	{
		AsyncLoadingScreen::NoteShownBackground(ImageList[ImageIndex].Get());
	}

	// Always build the border so the background color renders even when no image is defined
	ChildSlot
		[
			SNew(SBorder)
				.HAlign(HAlign_Fill)
				.VAlign(VAlign_Fill)
				.Padding(Settings.Padding)
				.BorderBackgroundColor(Settings.BackgroundColor)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				[
					SNew(SScaleBox)
						.Stretch(Settings.ImageStretch)
						[
							BackgroundWidget = SNew(SImage)
								.Image(ImageIndex != INDEX_NONE ? ImageBrushList[ImageIndex]->GetSlateBrush() : nullptr)
						]
				]
		];

	// A held loading screen lives in the game viewport, where an unchanged widget isn't painted again: ask for a paint now
	// and then, so the image still changes on time
	if (Interval > 0.0f && ImageBrushList.Num() > 1)
	{
		RegisterActiveTimer(FMath::Min(Interval, 0.5f), FWidgetActiveTimerDelegate::CreateLambda([this](double, float)
		{
			Invalidate(EInvalidateWidgetReason::Paint);
			return EActiveTimerReturnType::Continue;
		}));
	}
}

int32 SBackgroundWidget::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	// Update the images if Interval > 0 and Images has more than one element: another image than the one on screen
	if (Interval > 0.0f && ImageBrushList.Num() > 1)
	{
		const double Now = FPlatformTime::Seconds();
		if (Now - LastChangeTime >= Interval)
		{
			ImageIndex = (FMath::Max(0, ImageIndex) + FMath::RandRange(1, ImageBrushList.Num() - 1)) % ImageBrushList.Num();

			// Load background from settings
			StaticCastSharedRef<SImage>(BackgroundWidget)->SetImage(ImageBrushList[ImageIndex]->GetSlateBrush());
			AsyncLoadingScreen::NoteShownBackground(ImageList[ImageIndex].Get());

			LastChangeTime = Now;
		}
	}

	return SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
}
