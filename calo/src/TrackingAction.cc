#include "TrackingAction.hh"
#include "EventAction.hh"

#include "G4Track.hh"
#include "G4ParticleDefinition.hh"

TrackingAction::TrackingAction(EventAction* eventAction)
  : fEventAction(eventAction)
{}

void TrackingAction::PreUserTrackingAction(const G4Track* track)
{
  if (track->GetParentID() == 1 &&
      track->GetDefinition()->GetPDGEncoding() == 22) {
    fEventAction->AddTruthGamma(track->GetKineticEnergy(),
                                track->GetMomentumDirection());
  }
}
