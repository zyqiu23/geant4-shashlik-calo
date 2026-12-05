#ifndef RunAction_hh
#define RunAction_hh 1

#include "G4UserRunAction.hh"
#include "globals.hh"

class EventAction;
class G4Run;

class RunAction : public G4UserRunAction
{
  public:
    explicit RunAction(EventAction* eventAction);
    ~RunAction() override = default;

    void BeginOfRunAction(const G4Run* run) override;
    void EndOfRunAction(const G4Run* run) override;

  private:
    EventAction* fEventAction = nullptr;
};

#endif
