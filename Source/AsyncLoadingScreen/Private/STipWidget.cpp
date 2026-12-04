/************************************************************************************
 *																					*
 * Copyright (C) 2020 Truong Bui.													*
 * Website:	https://github.com/truong-bui/AsyncLoadingScreen						*
 * Licensed under the MIT License. See 'LICENSE' file for full license information. *
 *																					*
 ************************************************************************************/

#include "STipWidget.h"
#include "LoadingScreenSettings.h"
#include "Widgets/Text/STextBlock.h"
#include "AsyncLoadingScreenLibrary.h"
#include "AsyncLoadingScreen.h"

int32 STipWidget::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	// Update the tip text if Interval > 0 and TipText has more than one element: another tip than the one on screen
	if (Interval > 0.0f && TipText.Num() > 1)
	{
		const double Now = FPlatformTime::Seconds();
		if (Now - LastChangeTime >= Interval)
		{
			const int32 Next = (TipIndex + FMath::RandRange(1, TipText.Num() - 1)) % TipText.Num();
			TipIndex = Next;

			StaticCastSharedRef<STextBlock>(TipWidget)->SetText(TipText[TipIndex]);
			AsyncLoadingScreen::NoteShownTip(TipText[TipIndex]);

			LastChangeTime = Now;
		}
	}

	return SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
}

void STipWidget::Construct(const FArguments& InArgs, const FTipSettings& Settings)
{
	TipText = Settings.TipText;
	Interval = Settings.UpdateInterval;

	if (TipText.Num() > 0)
	{
		TipIndex = FMath::RandRange(0, TipText.Num() - 1);
		LastChangeTime = FPlatformTime::Seconds();

		// A screen that takes over from the last one starts on the tip it showed
		FText Continued;
		if (AsyncLoadingScreen::GetContinuedTip(Continued))
		{
			const int32 Found = TipText.IndexOfByPredicate([&Continued](const FText& Tip) { return Tip.EqualTo(Continued); });
			TipIndex = Found != INDEX_NONE ? Found : TipIndex;
		}
		
		if (Settings.bSetDisplayTipTextManually == true)
		{
			if (TipText.IsValidIndex(UAsyncLoadingScreenLibrary::GetDisplayTipTextIndex()))
			{
				TipIndex = UAsyncLoadingScreenLibrary::GetDisplayTipTextIndex();
				// A manually chosen tip stays on screen; disable the random interval refresh
				Interval = 0.0f;
			}
		}

		AsyncLoadingScreen::NoteShownTip(TipText[TipIndex]);

		ChildSlot
		[
			TipWidget = SNew(STextBlock)		
				.ColorAndOpacity(Settings.Appearance.ColorAndOpacity)
				.Font(Settings.Appearance.Font)
				.ShadowOffset(Settings.Appearance.ShadowOffset)
				.ShadowColorAndOpacity(Settings.Appearance.ShadowColorAndOpacity)
				.Justification(Settings.Appearance.Justification)
				.WrapTextAt(Settings.TipWrapAt)
				.Text(TipText[TipIndex])			
		];

		// A held loading screen lives in the game viewport, where an unchanged widget isn't painted again: ask for a paint
		// now and then, so the tip still changes on time
		if (Interval > 0.0f && TipText.Num() > 1)
		{
			RegisterActiveTimer(FMath::Min(Interval, 0.5f), FWidgetActiveTimerDelegate::CreateLambda([this](double, float)
			{
				Invalidate(EInvalidateWidgetReason::Paint);
				return EActiveTimerReturnType::Continue;
			}));
		}
	}
}
