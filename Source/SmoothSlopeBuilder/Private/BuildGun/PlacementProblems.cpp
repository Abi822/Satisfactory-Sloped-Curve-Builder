#include "BuildGun/PlacementProblems.h"

USlopeTooSteepDisqualifier::USlopeTooSteepDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SmoothSlopeBuilder", "Problem.TooSteep", "Too steep for this length. Aim further away or scroll to change the height");
}

URampTooSharpDisqualifier::URampTooSharpDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SmoothSlopeBuilder", "Problem.RampTooSharp", "Can't ease into this ramp from here. Aim at a ramp further past the bend");
}

URampSlopesWrongWayDisqualifier::URampSlopesWrongWayDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SmoothSlopeBuilder", "Problem.RampSlopesWrongWay", "This ramp slopes the other way");
}

UBridgeStartNotAimedDisqualifier::UBridgeStartNotAimedDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SmoothSlopeBuilder", "Problem.BridgeStartNotAimed", "Aim at the top of the foundation, ramp or slope at one end of the gap");
}

UBridgeEndNotAimedDisqualifier::UBridgeEndNotAimedDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SmoothSlopeBuilder", "Problem.BridgeEndNotAimed", "Aim at the top of a foundation, ramp or slope across the gap, lined up with the grid of the first one");
}

UBridgeTooSharpDisqualifier::UBridgeTooSharpDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SmoothSlopeBuilder", "Problem.BridgeTooSharp", "The two ends differ too much in angle, height or sideways offset to bridge over this length");
}

UBridgeBendNotLevelDisqualifier::UBridgeBendNotLevelDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SmoothSlopeBuilder", "Problem.BridgeBendNotLevel", "To bend sideways, both ends must be flat and at the same height");
}

UTurnTooTightDisqualifier::UTurnTooTightDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SmoothSlopeBuilder", "Problem.TurnTooTight", "Too tight for this many lanes. Aim further away");
}

UCurveTooShortDisqualifier::UCurveTooShortDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SmoothSlopeBuilder", "Problem.CurveTooShort", "Not enough height for this bend. Aim higher or lower, or make the bend smaller");
}

USidewaysCurveTooShortDisqualifier::USidewaysCurveTooShortDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SmoothSlopeBuilder", "Problem.SidewaysCurveTooShort", "Not enough room to the side for this bend. Aim further out or make the bend smaller");
}

UArchTooNarrowDisqualifier::UArchTooNarrowDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SmoothSlopeBuilder", "Problem.ArchTooNarrow", "Not enough room for this bend. Aim further away or make the bend smaller");
}

URequestNotValidDisqualifier::URequestNotValidDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SmoothSlopeBuilder", "Problem.RequestNotValid", "This build did not reach the server intact. Try again");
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
