#pragma once

#include "CoreMinimal.h"
#include "Choices/BuildShape.h"
#include "KeyPanel/KeyPanelRow.h"

struct FKeyPanelRows
{
	static FKeyPanelRow Shape(EBuildShape Shape);
	static FKeyPanelRow Lanes(int32 LaneCount, bool bStacksUpward);
	static FKeyPanelRow Placement(bool bIsHorizontal);
	static FKeyPanelRow Facing(bool bFormsArch);
	static FKeyPanelRow Side(bool bOnItsSide);
	static FKeyPanelRow Bend(double Metres);
	static FKeyPanelRow BridgeBend(double MiddleLift);
	static FKeyPanelRow SlopeHeight(double EndDrop);
	static FKeyPanelRow SlopeHeightFromRamp();
	static FKeyPanelRow CurveHeight(double EndDrop);
	static FKeyPanelRow CurveSideways(double EndDrop, bool bTurnsRight);
	static FKeyPanelRow ArchSpan(double Span);
	static FKeyPanelRow ArchHeight(double Height);

private:
	static bool IsAboutLevel(double Distance);
	static FText HeightLabel(double EndDrop);
	static FText WholeMetres(double Distance);
	static FText AimOrScroll();
	static FText BendKeys();
};
