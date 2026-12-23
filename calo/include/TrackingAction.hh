#ifndef TrackingAction_hh
#define TrackingAction_hh 1

#include "G4UserTrackingAction.hh"

class EventAction;

/// 记录 π⁰ 衰变出的两个光子（parentID==1 且为 γ）
class TrackingAction : public G4UserTrackingAction
{
  public:
    explicit TrackingAction(EventAction* eventAction);
    ~TrackingAction() override = default;

    void PreUserTrackingAction(const G4Track* track) override;

  private:
    EventAction* fEventAction = nullptr;
};

#endif
