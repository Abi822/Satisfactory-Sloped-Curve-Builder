#include "BuildGun/PlacementProblems.h"

USlopeTooSteepDisqualifier::USlopeTooSteepDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SlopedCurveBuilder", "Problem.TooSteep", "Too steep for this length. Aim further away or scroll to change the height");
}

URampTooSharpDisqualifier::URampTooSharpDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SlopedCurveBuilder", "Problem.RampTooSharp", "Can't ease into this ramp from here. Aim at a ramp further past the bend");
}

URampSlopesWrongWayDisqualifier::URampSlopesWrongWayDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SlopedCurveBuilder", "Problem.RampSlopesWrongWay", "This ramp slopes the other way");
}

UBridgeStartNotAimedDisqualifier::UBridgeStartNotAimedDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SlopedCurveBuilder", "Problem.BridgeStartNotAimed", "Aim at the top of a foundation, ramp or slope, or at a wall, at one end of the gap");
}

UBridgeEndNotAimedDisqualifier::UBridgeEndNotAimedDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SlopedCurveBuilder", "Problem.BridgeEndNotAimed", "Aim at the top of a foundation, ramp or slope, or at a wall, across the gap in front of the first one and lined up with it");
}

UArchEndNotAimedDisqualifier::UArchEndNotAimedDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SlopedCurveBuilder", "Problem.ArchEndNotAimed", "Aim at the top of a foundation, ramp or slope, or at a wall, in front of or behind the first piece");
}

UBridgeTooSharpDisqualifier::UBridgeTooSharpDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SlopedCurveBuilder", "Problem.BridgeTooSharp", "The two ends differ too much in angle, height or sideways offset to bridge over this length");
}

UBridgeBendNotLevelDisqualifier::UBridgeBendNotLevelDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SlopedCurveBuilder", "Problem.BridgeBendNotLevel", "To bend sideways, both ends must be flat and at the same height");
}

UTurnTooTightDisqualifier::UTurnTooTightDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SlopedCurveBuilder", "Problem.TurnTooTight", "Too tight for this many lanes. Aim further away");
}

UCurveTooShortDisqualifier::UCurveTooShortDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SlopedCurveBuilder", "Problem.CurveTooShort", "Not enough height for this bend. Aim higher or lower, or make the bend smaller");
}

USidewaysCurveTooShortDisqualifier::USidewaysCurveTooShortDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SlopedCurveBuilder", "Problem.SidewaysCurveTooShort", "Not enough room to the side for this bend. Aim further out or make the bend smaller");
}

UArchTooNarrowDisqualifier::UArchTooNarrowDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SlopedCurveBuilder", "Problem.ArchTooNarrow", "Not enough room for this bend. Aim further away or make the bend smaller");
}

URequestNotValidDisqualifier::URequestNotValidDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SlopedCurveBuilder", "Problem.RequestNotValid", "This build did not reach the server intact. Try again");
}

TSubclassOf<UFGConstructDisqualifier> FPlacementProblems::DisqualifierFor(EBuildProblem Problem)
{
	switch (Problem)
	{
	case EBuildProblem::TooSteep:
		return USlopeTooSteepDisqualifier::StaticClass();
	case EBuildProblem::RampTooSharp:
		return URampTooSharpDisqualifier::StaticClass();
	case EBuildProblem::RampSlopesWrongWay:
		return URampSlopesWrongWayDisqualifier::StaticClass();
	case EBuildProblem::BridgeStartNotAimed:
		return UBridgeStartNotAimedDisqualifier::StaticClass();
	case EBuildProblem::BridgeEndNotAimed:
		return UBridgeEndNotAimedDisqualifier::StaticClass();
	case EBuildProblem::ArchEndNotAimed:
		return UArchEndNotAimedDisqualifier::StaticClass();
	case EBuildProblem::BridgeTooSharp:
		return UBridgeTooSharpDisqualifier::StaticClass();
	case EBuildProblem::BridgeBendNotLevel:
		return UBridgeBendNotLevelDisqualifier::StaticClass();
	case EBuildProblem::TurnTooTight:
		return UTurnTooTightDisqualifier::StaticClass();
	case EBuildProblem::CurveTooShort:
		return UCurveTooShortDisqualifier::StaticClass();
	case EBuildProblem::SidewaysCurveTooShort:
		return USidewaysCurveTooShortDisqualifier::StaticClass();
	case EBuildProblem::ArchTooNarrow:
		return UArchTooNarrowDisqualifier::StaticClass();
	case EBuildProblem::RequestNotValid:
		return URequestNotValidDisqualifier::StaticClass();
	default:
		return nullptr;
	}
}
