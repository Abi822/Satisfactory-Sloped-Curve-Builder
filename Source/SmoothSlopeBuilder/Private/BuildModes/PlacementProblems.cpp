#include "BuildModes/PlacementProblems.h"

USlopeTooSteepDisqualifier::USlopeTooSteepDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SmoothSlopeBuilder", "Problem.TooSteep", "Too steep for this length: aim further, or scroll to change the height");
}

URampTooSharpDisqualifier::URampTooSharpDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SmoothSlopeBuilder", "Problem.RampTooSharp", "Can't ease into this ramp here: aim at a later ramp, at least as far past the bend as you start before it");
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
	mDisqfualifyingText = NSLOCTEXT("SmoothSlopeBuilder", "Problem.BridgeTooSharp", "Can't bridge this gap smoothly: the ends are too far apart in angle, height or sideways for this length");
}

UBridgeBendNotLevelDisqualifier::UBridgeBendNotLevelDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SmoothSlopeBuilder", "Problem.BridgeBendNotLevel", "To bend sideways, both ends must be flat and at the same height");
}

UTurnTooTightDisqualifier::UTurnTooTightDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SmoothSlopeBuilder", "Problem.TurnTooTight", "Too tight for this width: aim further out");
}

UJCurveTooShortDisqualifier::UJCurveTooShortDisqualifier()
{
	mDisqfualifyingText = NSLOCTEXT("SmoothSlopeBuilder", "Problem.JCurveTooShort", "Not enough height for this bend: aim higher or lower, or make the bend smaller");
}

TSubclassOf<UFGConstructDisqualifier> FPlacementProblems::DisqualifierFor(ESlopeProblem Problem)
{
	switch (Problem)
	{
	case ESlopeProblem::TooSteep:
		return USlopeTooSteepDisqualifier::StaticClass();
	case ESlopeProblem::RampTooSharp:
		return URampTooSharpDisqualifier::StaticClass();
	case ESlopeProblem::RampSlopesWrongWay:
		return URampSlopesWrongWayDisqualifier::StaticClass();
	case ESlopeProblem::BridgeStartNotAimed:
		return UBridgeStartNotAimedDisqualifier::StaticClass();
	case ESlopeProblem::BridgeEndNotAimed:
		return UBridgeEndNotAimedDisqualifier::StaticClass();
	case ESlopeProblem::BridgeTooSharp:
		return UBridgeTooSharpDisqualifier::StaticClass();
	case ESlopeProblem::BridgeBendNotLevel:
		return UBridgeBendNotLevelDisqualifier::StaticClass();
	case ESlopeProblem::TurnTooTight:
		return UTurnTooTightDisqualifier::StaticClass();
	case ESlopeProblem::JCurveTooShort:
		return UJCurveTooShortDisqualifier::StaticClass();
	default:
		return nullptr;
	}
}
