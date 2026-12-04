/************************************************************************************
 *																					*
 * Copyright (C) 2020 Truong Bui.													*
 * Website:	https://github.com/truong-bui/AsyncLoadingScreen						*
 * Licensed under the MIT License. See 'LICENSE' file for full license information. *
 *																					*
 ************************************************************************************/

#include "SLoadingWidget.h"
#include "Widgets/Images/SImage.h"
#include "Slate/DeferredCleanupSlateBrush.h"
#include "Widgets/Layout/SSpacer.h"
#include "Engine/Texture2D.h"
#include "AsyncLoadingScreen.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"

int32 SLoadingWidget::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const double Now = FPlatformTime::Seconds();
	const double Elapsed = Now - LastFrameTime;

	if (Elapsed >= Interval)
	{
		if (CleanupBrushList.Num() > 1)
		{
			if (bPlayReverse)
			{
				ImageIndex--;
			}
			else
			{
				ImageIndex++;
			}

			if (ImageIndex >= CleanupBrushList.Num())
			{
				ImageIndex = 0;
			}
			else if (ImageIndex < 0)
			{
				ImageIndex = CleanupBrushList.Num() - 1;
			}

			StaticCastSharedRef<SImage>(LoadingIcon)->SetImage(CleanupBrushList[ImageIndex]->GetSlateBrush());
		}

		// Keep the remainder so updates track the configured interval, without a catch-up burst after a long frame
		LastFrameTime = (Interval > 0.0f) ? Now - FMath::Fmod(Elapsed, (double)Interval) : Now;
	}
	

	return SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
}

SThrobber::EAnimation SLoadingWidget::GetThrobberAnimation(const FThrobberSettings& ThrobberSettings) const
{
	const int32 AnimationParams = (ThrobberSettings.bAnimateVertically ? SThrobber::Vertical : 0) |
		(ThrobberSettings.bAnimateHorizontally ? SThrobber::Horizontal : 0) |
		(ThrobberSettings.bAnimateOpacity ? SThrobber::Opacity : 0);

	return static_cast<SThrobber::EAnimation>(AnimationParams);
}

void SLoadingWidget::ConstructLoadingIcon(const FLoadingWidgetSettings& Settings)
{
	if (Settings.LoadingIconType == ELoadingIconType::LIT_ImageSequence)
	{
		CleanupBrushList.Empty();
		ImageIndex = 0;

		FVector2D Scale = Settings.ImageSequenceSettings.Scale;

		for (auto& Image : Settings.ImageSequenceSettings.Images)
		{
			if (Image != nullptr)
			{
				CleanupBrushList.Add(FDeferredCleanupSlateBrush::CreateBrush(Image, FVector2D(Image->GetSurfaceWidth() * Scale.X, Image->GetSurfaceHeight() * Scale.Y)));
			}
		}

		// Loading Widget is image sequence
		if (CleanupBrushList.Num() > 0)
		{
			
		
			// Create Image slate widget
			LoadingIcon = SNew(SImage)
				.Image(CleanupBrushList[ImageIndex]->GetSlateBrush());

			// Update play animation interval
			Interval = Settings.ImageSequenceSettings.Interval;
			LastFrameTime = FPlatformTime::Seconds();

			if (CleanupBrushList.Num() > 1)
			{
				// The frames change in OnPaint, which the Slate loading thread calls every frame. With global invalidation
				// on, the movie player's wait loop after the level has loaded, and the screen held in the game viewport,
				// draw from Slate's cache and only call OnPaint when the widget is invalidated: ask for a repaint often
				// enough to keep to the interval.
				RegisterActiveTimer(FMath::Min(Interval * 0.5f, 0.5f), FWidgetActiveTimerDelegate::CreateLambda([this](double, float)
				{
					Invalidate(EInvalidateWidgetReason::Paint);
					return EActiveTimerReturnType::Continue;
				}));
			}
		}
		else
		{
			// If there is no image in the array then create a spacer instead
			LoadingIcon = SNew(SSpacer).Size(FVector2D::ZeroVector);
		}

	}
	else if (Settings.LoadingIconType == ELoadingIconType::LIT_CircularThrobber)
	{
		// Loading Widget is SCircularThrobber
		LoadingIcon = SNew(SCircularThrobber)
			.NumPieces(Settings.CircularThrobberSettings.NumberOfPieces)
			.Period(Settings.CircularThrobberSettings.Period)
			.Radius(Settings.CircularThrobberSettings.Radius)
			.PieceImage(&Settings.CircularThrobberSettings.Image);
	}
	else
	{
		// Loading Widget is SThrobber
		LoadingIcon = SNew(SThrobber)
			.NumPieces(Settings.ThrobberSettings.NumberOfPieces)
			.Animate(GetThrobberAnimation(Settings.ThrobberSettings))
			.PieceImage(&Settings.ThrobberSettings.Image);
	}

	// Set Loading Icon render transform
	LoadingIcon.Get().SetRenderTransform(FSlateRenderTransform(FScale2D(Settings.TransformScale), Settings.TransformTranslation));
	LoadingIcon.Get().SetRenderTransformPivot(Settings.TransformPivot);

	// Hide loading widget when level loading is done if bHideLoadingWidgetWhenCompletes is true 
	if (Settings.bHideLoadingWidgetWhenCompletes)
	{		
		SetVisibility(TAttribute<EVisibility>::Create(TAttribute<EVisibility>::FGetter::CreateSP(this, &SLoadingWidget::GetLoadingWidgetVisibility)));
	}	
}

EVisibility SLoadingWidget::GetLoadingWidgetVisibility() const
{
	return AsyncLoadingScreen::IsLoadingFinished() ? EVisibility::Hidden : EVisibility::Visible;
}

TSharedRef<SWidget> SLoadingWidget::MakeLoadingTextWidget(const FLoadingWidgetSettings& Settings)
{
	// Collapse the text so it takes no space when it is empty
	return SNew(STextBlock)
		.Visibility(Settings.LoadingText.IsEmpty() ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible)
		.ColorAndOpacity(Settings.Appearance.ColorAndOpacity)
		.Font(Settings.Appearance.Font)
		.ShadowOffset(Settings.Appearance.ShadowOffset)
		.ShadowColorAndOpacity(Settings.Appearance.ShadowColorAndOpacity)
		.Justification(Settings.Appearance.Justification)
		.Text(Settings.LoadingText);
}