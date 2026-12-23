#include "ActionInitialization.hh"
#include "EventAction.hh"
#include "RunAction.hh"
#include "SteppingAction.hh"
#include "PrimaryGeneratorAction.hh"
#include "TrackingAction.hh"

void ActionInitialization::Build() const
{
  auto* eventAction = new EventAction;
  SetUserAction(eventAction);
  SetUserAction(new RunAction(eventAction));
  SetUserAction(new SteppingAction(eventAction));
  SetUserAction(new PrimaryGeneratorAction);
  SetUserAction(new TrackingAction(eventAction));
}
